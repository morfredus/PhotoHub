/*
 * PhotoHub
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QVariant>
#include <functional>

class QNetworkRequest;

class QNetworkAccessManager;

// -----------------------------------------------------------------------------
// MorfPhotoClient : dialogue avec l'API HTTP /api/v1 de morfPhoto.
//
// PhotoHub est un client PUR : il ne lit jamais les fichiers, ne lance jamais
// ExifTool, ne connait pas SQLite. Tout passe par ce client, en asynchrone
// (Qt Network), pour ne jamais figer l'interface. morfPhoto reste la source de
// verite ; PhotoHub declare des dossiers, lance une indexation, suit son etat.
// -----------------------------------------------------------------------------
namespace photohub {

class MorfPhotoClient : public QObject {
    Q_OBJECT
public:
    explicit MorfPhotoClient(QObject* parent = nullptr);

    void setBaseUrl(const QString& url);
    QString baseUrl() const { return m_base; }
    // Cle d'API du morfPhoto selectionne (vide = serveur ouvert). Envoyee en
    // `Authorization: Bearer` sur chaque requete /api/.
    void setApiKey(const QString& key) { m_apiKey = key; }
    bool hasApiKey() const { return !m_apiKey.isEmpty(); }
    bool hasBase() const { return !m_base.isEmpty(); }

    void refreshAll();                                 // resume + dossiers + etat d'index
    // Ajoute une selection. `removable` : support amovible (CD/DVD, archive) dont
    // l'absence ne vaudra jamais suppression ; `volumeLabel` : nom du support (vide = aucun).
    void addFolder(const QString& path, bool removable = false, const QString& volumeLabel = {});
    void setFolderEnabled(int folderId, bool enabled);
    // Regle le support amovible d'une selection (drapeau + libelle de volume).
    void setFolderMedia(int folderId, bool removable, const QString& volumeLabel);
    // Sort/reintegre une selection des analyses sans effacer ses donnees.
    void setFolderAnalyticsExcluded(int folderId, bool excluded);
    void removeFolder(int folderId);
    void restoreFolder(int folderId);                  // annule un retrait doux
    void triggerIndex(const QString& mode);            // "incremental" | "full"
    // Cadence de l'indexation automatique, gardee par morfPhoto (valable sur tout systeme ou il tourne) :
    // `ms` = 0 coupe l'automatique, une valeur positive regle la cadence, ms < 0 revient a la configuration.
    void setWatchInterval(qint64 ms, std::function<void(bool ok, const QString& message)> cb = {},
                          const QObject* ctx = nullptr);
    // Lance une indexation ("incremental" | "full") PUIS attend la fin de la passe
    // avant de rappeler `cb`. Sonde /api/v1/index/status jusqu'a idle + nouvel id de
    // passe (une passe cree toujours une ligne, meme vide : l'id qui augmente = passe
    // terminee). `err` porte last_error eventuel en cas de succes, ou la cause d'echec.
    // Utile a l'ecran Contextes : reindexer puis rafraichir la liste sans quitter.
    void reindexAndWait(const QString& mode,
                        std::function<void(bool ok, const QString& err)> cb,
                        const QObject* ctx = nullptr);

    // Envoie une source SMB à monter côté serveur. Une machine = un hostname =
    // un point de montage /mnt/photos_<slug>. Le mot de passe ne transite qu'une
    // fois. `writable` : source qualifiable, montée en lecture/écriture pour que
    // morfPhoto y écrive le sidecar `.morfphoto.json` (jamais les photos) ; false =
    // archive en lecture seule. `cb` reçoit le rapport d'étapes (succès ou échec).
    void pushSource(const QString& host, const QString& share, const QString& username,
                    const QString& password, const QString& hostname, bool writable,
                    std::function<void(bool ok, const QJsonObject& report)> cb = {},
                    const QObject* ctx = nullptr);

    // Sources SMB connues du serveur (hostname, host, mounted, reachable). Liste vide si
    // le serveur ne repond pas : l'appelant n'en deduit alors aucune panne de source.
    // Rapport de la bibliotheque (GET /api/v1/library/sidecars, morfPhoto 0.19.0+) : photos
    // avec et sans sidecar, sidecars illisibles. Objet vide si la bibliotheque est eteinte ou
    // le morfPhoto trop ancien : ce n'est jamais une erreur a montrer.
    void fetchLibrarySidecars(std::function<void(const QJsonObject&)> cb, const QObject* ctx = nullptr);
    // Liste des sidecars illisibles (GET /api/v1/library/sidecars/unreadable, morfPhoto 0.25.0+) :
    // {total, truncated, items:[{sidecar_name, sidecar_path, photo_path}]}. Objet vide si
    // le morfPhoto est trop ancien ou la bibliotheque eteinte.
    void fetchUnreadableSidecars(std::function<void(const QJsonObject&)> cb, const QObject* ctx = nullptr);
    void fetchSources(std::function<void(const QJsonArray& items)> cb);

    // Controle le helper privilegie cote serveur avant d'envoyer identifiants.
    void checkSourcesReady(std::function<void(bool ok, const QJsonObject& report)> cb,
                           const QObject* ctx = nullptr);

    // Après un envoi : attend le retour de morfPhoto (si redémarrage) puis
    // vérifie GET /status et GET /api/v1/roots pour la racine attendue.
    void confirmSourceRoot(const QString& mountpoint, bool waitRestart,
                           std::function<void(bool ok, const QJsonObject& extra)> cb,
                           const QObject* ctx = nullptr);

    // Purge DEFINITIVE (irreversible) selon une portee : scope = "folder" (value =
    // id), "year" (value = annee), "camera" (value = nom), "all" (value ignoree).
    void purge(const QString& scope, const QVariant& value);
    // Dossiers avec l'etat du disque (`gone` : disparu), pour la purge. Sonde les disques cote
    // serveur, donc a la demande seulement (morfPhoto 0.31.0 ; avant, `gone` est absent).
    void fetchFoldersOnDisk(std::function<void(const QJsonArray&)> cb);
    // Fichiers qu'ExifTool n'a pas pu lire : {total, truncated, items:[{path}]} ; objet vide si
    // le morfPhoto est trop ancien (avant 0.31.0).
    void fetchUnreadableFiles(std::function<void(const QJsonObject&)> cb);
    // Recuperations ponctuelles pour peupler le dialogue de suppression selective.
    void fetchYears(std::function<void(const QJsonArray&)> cb);
    void fetchCameras(std::function<void(const QJsonArray&)> cb);

    // --- Contexte photographique par dossier (morfphoto-context/2) ---
    // Liste les repertoires + leur contexte (ecran de qualification). `status` vide =
    // tous ; sinon "qualified" | "unqualified" | "invalid".
    void fetchContexts(const QString& status, std::function<void(const QJsonArray&)> cb,
                       const QObject* ctx = nullptr);
    // Ecrit `.morfphoto.json` d'un repertoire (morfPhoto seul ecrivain). `context` et
    // `subject` sont obligatoires (contrat V2). `cb` recoit le succes, le contexte
    // stocke et un message d'erreur eventuel.
    void putContext(const QString& directory, const QString& context, const QString& subject,
                    const QString& motif, const QString& description,
                    std::function<void(bool ok, const QJsonObject& stored, const QString& err)> cb,
                    const QObject* ctx = nullptr);

    // --- Apercu (les photos restent souveraines chez morfPhoto : PhotoHub ne lit
    // jamais les fichiers, il demande un echantillon de chemins puis une vignette JPEG) ---
    void fetchDirectorySample(const QString& directory, int limit,
                              std::function<void(const QStringList& paths)> cb,
                              const QObject* ctx = nullptr);
    void fetchThumbnail(const QString& path, std::function<void(const QByteArray& jpeg)> cb,
                        const QObject* ctx = nullptr);

signals:
    void summaryReady(const QJsonObject& summary);
    void foldersReady(const QJsonArray& folders);
    void rootsReady(const QStringList& roots);
    void indexStatusReady(const QJsonObject& status);
    void actionResult(bool ok, const QString& message);  // retour d'une action
    void failed(const QString& message);                 // erreur reseau/HTTP
    void authRequired(bool hadKey);                      // 401 : cle absente (false) ou refusee (true)

private:
    using Handler = std::function<void(int, const QJsonDocument&)>;
    // `ctx` : objet dont depend le rappel (dialogue, widget...). S'il est detruit avant la
    // reponse, le rappel n'est plus appele : ses captures (this, widgets) seraient pendantes.
    void send(const QByteArray& verb, const QString& path, const QByteArray& body, Handler handler,
              int timeoutMs = 8000, bool quiet = false, const QObject* ctx = nullptr);
    // Sonde periodique a UNE seule requete en vol : `probe` lance une requete et appelle
    // next(true) pour s'arreter, next(false) pour re-sonder apres `intervalMs`. Si le
    // contexte de la requete meurt, next n'est jamais appele et la chaine s'eteint.
    void poll(int intervalMs, std::function<void(std::function<void(bool)> next)> probe);

    QNetworkAccessManager* m_net;
    QString                m_base;
    QString                m_apiKey;

    void applyAuth(QNetworkRequest& req) const;
};

} // namespace photohub
