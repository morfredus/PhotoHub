/*
 * PhotoHub
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QMainWindow>
#include <QJsonArray>
#include <QJsonObject>
#include <QPair>
#include <QList>
#include <QString>
#include <QIcon>

class QComboBox;
class QLabel;
class QTableWidget;
class QGroupBox;
class QTabWidget;
class QToolButton;
class QPushButton;
class QProgressBar;
class QTimer;
class QAction;

namespace photohub {

class BeaconDiscovery;
class MorfPhotoClient;

// -----------------------------------------------------------------------------
// MainWindow : l'interface de PhotoHub.
//
// Trois choses, alignees sur la mission : DECOUVRIR morfPhoto (par capacite),
// GERER les dossiers surveilles (declarer, activer, retirer), et SUIVRE
// l'indexation et l'etat de la phototheque. Rien de plus : PhotoHub reste un
// client, la source de verite est morfPhoto.
//
// Mappage de chemins
// ------------------
// morfPhoto peut tourner sur un hote different (ex. Raspberry Pi Linux) pendant
// que les photos resident sur la machine locale (Windows). Les dossiers sont
// partages en reseau : le serveur y accede via un montage (ex. /mnt/photos ->
// \\PC\Photos). m_pathMappings stocke ces correspondances localRoot <->
// serverRoot pour convertir un chemin Windows selectionne par l'utilisateur
// en chemin serveur avant de l'envoyer a l'API. Persiste dans QSettings.
// -----------------------------------------------------------------------------
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onSourcesChanged();
    void onSourceSelected(int index);
    void onSummary(const QJsonObject& summary);
    void onFolders(const QJsonArray& folders);
    void onIndexStatus(const QJsonObject& status);
    void onActionResult(bool ok, const QString& message);
    void onFailed(const QString& message);
    void updateLibraryPanel();               // panneau « Sidecars » (bibliotheque de morfPhoto)
    void onAuthRequired(bool hadKey);        // 401 : demander (ou redemander) la cle d'API
    void onRoots(const QStringList& roots);

    void addFolderClicked();
    void toggleFolderClicked();
    void removeFolderClicked();
    void editMediaClicked();                 // Support amovible : drapeau + libellé de volume
    void toggleAnalyticsExclusionClicked();  // Exclure / réintégrer des analyses
    void showUnreadableSidecarsDialog();     // Liste des sidecars illisibles (clic sur l'avertissement)
    void showUnreadableFilesDialog();        // Dossiers > Fichiers illisibles...
    void purgeUnwatchedClicked();            // Dossiers > Purger les dossiers non surveillés...
    // Liste de fichiers du serveur avec leur chemin local (ouvrir, copier).
    void showPathListDialog(const QString& title, const QString& head, const QJsonArray& items,
                            const QString& column, const QString& nameKey, const QString& pathKey);
    void showPurgeDialog();                  // Supprimer des données (définitif, sélectif ou total)
    void showRemovedFoldersDialog();         // Fichier > Dossiers retirés...
    void openAnalyticsClicked();
    void showContextDialog();                // Contextes photographiques (qualification)
    void showWatchDialog();
    void showMappingsDialog();               // Fichier > Mappage de chemins...
    void showApiKeyDialog(bool refused);     // Fichier > Cle d'API de ce morfPhoto...
    void checkSourcesHealth();               // bandeau si une source SMB est injoignable
    void showManualNetworkDialog();          // commandes a copier (mode avance)
    void showNetworkAccessDialog();          // Fichier > Assistant d'accès réseau...
    void checkForUpdates(bool manual);       // manual=true : menu ; false : démarrage silencieux
    void showAbout();

private:
    void buildUi();
    void buildMenu();
    int  selectedFolderId(bool* enabled = nullptr) const;
    // Objet JSON complet de la sélection courante (vide si aucune ligne choisie).
    QJsonObject selectedFolder() const;
    // Construit et exécute le dialogue de suppression, une fois années et boîtiers
    // récupérés auprès de morfPhoto (pour proposer des choix pré-remplis).
    void buildPurgeDialog(const QJsonObject& selectedFolder, const QJsonArray& years,
                          const QJsonArray& cameras);

    // Charge / sauvegarde les mappages depuis QSettings.
    void loadMappings();
    void saveMappings();

    // Traduit un chemin local (Windows) en chemin serveur (Linux) en appliquant
    // le premier mappage dont localRoot est un préfixe du chemin.
    // Retourne le chemin inchangé si aucun mappage ne correspond.
    QString applyPathMapping(const QString& localPath) const;

    // --- Assistant d'accès réseau (partage Windows + montage Pi) ---
    // Détections locales, pour retirer à l'utilisateur tout le travail de devinette
    // qui rend le montage SMB fragile (nom de compte ≠ dossier de profil, IP, etc.).
    static QString detectPcName();
    static QString detectLanIp();     // première IPv4 privée non-loopback, sinon ""
    static QString detectWindowsUser();
    static QString shareNameFor(const QString& localRoot);
    // Identite canonique de CE poste (hostname Windows -> slug Linux).
    static QString canonicalSourceSlug();
    static QString predictedMountpoint();

    BeaconDiscovery* m_discovery;
    MorfPhotoClient* m_client;
    // Panneau « Sidecars » : alimente par le bloc `library` de /index/status (gratuit, a
    // chaque rafraichissement) et par le rapport /library/sidecars (une fois par selection
    // de source et a la fin de chaque indexation).
    QWidget*      m_libBox = nullptr;       // page de l'onglet Sidecars
    QTabWidget*   m_tabs = nullptr;         // Sidecars | Dossiers surveillés
    QLabel*       m_folderAlert = nullptr;  // alerte sidecar en haut de l'onglet Dossiers (lien vers Sidecars)
    QToolButton*  m_exitBtn = nullptr;      // Quitter, en haut a droite de la barre de menu
    QIcon makeExitIcon() const;
    void setLibraryTabVisible(bool visible);
    void changeEvent(QEvent* e) override;   // icone Quitter : suit le theme clair/sombre
    QLabel*       m_libSummary = nullptr;
    QTableWidget* m_libTable = nullptr;
    QLabel*       m_libFooter = nullptr;
    QJsonObject   m_libStatus;     // dernier bloc `library` recu (vide = morfPhoto sans bibliotheque)
    bool          m_libHasBlock = false;
    QJsonObject   m_libDetail;     // dernier rapport /library/sidecars
    bool          m_wasIndexing = false;
    bool             m_authPrompted = false;   // une seule demande de cle par selection de source
    QTimer*          m_refresh;

    QComboBox*    m_sourceCombo;
    QLabel*       m_connLabel;
    QWidget*      m_accessBanner = nullptr;   // « source injoignable » + Reconfigurer
    QLabel*       m_accessBannerText = nullptr;
    QPushButton*  m_accessBannerBtn = nullptr;
    QLabel*       m_statFiles;
    QLabel*       m_statCameras;
    QLabel*       m_statLenses;
    QLabel*       m_statFolders;
    QLabel*       m_statMissing;
    QTableWidget* m_foldersTable;
    QPushButton*  m_addBtn;
    QPushButton*  m_toggleBtn;
    QPushButton*  m_removeBtn;
    QPushButton*  m_mediaBtn;         // Support amovible…
    QPushButton*  m_analyticsExclBtn; // Exclure / réintégrer des analyses
    QPushButton*  m_purgeBtn;         // Supprimer des données…
    QPushButton*  m_indexIncrBtn;
    QPushButton*  m_indexFullBtn;
    QPushButton*  m_watchBtn = nullptr;   // « Fréquence… » : cadence de l'indexation automatique
    QJsonObject   m_watch;                // dernier bloc `watch` reçu de morfPhoto
    QPushButton*  m_contextsBtn;      // Contextes photographiques…
    QPushButton*  m_analyticsBtn;
    QLabel*       m_indexLabel;
    QLabel*       m_reindexHint;   // « réindexation conseillée », visible hors passe
    static QString remainingText(qint64 seconds);
    QProgressBar* m_progress;
    QLabel*       m_rootsLabel;
    QAction*      m_removedAction = nullptr;  // Dossiers > Dossiers retirés (N)

    QJsonArray  m_folders;         // dossiers ACTIFS, aligne sur les lignes du tableau
    QJsonArray  m_removedFolders;  // dossiers retires (retrait doux), fenetre separee
    QStringList m_allowedRoots;    // racines autorisees (perimetre, cote morfPhoto)

    // Mappages chemin local <-> chemin serveur. first = localRoot, second = serverRoot.
    // Exemple : {"C:/Users/frede/Pictures", "/mnt/photos"}
    QList<QPair<QString, QString>> m_pathMappings;
};

} // namespace photohub
