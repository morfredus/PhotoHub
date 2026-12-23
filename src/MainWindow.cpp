/*
 * PhotoHub
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include "MainWindow.h"
#include "BeaconDiscovery.h"
#include "MorfPhotoClient.h"
#include "ContextDialog.h"
#include "NetworkAccessWizard.h"

#include <QWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QTableWidget>
#include <QTabWidget>
#include <QToolButton>
#include <QPainter>
#include <QPolygonF>
#include <QHeaderView>
#include <QPushButton>
#include <QProgressBar>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QDialog>
#include <QLineEdit>
#include <QDialogButtonBox>
#include <QCheckBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QFileDialog>
#include <QListView>
#include <QTreeView>
#include <QAbstractItemView>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QInputDialog>
#include <QLineEdit>
#include <QStatusBar>
#include <QMenuBar>
#include <QMenu>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QSettings>
#include <QInputDialog>
#include <QLineEdit>
#include "ApiKeyStore.h"
#include <QStandardPaths>
#include <QDateTime>
#include <QHostInfo>
#include <QNetworkInterface>
#include <QProcess>
#include <QTemporaryFile>
#include "PsQuote.h"
#include "PathMap.h"
#include <QClipboard>
#include <QGuiApplication>
#include <QPlainTextEdit>
#include <QFile>
#include <QRegularExpression>
#include <QJsonArray>
#include <QHash>
#include <QHostAddress>

#include <morfupdate/UpdateDialog.h>
#include <morfupdate/morfUpdateConfig.h>

namespace photohub {

namespace {
constexpr const char* kCapPhoto     = "photo_index";
constexpr const char* kCapAnalytics = "photo_analytics";

QString folderState(const QJsonObject& f) {
    if (f.value(QStringLiteral("enabled")).toInt() == 1)
        return QStringLiteral("Actif");
    if (f.value(QStringLiteral("auto_disabled")).toInt() == 1)
        return QStringLiteral("Inactif (racine absente)");
    return QStringLiteral("Inactif");
}

// Colonne « Support / Analyses » : type de support (fixe ou amovible + nom de
// volume) et, le cas échéant, la mention d'exclusion des analyses.
QString folderSupport(const QJsonObject& f) {
    QString s;
    if (f.value(QStringLiteral("removable")).toInt() == 1) {
        const QString vol = f.value(QStringLiteral("volume_label")).toString();
        s = vol.isEmpty() ? QStringLiteral("Amovible")
                          : QStringLiteral("Amovible « %1 »").arg(vol);
    } else {
        s = QStringLiteral("Fixe");
    }
    if (f.value(QStringLiteral("analytics_excluded")).toInt() == 1)
        s += QStringLiteral("  ·  hors analyses");
    return s;
}
} // namespace

// =============================================================================
// Construction
// =============================================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      m_discovery(new BeaconDiscovery(this)),
      m_client(new MorfPhotoClient(this)),
      m_refresh(new QTimer(this)) {
    setWindowTitle(QStringLiteral("PhotoHub %1").arg(QStringLiteral(PHOTOHUB_VERSION)));
    resize(820, 780);
    buildMenu();
    buildUi();

    loadMappings();

    connect(m_discovery, &BeaconDiscovery::servicesChanged, this, &MainWindow::onSourcesChanged);
    connect(m_client, &MorfPhotoClient::summaryReady, this, &MainWindow::onSummary);
    connect(m_client, &MorfPhotoClient::foldersReady, this, &MainWindow::onFolders);
    connect(m_client, &MorfPhotoClient::rootsReady, this, &MainWindow::onRoots);
    connect(m_client, &MorfPhotoClient::indexStatusReady, this, &MainWindow::onIndexStatus);
    connect(m_client, &MorfPhotoClient::actionResult, this, &MainWindow::onActionResult);
    connect(m_client, &MorfPhotoClient::failed, this, &MainWindow::onFailed);
    connect(m_client, &MorfPhotoClient::authRequired, this, &MainWindow::onAuthRequired);

    // Vérification de mise à jour au démarrage, silencieuse (comme SiteWatch /
    // ComponentHub) : laisser l'interface s'afficher d'abord.
    QTimer::singleShot(2000, this, [this]() { checkForUpdates(false); });

    // Rafraichissement periodique : stats et progression d'indexation en direct.
    m_refresh->setInterval(3000);
    connect(m_refresh, &QTimer::timeout, this, [this]() {
        if (m_client->hasBase()) m_client->refreshAll();
    });
    m_refresh->start();

    if (!m_discovery->start())
        statusBar()->showMessage(QStringLiteral("Écoute morfBeacon impossible (port 45454 occupé ?)."));
    onSourcesChanged();
}

// =============================================================================
// Interface
// =============================================================================

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);

    // --- Source (decouverte) ---
    auto* srcRow = new QHBoxLayout;
    srcRow->addWidget(new QLabel(QStringLiteral("morfPhoto :")));
    m_sourceCombo = new QComboBox;
    m_sourceCombo->setMinimumWidth(280);
    srcRow->addWidget(m_sourceCombo);
    m_connLabel = new QLabel;
    srcRow->addWidget(m_connLabel, 1);
    m_contextsBtn = new QPushButton(QStringLiteral("Contextes photographiques…"));
    m_contextsBtn->setEnabled(false);   // activé dès qu'un morfPhoto est sélectionné
    srcRow->addWidget(m_contextsBtn);
    m_analyticsBtn = new QPushButton(QStringLiteral("Analyses avancées…"));
    m_analyticsBtn->setVisible(false);
    srcRow->addWidget(m_analyticsBtn);
    root->addLayout(srcRow);

    // Bandeau « source injoignable » : masque tant que tout va bien.
    m_accessBanner = new QWidget;
    m_accessBanner->setStyleSheet(QStringLiteral(
        "QWidget#accessBanner { background:#fff4e0; border:1px solid #e09000; border-radius:4px; }"
        "QLabel { color:#6b4500; }"));
    m_accessBanner->setObjectName(QStringLiteral("accessBanner"));
    auto* bannerLay = new QHBoxLayout(m_accessBanner);
    bannerLay->setContentsMargins(10, 6, 10, 6);
    m_accessBannerText = new QLabel;
    m_accessBannerText->setWordWrap(true);
    bannerLay->addWidget(m_accessBannerText, 1);
    m_accessBannerBtn = new QPushButton(QStringLiteral("Reconfigurer l'accès…"));
    bannerLay->addWidget(m_accessBannerBtn);
    m_accessBanner->hide();
    root->addWidget(m_accessBanner);
    connect(m_accessBannerBtn, &QPushButton::clicked, this, &MainWindow::showNetworkAccessDialog);

    // Verification de fond des sources, lente et espacee : le serveur sonde chaque montage.
    auto* sourcesTimer = new QTimer(this);
    sourcesTimer->setInterval(5 * 60 * 1000);
    connect(sourcesTimer, &QTimer::timeout, this, &MainWindow::checkSourcesHealth);
    sourcesTimer->start();

    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onSourceSelected);
    connect(m_contextsBtn, &QPushButton::clicked, this, &MainWindow::showContextDialog);
    connect(m_analyticsBtn, &QPushButton::clicked, this, &MainWindow::openAnalyticsClicked);

    // --- Statistiques ---
    auto* stats = new QGroupBox(QStringLiteral("Photothèque"));
    auto* statsRow = new QHBoxLayout(stats);
    const auto makeStat = [&statsRow](const QString& caption, QLabel*& value) {
        auto* box = new QVBoxLayout;
        value = new QLabel(QStringLiteral("-"));
        auto f = value->font(); f.setPointSize(f.pointSize() + 6); f.setBold(true);
        value->setFont(f);
        box->addWidget(value);
        box->addWidget(new QLabel(caption));
        statsRow->addLayout(box);
    };
    makeStat(QStringLiteral("Photos"), m_statFiles);
    makeStat(QStringLiteral("Boîtiers"), m_statCameras);
    makeStat(QStringLiteral("Objectifs"), m_statLenses);
    makeStat(QStringLiteral("Dossiers actifs"), m_statFolders);
    makeStat(QStringLiteral("Disparues"), m_statMissing);
    statsRow->addStretch(1);
    root->addWidget(stats);

    // --- Sidecars (bibliotheque de morfPhoto) : montre ce que les logiciels photo ont
    // laisse a cote des images, sans rien analyser. L'exploration est le travail de
    // morfAnalytics. Masque tant que le morfPhoto ne parle pas de bibliotheque. ---
    m_libBox = new QWidget;
    auto* libLayout = new QVBoxLayout(m_libBox);
    m_libSummary = new QLabel;
    m_libSummary->setWordWrap(true);
    libLayout->addWidget(m_libSummary);
    m_libTable = new QTableWidget(0, 2);
    m_libTable->setHorizontalHeaderLabels({QStringLiteral("Logiciel"), QStringLiteral("Photos")});
    // Colonnes a la souris ; double-clic sur un separateur = largeur du contenu (comportement
    // natif de QTableView avec le mode Interactive). La derniere colonne absorbe le reste.
    m_libTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_libTable->horizontalHeader()->setStretchLastSection(true);
    m_libTable->setColumnWidth(0, 420);
    m_libTable->verticalHeader()->setVisible(false);
    m_libTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_libTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_libTable->setMinimumHeight(90);
    libLayout->addWidget(m_libTable);
    m_libFooter = new QLabel;
    m_libFooter->setWordWrap(true);
    m_libFooter->setTextFormat(Qt::RichText);   // le compte de sidecars illisibles est un lien
    m_libFooter->setStyleSheet(QStringLiteral("color:#99a1ad"));
    connect(m_libFooter, &QLabel::linkActivated, this, [this](const QString&) {
        showUnreadableSidecarsDialog();
    });
    libLayout->addWidget(m_libFooter);
    libLayout->addStretch(1);   // le tableau garde sa hauteur naturelle, le reste de l'onglet reste vide

    // --- Dossiers ---
    auto* folders = new QWidget;
    auto* fLayout = new QVBoxLayout(folders);
    // Alerte sidecar : visible seulement s'il y a un probleme, un clic mene a l'onglet Sidecars.
    m_folderAlert = new QLabel;
    m_folderAlert->setTextFormat(Qt::RichText);
    m_folderAlert->setWordWrap(true);
    m_folderAlert->setVisible(false);
    fLayout->addWidget(m_folderAlert);
    connect(m_folderAlert, &QLabel::linkActivated, this, [this](const QString&) {
        m_tabs->setCurrentIndex(m_tabs->indexOf(m_libBox));
    });
    m_foldersTable = new QTableWidget(0, 3);
    m_foldersTable->setHorizontalHeaderLabels(
        {QStringLiteral("Dossier"), QStringLiteral("État"), QStringLiteral("Support / Analyses")});
    m_foldersTable->horizontalHeader()->setStretchLastSection(false);
    // Interactive : colonnes redimensionnables à la souris, double-clic sur un séparateur =
    // largeur du contenu ; la dernière absorbe l'espace restant. Largeurs initiales explicites
    // (ResizeToContents tronquait « État »).
    m_foldersTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    m_foldersTable->horizontalHeader()->setStretchLastSection(true);
    m_foldersTable->setColumnWidth(0, 420);
    m_foldersTable->setColumnWidth(1, 110);
    m_foldersTable->setMinimumHeight(120);   // reste utilisable quand la fenetre est basse
    m_foldersTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_foldersTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_foldersTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    fLayout->addWidget(m_foldersTable);
    auto* fBtns = new QHBoxLayout;
    m_addBtn    = new QPushButton(QStringLiteral("Ajouter un dossier…"));
    m_toggleBtn = new QPushButton(QStringLiteral("Activer / Désactiver"));
    m_mediaBtn  = new QPushButton(QStringLiteral("Support amovible…"));
    m_analyticsExclBtn = new QPushButton(QStringLiteral("Exclure des analyses"));
    m_removeBtn = new QPushButton(QStringLiteral("Retirer"));
    m_purgeBtn  = new QPushButton(QStringLiteral("Supprimer des données…"));
    fBtns->addWidget(m_addBtn);
    fBtns->addWidget(m_toggleBtn);
    fBtns->addWidget(m_mediaBtn);
    fBtns->addWidget(m_analyticsExclBtn);
    fBtns->addWidget(m_removeBtn);
    fBtns->addStretch(1);
    fBtns->addWidget(m_purgeBtn);
    fLayout->addLayout(fBtns);
    m_rootsLabel = new QLabel(QStringLiteral("Racines autorisées : -"));
    m_rootsLabel->setWordWrap(true);
    m_rootsLabel->setStyleSheet(QStringLiteral("color:#99a1ad"));
    fLayout->addWidget(m_rootsLabel);

    // --- Onglets : Sidecars | Dossiers surveillés (les deux selectionnables d'un clic) ---
    m_tabs = new QTabWidget;
    m_tabs->addTab(m_libBox, QStringLiteral("Sidecars"));
    m_tabs->addTab(folders, QStringLiteral("Dossiers surveillés"));
    m_tabs->setCurrentIndex(1);            // le travail courant : les dossiers
    setLibraryTabVisible(false);           // Sidecars n'apparait que si morfPhoto lit la bibliotheque
    root->addWidget(m_tabs, 1);
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addFolderClicked);
    connect(m_toggleBtn, &QPushButton::clicked, this, &MainWindow::toggleFolderClicked);
    connect(m_mediaBtn, &QPushButton::clicked, this, &MainWindow::editMediaClicked);
    connect(m_analyticsExclBtn, &QPushButton::clicked, this, &MainWindow::toggleAnalyticsExclusionClicked);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeFolderClicked);
    connect(m_purgeBtn, &QPushButton::clicked, this, &MainWindow::showPurgeDialog);
    // Le libellé du bouton d'exclusion suit la sélection : « Exclure » ou « Réintégrer ».
    connect(m_foldersTable, &QTableWidget::itemSelectionChanged, this, [this]() {
        const QJsonObject f = selectedFolder();
        const bool excluded = f.value(QStringLiteral("analytics_excluded")).toInt() == 1;
        m_analyticsExclBtn->setText(excluded ? QStringLiteral("Réintégrer aux analyses")
                                             : QStringLiteral("Exclure des analyses"));
    });

    // --- Indexation ---
    auto* index = new QGroupBox(QStringLiteral("Indexation"));
    auto* iLayout = new QVBoxLayout(index);
    auto* iBtns = new QHBoxLayout;
    m_indexIncrBtn = new QPushButton(QStringLiteral("Indexer (incrémental)"));
    m_indexFullBtn = new QPushButton(QStringLiteral("Réindexer (complet)"));
    iBtns->addWidget(m_indexIncrBtn);
    iBtns->addWidget(m_indexFullBtn);
    m_watchBtn = new QPushButton(QStringLiteral("Fréquence…"));
    m_watchBtn->setToolTip(QStringLiteral("Modifier la fréquence de l'indexation automatique de morfPhoto, ou la couper"));
    iBtns->addWidget(m_watchBtn);
    iBtns->addStretch(1);
    iLayout->addLayout(iBtns);
    m_indexLabel = new QLabel(QStringLiteral("-"));
    m_indexLabel->setWordWrap(true);
    iLayout->addWidget(m_indexLabel);
    // Annonce de morfPhoto : le catalogue a été lu avec moins de détails que ce que le moteur sait lire maintenant.
    m_reindexHint = new QLabel;
    m_reindexHint->setWordWrap(true);
    m_reindexHint->setStyleSheet(QStringLiteral("color:#b45f06;font-weight:600"));
    m_reindexHint->setVisible(false);
    iLayout->addWidget(m_reindexHint);
    m_progress = new QProgressBar;
    m_progress->setVisible(false);
    m_progress->setTextVisible(true);
    iLayout->addWidget(m_progress);
    root->addWidget(index);
    connect(m_indexIncrBtn, &QPushButton::clicked, this, [this]() { m_client->triggerIndex(QStringLiteral("incremental")); });
    connect(m_indexFullBtn, &QPushButton::clicked, this, [this]() { m_client->triggerIndex(QStringLiteral("full")); });
    connect(m_watchBtn, &QPushButton::clicked, this, &MainWindow::showWatchDialog);

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("Recherche de morfPhoto sur le réseau…"));
}

// Onglet Sidecars montre/masque selon que morfPhoto lit la bibliotheque. Si l'onglet courant
// disparait, basculer sur Dossiers.
void MainWindow::setLibraryTabVisible(bool visible) {
    const int idx = m_tabs->indexOf(m_libBox);
    if (idx < 0 || m_tabs->isTabVisible(idx) == visible)
        return;
    // Faire apparaitre l'onglet ne doit pas voler la selection (Qt peut basculer dessus).
    QWidget* keep = m_tabs->currentWidget();
    m_tabs->setTabVisible(idx, visible);
    if (visible && keep && keep != m_libBox)
        m_tabs->setCurrentWidget(keep);
    if (!visible && m_tabs->currentIndex() == idx)
        m_tabs->setCurrentIndex(m_tabs->indexOf(m_foldersTable->parentWidget()));
}

// Icone « Quitter » dessinee en code, dans le style d'Ant Renamer Qt : un montant de porte
// (couleur du texte) et une fleche rouge qui en sort. Dessinee a 4x puis reduite par Qt :
// nette a toutes les echelles d'ecran, et suit la couleur du theme.
QIcon MainWindow::makeExitIcon() const {
    constexpr int px = 96;
    QPixmap pm(px, px);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(px / 24.0, px / 24.0);
    const QColor fg = palette().color(QPalette::ButtonText);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(fg, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF({{10, 4}, {5, 4}, {5, 20}, {10, 20}}));
    p.setPen(QPen(QColor(0xe0, 0x4f, 0x45), 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(10, 12), QPointF(20, 12));
    p.drawPolyline(QPolygonF({{16, 8}, {20, 12}, {16, 16}}));
    p.end();
    return QIcon(pm);
}

void MainWindow::changeEvent(QEvent* e) {
    QMainWindow::changeEvent(e);
    if (m_exitBtn && (e->type() == QEvent::PaletteChange || e->type() == QEvent::StyleChange))
        m_exitBtn->setIcon(makeExitIcon());
}

// Cadence de l'indexation automatique. Le reglage est garde par morfPhoto dans son dossier d'etat : il
// vaut sur tout systeme ou le service tourne et survit au redemarrage ; PhotoHub ne stocke rien.
void MainWindow::showWatchDialog() {
    if (!m_client->hasBase()) return;
    const qint64 cur = static_cast<qint64>(m_watch.value(QStringLiteral("interval_ms")).toDouble());
    const qint64 cfg = static_cast<qint64>(m_watch.value(QStringLiteral("config_interval_ms")).toDouble());
    const bool overridden = m_watch.value(QStringLiteral("overridden")).toBool();
    const auto every = [](qint64 ms) {
        if (ms <= 0) return QStringLiteral("désactivée");
        if (ms % 86400000 == 0) return ms == 86400000 ? QStringLiteral("une fois par jour") : QStringLiteral("tous les %1 jours").arg(ms / 86400000);
        if (ms % 3600000 == 0)  return QStringLiteral("toutes les %1 h").arg(ms / 3600000);
        return QStringLiteral("toutes les %1 min").arg(ms / 60000);
    };

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Fréquence de l'indexation automatique"));
    auto* lay = new QVBoxLayout(&dlg);
    lay->addWidget(new QLabel(QStringLiteral(
        "morfPhoto repasse sur les dossiers suivis à cette cadence pour garder le catalogue à jour. "
        "Une passe ne relit que ce qui a changé. Désactivée, l'indexation ne se fait qu'à la demande "
        "(boutons ci-dessus).")));
    static_cast<QLabel*>(lay->itemAt(0)->widget())->setWordWrap(true);
    auto* combo = new QComboBox;
    const struct { const char* label; qint64 ms; } presets[] = {
        {"Désactivée (à la demande seulement)", 0}, {"Toutes les 15 minutes", 900000},
        {"Toutes les 30 minutes", 1800000}, {"Toutes les heures", 3600000},
        {"Toutes les 6 heures", 21600000}, {"Une fois par jour", 86400000}};
    for (const auto& p : presets) combo->addItem(QString::fromUtf8(p.label), p.ms);
    combo->addItem(QStringLiteral("Personnalisée…"), qint64(-2));
    combo->addItem(QStringLiteral("Valeur de la configuration du serveur (%1)").arg(every(cfg)), qint64(-1));
    lay->addWidget(combo);
    auto* minutesRow = new QWidget;
    auto* mLay = new QHBoxLayout(minutesRow);
    mLay->setContentsMargins(0, 0, 0, 0);
    mLay->addWidget(new QLabel(QStringLiteral("Toutes les")));
    auto* minutes = new QSpinBox;
    const qint64 minMs = static_cast<qint64>(m_watch.value(QStringLiteral("min_ms")).toDouble(60000));
    const qint64 maxMs = static_cast<qint64>(m_watch.value(QStringLiteral("max_ms")).toDouble(604800000));
    minutes->setRange(int(minMs / 60000), int(maxMs / 60000));
    minutes->setSuffix(QStringLiteral(" min"));
    minutes->setValue(cur > 0 ? int(cur / 60000) : 60);
    mLay->addWidget(minutes);
    mLay->addStretch(1);
    lay->addWidget(minutesRow);
    auto* info = new QLabel(QStringLiteral("Actuellement : %1%2.").arg(every(cur),
        overridden ? QStringLiteral(" (réglage fait depuis un client)") : QStringLiteral(" (configuration du serveur)")));
    info->setWordWrap(true);
    lay->addWidget(info);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    // Preselection : le preset egal a la cadence courante, sinon « Personnalisee ».
    int sel = -1;
    for (int i = 0; i < combo->count(); ++i)
        if (combo->itemData(i).toLongLong() == cur) { sel = i; break; }
    if (sel < 0) sel = combo->findData(qint64(-2));
    combo->setCurrentIndex(sel);
    const auto sync = [=]() { minutesRow->setVisible(combo->currentData().toLongLong() == -2); };
    connect(combo, &QComboBox::currentIndexChanged, &dlg, sync);
    sync();
    if (dlg.exec() != QDialog::Accepted) return;
    qint64 ms = combo->currentData().toLongLong();
    if (ms == -2) ms = qint64(minutes->value()) * 60000;
    m_client->setWatchInterval(ms);   // -1 = revenir a la configuration ; le resultat s'affiche en barre d'etat
}

void MainWindow::buildMenu() {
    QMenu* fichier = menuBar()->addMenu(QStringLiteral("Fichier"));
    QAction* netAssist = fichier->addAction(QStringLiteral("Assistant d'accès réseau…"));
    connect(netAssist, &QAction::triggered, this, &MainWindow::showNetworkAccessDialog);
    QAction* mappings = fichier->addAction(QStringLiteral("Mappage de chemins…"));
    connect(mappings, &QAction::triggered, this, &MainWindow::showMappingsDialog);
    QAction* apiKey = fichier->addAction(QStringLiteral("Clé d'API de ce morfPhoto…"));
    connect(apiKey, &QAction::triggered, this, [this] { showApiKeyDialog(false); });
    fichier->addSeparator();
    QAction* quitter = fichier->addAction(QStringLiteral("Quitter"));
    quitter->setShortcut(QKeySequence::Quit);
    connect(quitter, &QAction::triggered, qApp, &QApplication::quit);

    // Bouton Quitter en haut a droite, comme la barre d'outils d'Ant Renamer Qt : icone +
    // texte, plat, il s'encadre en rouge au survol.
    m_exitBtn = new QToolButton(this);
    m_exitBtn->setAutoRaise(true);
    m_exitBtn->setIcon(makeExitIcon());
    m_exitBtn->setIconSize(QSize(18, 18));
    m_exitBtn->setText(QStringLiteral("Quitter"));
    m_exitBtn->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_exitBtn->setToolTip(QStringLiteral("Quitter PhotoHub"));
    m_exitBtn->setCursor(Qt::PointingHandCursor);
    m_exitBtn->setStyleSheet(QStringLiteral(
        "QToolButton { border:1px solid transparent; border-radius:4px; padding:3px 10px; margin:2px 6px 2px 0; }"
        "QToolButton:hover { background:rgba(224,79,69,38); border-color:#e04f45; }"
        "QToolButton:pressed { background:rgba(224,79,69,80); }"));
    connect(m_exitBtn, &QToolButton::clicked, qApp, &QApplication::quit);
    menuBar()->setCornerWidget(m_exitBtn, Qt::TopRightCorner);

    QMenu* dossiers = menuBar()->addMenu(QStringLiteral("Dossiers"));
    m_removedAction = dossiers->addAction(QStringLiteral("Dossiers retirés…"));
    m_removedAction->setEnabled(false);   // activé dès qu'un dossier retiré existe
    connect(m_removedAction, &QAction::triggered, this, &MainWindow::showRemovedFoldersDialog);
    QAction* unreadable = dossiers->addAction(QStringLiteral("Fichiers illisibles…"));
    connect(unreadable, &QAction::triggered, this, &MainWindow::showUnreadableFilesDialog);
    dossiers->addSeparator();
    QAction* purgeUnwatched = dossiers->addAction(QStringLiteral("Purger les dossiers non surveillés…"));
    connect(purgeUnwatched, &QAction::triggered, this, &MainWindow::purgeUnwatchedClicked);
    QAction* purgeData = dossiers->addAction(QStringLiteral("Supprimer des données…"));
    connect(purgeData, &QAction::triggered, this, &MainWindow::showPurgeDialog);

    QMenu* aide = menuBar()->addMenu(QStringLiteral("Aide"));
    QAction* maj = aide->addAction(QStringLiteral("Rechercher les mises à jour…"));
    connect(maj, &QAction::triggered, this, [this]() { checkForUpdates(true); });
    aide->addSeparator();
    QAction* apropos = aide->addAction(QStringLiteral("À propos de PhotoHub"));
    connect(apropos, &QAction::triggered, this, &MainWindow::showAbout);
}

// =============================================================================
// Mappage de chemins (persistance QSettings)
// =============================================================================

void MainWindow::loadMappings() {
    QSettings s(QStringLiteral("morfredus"), QStringLiteral("PhotoHub"));
    const int n = s.beginReadArray(QStringLiteral("pathMappings"));
    m_pathMappings.clear();
    for (int i = 0; i < n; ++i) {
        s.setArrayIndex(i);
        const QString local  = s.value(QStringLiteral("local")).toString();
        const QString server = s.value(QStringLiteral("server")).toString();
        if (!local.isEmpty() && !server.isEmpty())
            m_pathMappings.append({local, server});
    }
    s.endArray();
}

void MainWindow::saveMappings() {
    QSettings s(QStringLiteral("morfredus"), QStringLiteral("PhotoHub"));
    s.beginWriteArray(QStringLiteral("pathMappings"), m_pathMappings.size());
    for (int i = 0; i < m_pathMappings.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue(QStringLiteral("local"),  m_pathMappings[i].first);
        s.setValue(QStringLiteral("server"), m_pathMappings[i].second);
    }
    s.endArray();
}

// Traduit un chemin local Windows en chemin serveur Linux.
// Normalise les séparateurs (tous en '/') et compare sans tenir compte de la casse
// pour être robuste sur Windows (insensible à la casse) et les montages réseau.
// Exemple : "C:/Users/frede/Pictures/Photos/2016" + mappage
//           {"C:/Users/frede/Pictures" -> "/mnt/photos"}
//           => "/mnt/photos/Photos/2016"
QString MainWindow::applyPathMapping(const QString& localPath) const {
    const QString normLocal = QDir::fromNativeSeparators(localPath);
    for (const auto& [localRoot, serverRoot] : m_pathMappings) {
        const QString normRoot = QDir::fromNativeSeparators(localRoot);
        // Comparaison insensible à la casse (Windows).
        if (normLocal.toLower().startsWith(normRoot.toLower())) {
            // On remplace le préfixe localRoot par serverRoot.
            const QString tail = normLocal.mid(normRoot.length());
            // S'assurer qu'on a un '/' de séparation correct.
            if (tail.isEmpty())
                return serverRoot;
            if (tail.startsWith('/'))
                return serverRoot + tail;
            return serverRoot + '/' + tail;
        }
    }
    // Aucun mappage : on retourne le chemin avec séparateurs Unix au cas où
    // morfPhoto tourne localement (même machine, ex. WSL).
    return QDir::fromNativeSeparators(localPath);
}

// =============================================================================
// Dialogue de configuration des mappages
// =============================================================================

void MainWindow::showMappingsDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Mappage de chemins – PhotoHub"));
    dlg.resize(620, 320);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(8);
    layout->setContentsMargins(16, 16, 16, 16);

    // Explication.
    auto* info = new QLabel(
        QStringLiteral(
            "morfPhoto (Linux) accède aux photos via un montage réseau Samba/SMB <b>en lecture seule</b>.<br>"
            "Les fichiers restent sur Windows et ne sont jamais modifiés par morfPhoto.<br><br>"
            "Déclarez ici la correspondance entre votre dossier Windows local et son point de montage Linux.<br>"
            "Exemple : <b>C:\\Users\\&lt;vous&gt;\\Pictures</b> → <b>/mnt/photos_&lt;poste&gt;</b>"));
    info->setWordWrap(true);
    layout->addWidget(info);

    // Tableau (chemin local | chemin serveur).
    auto* table = new QTableWidget(0, 2);
    table->setHorizontalHeaderLabels({
        QStringLiteral("Chemin local (Windows)"),
        QStringLiteral("Chemin serveur (Linux)")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    // Charger les mappages existants.
    for (const auto& [loc, srv] : m_pathMappings) {
        const int row = table->rowCount();
        table->insertRow(row);
        table->setItem(row, 0, new QTableWidgetItem(loc));
        table->setItem(row, 1, new QTableWidgetItem(srv));
    }
    layout->addWidget(table, 1);

    // Boutons Ajouter / Supprimer.
    auto* editBtns = new QHBoxLayout;
    auto* addRowBtn = new QPushButton(QStringLiteral("Ajouter une ligne"));
    auto* delRowBtn = new QPushButton(QStringLiteral("Supprimer la ligne"));
    editBtns->addWidget(addRowBtn);
    editBtns->addWidget(delRowBtn);
    editBtns->addStretch(1);
    layout->addLayout(editBtns);

    connect(addRowBtn, &QPushButton::clicked, &dlg, [table]() {
        const int row = table->rowCount();
        table->insertRow(row);
        // Pré-remplir avec le dossier Images de l'utilisateur courant.
        const QString pictures = QDir::toNativeSeparators(
            QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
        table->setItem(row, 0, new QTableWidgetItem(pictures));
        table->setItem(row, 1, new QTableWidgetItem(predictedMountpoint()));
        table->setCurrentCell(row, 0);
        table->editItem(table->item(row, 0));
    });

    connect(delRowBtn, &QPushButton::clicked, &dlg, [table]() {
        const int row = table->currentRow();
        if (row >= 0) table->removeRow(row);
    });

    // OK / Annuler.
    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(btns);

    if (dlg.exec() != QDialog::Accepted)
        return;

    // Relire le tableau et sauvegarder.
    m_pathMappings.clear();
    for (int i = 0; i < table->rowCount(); ++i) {
        const QString loc = table->item(i, 0) ? table->item(i, 0)->text().trimmed() : QString();
        const QString srv = table->item(i, 1) ? table->item(i, 1)->text().trimmed() : QString();
        if (!loc.isEmpty() && !srv.isEmpty())
            m_pathMappings.append({loc, srv});
    }
    saveMappings();
    statusBar()->showMessage(QStringLiteral("Mappage de chemins mis à jour."), 3000);
}

// =============================================================================
// Assistant d'accès réseau
//
// Le montage SMB est le point le plus fragile de l'installation : un utilisateur
// non spécialiste bute sur le nom de compte Windows (souvent différent du dossier
// de profil), l'IP de la machine, la syntaxe de `mount`/`fstab`. PhotoHub tourne
// justement sur le PC où sont les photos : il connaît le chemin local, détecte le
// nom du PC, l'IP LAN et le compte Windows, crée le partage en lecture seule et
// génère les commandes du Pi déjà remplies. L'utilisateur n'a plus qu'à coller.
// =============================================================================

QString MainWindow::detectPcName() {
    const QString h = QHostInfo::localHostName();
    return h.isEmpty() ? QStringLiteral("MON-PC") : h;
}

QString MainWindow::detectLanIp() {
    // Première IPv4 privée non-loopback d'une interface active. On privilégie les
    // plages RFC 1918 (192.168/10/172.16-31) pour ignorer le virtuel (WSL, Docker…
    // qui restent possibles, mais on préfère une adresse de LAN réelle).
    const auto isPrivate = [](const QString& ip) {
        if (ip.startsWith(QStringLiteral("192.168."))) return true;
        if (ip.startsWith(QStringLiteral("10.")))      return true;
        const QRegularExpression r172(QStringLiteral("^172\\.(1[6-9]|2\\d|3[0-1])\\."));
        return r172.match(ip).hasMatch();
    };
    QString fallback;
    for (const QNetworkInterface& iface : QNetworkInterface::allInterfaces()) {
        const auto flags = iface.flags();
        if (!flags.testFlag(QNetworkInterface::IsUp) ||
            !flags.testFlag(QNetworkInterface::IsRunning) ||
            flags.testFlag(QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry& entry : iface.addressEntries()) {
            const QHostAddress addr = entry.ip();
            if (addr.protocol() != QAbstractSocket::IPv4Protocol)
                continue;
            const QString ip = addr.toString();
            if (isPrivate(ip))
                return ip;                 // idéal : une vraie adresse de LAN
            if (fallback.isEmpty())
                fallback = ip;             // à défaut, la première IPv4 trouvée
        }
    }
    return fallback;
}

QString MainWindow::detectWindowsUser() {
    // Le NOM DE COMPTE (pas le dossier de profil) : c'est lui qu'attend SMB.
    QString u = qEnvironmentVariable("USERNAME");
    if (u.isEmpty())
        u = qEnvironmentVariable("USER");
    return u;
}

QString MainWindow::shareNameFor(const QString& localRoot) {
    // Nom de partage propre à partir du dernier segment du chemin. Windows interdit
    // certains caractères ; on ne garde que l'alphanumérique, le tiret et l'underscore.
    const QString leaf = QDir(QDir::fromNativeSeparators(localRoot)).dirName();
    QString clean;
    for (const QChar c : leaf)
        if (c.isLetterOrNumber() || c == QLatin1Char('-') || c == QLatin1Char('_'))
            clean.append(c);
    if (clean.isEmpty())
        clean = QStringLiteral("Photos");
    return QStringLiteral("morfPhoto-") + clean;
}

QString MainWindow::canonicalSourceSlug() {
    // ASUS-DEV -> asus-dev ; jamais une IP. Meme convention que le serveur.
    QString s = detectPcName().trimmed().toLower();
    s.replace(QRegularExpression(QStringLiteral("[^a-z0-9._-]")), QStringLiteral("-"));
    while (s.startsWith(QLatin1Char('-')) || s.startsWith(QLatin1Char('.')))
        s.remove(0, 1);
    while (s.endsWith(QLatin1Char('-')) || s.endsWith(QLatin1Char('.')))
        s.chop(1);
    return s.isEmpty() ? QStringLiteral("pc") : s;
}

QString MainWindow::predictedMountpoint() {
    return QStringLiteral("/mnt/photos_%1").arg(canonicalSourceSlug());
}

void MainWindow::showNetworkAccessDialog() {
    // morfPhoto sur CE PC : rien a partager ni a monter, le mode manuel (qui explique
    // la declaration de la racine) est le bon outil.
    const QString host = QUrl(m_client->baseUrl()).host();
    bool sameMachine = host == QLatin1String("localhost");
    if (!sameMachine && !host.isEmpty()) {
        const QHostAddress addr(host);
        sameMachine = !addr.isNull() && QNetworkInterface::allAddresses().contains(addr);
    }
    if (sameMachine) {
        showManualNetworkDialog();
        return;
    }

    NetworkAccessContext ctx;
    ctx.client       = m_client;
    ctx.pcName       = detectPcName();
    ctx.lanIp        = detectLanIp();
    ctx.winUser      = detectWindowsUser();
    ctx.mappings     = m_pathMappings;
    ctx.shareNameFor = [](const QString& root) { return shareNameFor(root); };
    ctx.onMounted    = [this](const QString& localRoot, const QString& mountpoint) {
        // Memorise « dossier local -> chemin vu par morfPhoto » (cree le mappage au besoin).
        const QString key = QDir::fromNativeSeparators(localRoot);
        bool found = false;
        for (auto& m : m_pathMappings)
            if (QDir::fromNativeSeparators(m.first) == key) {
                m.second = mountpoint;
                found = true;
            }
        if (!found)
            m_pathMappings.append({key, mountpoint});
        saveMappings();
    };

    NetworkAccessWizard wizard(ctx, this);
    wizard.exec();
    if (wizard.manualRequested())
        showManualNetworkDialog();
    checkSourcesHealth();
}

void MainWindow::showManualNetworkDialog() {
    if (m_pathMappings.isEmpty()) {
        const auto answer = QMessageBox::question(this, QStringLiteral("Assistant d'accès réseau"),
            QStringLiteral("Aucun mappage de chemins n'est configuré.\n\n"
                           "L'assistant part d'un mappage (dossier local ↔ chemin vu par "
                           "morfPhoto) pour préparer le partage et les commandes.\n\n"
                           "Ouvrir maintenant « Mappage de chemins… » ?"));
        if (answer == QMessageBox::Yes)
            showMappingsDialog();
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Assistant d'accès réseau – PhotoHub"));
    dlg.resize(720, 620);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(8);
    layout->setContentsMargins(16, 16, 16, 16);

    const QString pc   = detectPcName();
    const QString ip   = detectLanIp();
    const QString user = detectWindowsUser();

    auto* intro = new QLabel(QStringLiteral(
        "Cet assistant prépare l'accès de morfPhoto à vos photos. Par défaut en "
        "<b>lecture seule</b> ; pour qualifier vos journées, cochez « Source qualifiable » "
        "(morfPhoto écrit alors le seul fichier de contexte <code>.morfphoto.json</code>, "
        "jamais vos photos). morfPhoto peut tourner "
        "sur un serveur Linux (Raspberry Pi ou autre), sur ce PC, ou sur un autre PC "
        "Windows : <b>choisissez la situation</b>, les étapes s'adaptent."));
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* detected = new QLabel(QStringLiteral(
        "Détecté automatiquement : PC <b>%1</b> · adresse <b>%2</b> · compte Windows <b>%3</b>")
        .arg(pc, ip.isEmpty() ? QStringLiteral("(introuvable)") : ip,
             user.isEmpty() ? QStringLiteral("(introuvable)") : user));
    detected->setWordWrap(true);
    detected->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(detected);

    // Où tourne morfPhoto ? Le choix commande toute la suite : partage + montage
    // réseau (serveur Linux), rien du tout (même machine), ou partage + racine UNC
    // (autre PC Windows). Les index correspondent aux cas testés dans refresh().
    auto* topoRow = new QHBoxLayout;
    topoRow->addWidget(new QLabel(QStringLiteral("morfPhoto tourne sur :")));
    auto* topoCombo = new QComboBox;
    topoCombo->addItem(QStringLiteral("Un serveur Linux (Raspberry Pi ou autre) - photos partagées depuis ce PC"));
    topoCombo->addItem(QStringLiteral("Ce PC Windows - morfPhoto et les photos sur la même machine"));
    topoCombo->addItem(QStringLiteral("Un autre PC Windows - photos partagées depuis ce PC"));
    topoRow->addWidget(topoCombo, 1);
    layout->addLayout(topoRow);

    // Choix du mappage à préparer (dossier local ↔ chemin vu par morfPhoto).
    auto* mapRow = new QHBoxLayout;
    mapRow->addWidget(new QLabel(QStringLiteral("Dossier à partager :")));
    auto* mapCombo = new QComboBox;
    for (const auto& [loc, srv] : m_pathMappings)
        mapCombo->addItem(QStringLiteral("%1  →  %2").arg(QDir::toNativeSeparators(loc), srv));
    mapRow->addWidget(mapCombo, 1);
    layout->addLayout(mapRow);

    // Étape 1 : partage Windows (seulement quand morfPhoto est sur une AUTRE machine).
    auto* step1Label = new QLabel(QStringLiteral("<b>Étape 1 - sur ce PC (Windows) : partager le dossier</b>"));
    layout->addWidget(step1Label);
    auto* winCmd = new QPlainTextEdit;
    winCmd->setReadOnly(true);
    winCmd->setMaximumHeight(70);
    winCmd->setFont(QFont(QStringLiteral("Consolas"), 9));
    layout->addWidget(winCmd);
    auto* winBtns = new QHBoxLayout;
    auto* createBtn = new QPushButton(QStringLiteral("Créer le partage (administrateur)"));
    auto* copyWinBtn = new QPushButton(QStringLiteral("Copier la commande"));
    winBtns->addWidget(createBtn);
    winBtns->addWidget(copyWinBtn);
    winBtns->addStretch(1);
    layout->addLayout(winBtns);

    // Étape 2 : ce qu'il faut faire sur la machine morfPhoto (montage réseau,
    // racine UNC, ou simple déclaration locale - selon la topologie choisie).
    auto* step2Label = new QLabel;
    layout->addWidget(step2Label);
    auto* serverCmd = new QPlainTextEdit;
    serverCmd->setReadOnly(true);
    serverCmd->setFont(QFont(QStringLiteral("Consolas"), 9));
    layout->addWidget(serverCmd, 1);
    auto* copyServerBtn = new QPushButton(QStringLiteral("Copier"));
    layout->addWidget(copyServerBtn);

    // Identifiants du montage, éditables avant l'envoi. L'identifiant SMB validé
    // est le nom d'utilisateur Windows de la machine, y compris si la session est
    // liée à un compte Microsoft (ce n'est PAS l'e-mail). Le mot de passe, lui,
    // change : session locale, ou mot de passe Microsoft. Jamais le PIN.
    auto* credBox = new QWidget;
    auto* credLay = new QVBoxLayout(credBox);
    credLay->setContentsMargins(0, 0, 0, 0);
    credLay->addWidget(new QLabel(QStringLiteral(
        "<b>Identifiants Windows pour l'accès réseau</b>")));
    auto* localRadio = new QRadioButton(QStringLiteral("Compte Windows local"));
    auto* msRadio = new QRadioButton(QStringLiteral("Compte Windows lié à un compte Microsoft"));
    localRadio->setChecked(true);
    auto* typeGroup = new QButtonGroup(&dlg);
    typeGroup->addButton(localRadio);
    typeGroup->addButton(msRadio);
    credLay->addWidget(localRadio);
    credLay->addWidget(msRadio);
    auto* userRow = new QHBoxLayout;
    userRow->addWidget(new QLabel(QStringLiteral("Nom d'utilisateur :")));
    auto* userEdit = new QLineEdit(user);
    userEdit->setPlaceholderText(QStringLiteral(
        "nom d'utilisateur Windows de cette machine (ex. Fred)"));
    userRow->addWidget(userEdit, 1);
    credLay->addLayout(userRow);
    auto* pwdRow = new QHBoxLayout;
    pwdRow->addWidget(new QLabel(QStringLiteral("Mot de passe :")));
    auto* pwdEdit = new QLineEdit;
    pwdEdit->setEchoMode(QLineEdit::Password);
    pwdRow->addWidget(pwdEdit, 1);
    credLay->addLayout(pwdRow);
    auto* pwdHint = new QLabel;
    pwdHint->setWordWrap(true);
    pwdHint->setStyleSheet(QStringLiteral("color:#e09000;"));
    credLay->addWidget(pwdHint);
    const auto refreshPwdHint = [pwdEdit, pwdHint, localRadio]() {
        if (localRadio->isChecked()) {
            pwdEdit->setPlaceholderText(QStringLiteral(
                "mot de passe de session Windows (pas le PIN)"));
            pwdHint->setText(QStringLiteral(
                "<b>Compte local :</b> utilisez votre mot de passe de session Windows.<br>"
                "<b>Compte Microsoft :</b> utilisez le mot de passe de votre compte Microsoft.<br>"
                "Dans les deux cas, l'identifiant est le <b>nom d'utilisateur Windows</b> "
                "de cette machine, pas l'adresse e-mail, et jamais le PIN Windows Hello, "
                "l'empreinte, la reconnaissance faciale ou une passkey."));
        } else {
            pwdEdit->setPlaceholderText(QStringLiteral(
                "mot de passe du compte Microsoft associé (pas le PIN)"));
            pwdHint->setText(QStringLiteral(
                "La session est liée à Microsoft : l'identifiant reste le "
                "<b>nom Windows de cette machine</b> (pas l'e-mail). Le mot de passe "
                "est celui du <b>compte Microsoft</b>, pas le PIN Windows Hello."));
        }
    };
    connect(localRadio, &QRadioButton::toggled, &dlg, [refreshPwdHint](bool) { refreshPwdHint(); });
    refreshPwdHint();
    layout->addWidget(credBox);

    // Un-clic (serveur Linux) : au lieu de coller les commandes de l'étape 2, envoyer
    // la config directement à morfPhoto (comme « Envoyer la config » de SiteWatch).
    // morfPhoto monte alors le partage en lecture seule via son helper privilégié.
    // Multi-machine : chaque poste pousse SA source, sans écraser les autres.
    auto* pushBtn = new QPushButton(QStringLiteral("Envoyer la config au serveur morfPhoto (recommandé)"));
    pushBtn->setStyleSheet(QStringLiteral("font-weight:bold; padding:6px;"));
    layout->addWidget(pushBtn);
    auto* pushHint = new QLabel(QStringLiteral(
        "Évite le terminal : le serveur monte le partage tout seul et l'ajoute à ses racines. "
        "L'étape 1 (partage de ce dossier) reste nécessaire. Le mot de passe n'est utilisé "
        "qu'une fois pour le montage et n'est jamais conservé par le service."));
    pushHint->setWordWrap(true);
    pushHint->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(pushHint);

    // Source qualifiable : montage en lecture/écriture pour que morfPhoto puisse écrire
    // le contexte (.morfphoto.json) à côté des photos. Coché par défaut (cas courant :
    // ta photothèque). Décoche pour une archive à protéger en lecture seule.
    auto* writableChk = new QCheckBox(
        QStringLiteral("Source qualifiable (autoriser l'écriture du contexte)"));
    writableChk->setChecked(true);
    layout->addWidget(writableChk);
    auto* writableHint = new QLabel(QStringLiteral(
        "Monte le partage en lecture/écriture pour que morfPhoto y écrive le fichier "
        "de contexte <code>.morfphoto.json</code> - il n'écrit que ce fichier, jamais "
        "tes photos. Décoche pour une archive à garder en lecture seule (elle ne sera "
        "alors pas qualifiable). Le partage Windows doit autoriser l'écriture à ce compte."));
    writableHint->setWordWrap(true);
    writableHint->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(writableHint);

    // Note mot de passe : utile seulement pour un montage SMB depuis Linux (fichier
    // d'identifiants). Masquée dans les autres cas.
    auto* note = new QLabel(QStringLiteral(
        "<span style='color:#e09000;'>Le PIN Windows Hello, l'empreinte, la "
        "reconnaissance faciale ou une passkey ne sont <b>pas</b> le mot de passe "
        "SMB. Compte local : mot de passe de session. Compte Microsoft : mot de "
        "passe du compte Microsoft. Identifiant dans les deux cas : le nom "
        "Windows de cette machine (détecté : « %1 »), pas l'adresse e-mail. "
        "Un mot de passe vide est refusé. Il n'est pas nécessaire de créer un "
        "compte technique dédié.</span>")
        .arg(user.isEmpty() ? QStringLiteral("Windows") : user));
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* stepsLabel = new QLabel(QStringLiteral("<b>État de la configuration</b>"));
    layout->addWidget(stepsLabel);
    auto* stepsView = new QPlainTextEdit;
    stepsView->setReadOnly(true);
    stepsView->setMaximumHeight(180);
    stepsView->setFont(QFont(QStringLiteral("Consolas"), 9));
    stepsView->setPlaceholderText(QStringLiteral(
        "Les étapes s'afficheront ici après l'envoi de la configuration."));
    layout->addWidget(stepsView);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(btns);

    // (Re)génère les blocs selon la topologie ET le mappage sélectionnés. Trois cas :
    //   0 = serveur Linux : partage SMB ici + montage cifs là-bas ;
    //   1 = ce PC : rien à partager, juste déclarer le dossier local dans roots ;
    //   2 = autre PC Windows : partage SMB ici + racine UNC là-bas (aucun montage).
    const auto refresh = [&, this]() {
        const int i = mapCombo->currentIndex();
        if (i < 0 || i >= m_pathMappings.size())
            return;
        const int topo = topoCombo->currentIndex();
        const bool needShare = (topo == 0 || topo == 2);   // photos partagées depuis ce PC
        const bool linuxMount = (topo == 0);               // montage cifs + fichier d'identifiants
        // Source qualifiable : partage/montage en lecture/écriture pour que morfPhoto y
        // écrive le sidecar de contexte. Sinon lecture seule (archive). Choix sans objet
        // quand morfPhoto est sur cette machine (topo 1) : il écrit alors en local.
        const bool writable = writableChk->isChecked();
        const QString shareRight = writable ? QStringLiteral("CHANGE") : QStringLiteral("READ");
        const QString shareRemark = writable ? QStringLiteral("morfPhoto - lecture/ecriture (qualification)")
                                             : QStringLiteral("morfPhoto - lecture seule");
        const QString cifsMode = writable ? QStringLiteral("rw") : QStringLiteral("ro");

        const QString localRoot  = m_pathMappings[i].first;
        const QString share = shareNameFor(localRoot);
        const QString ipShown   = ip.isEmpty() ? QStringLiteral("IP_DU_PC") : ip;
        const QString pcShown   = pc.isEmpty() ? QStringLiteral("NOM_DU_PC") : pc;
        const QString userShown = user.isEmpty() ? QStringLiteral("VOTRE_COMPTE") : user;

        const QString credFile = QStringLiteral("/etc/morfsystem/smb-photos-%1.cred")
                                     .arg(canonicalSourceSlug());
        const QString mountPath = predictedMountpoint();
        // Chemin que morfPhoto verra (à mettre dans "roots") selon la topologie :
        //   Linux  -> /mnt/photos_<hostname> (jamais /mnt/photos générique) ;
        //   ce PC  -> le dossier local lui-même (slashs avant, identité) ;
        //   autre PC Windows -> une racine UNC vers le partage de ce PC.
        QString serverRoot;
        if (topo == 0)      serverRoot = mountPath;
        else if (topo == 1) serverRoot = QDir::fromNativeSeparators(localRoot);
        else                serverRoot = QStringLiteral("//%1/%2").arg(pcShown, share);

        // Étape 1 (partage) : visible seulement quand morfPhoto est ailleurs. La case
        // « Source qualifiable » ne concerne que ce cas (un partage est créé).
        step1Label->setVisible(needShare);
        winCmd->setVisible(needShare);
        createBtn->setVisible(needShare);
        copyWinBtn->setVisible(needShare);
        writableChk->setVisible(needShare);
        writableHint->setVisible(needShare);
        if (needShare)
            // À lancer dans une invite ADMINISTRATEUR (net share exige l'élévation ;
            // sinon « erreur système 5 »). CHANGE = écriture (qualification) ; READ = archive.
            winCmd->setPlainText(QStringLiteral(
                "net share %1=\"%2\" /GRANT:%3,%4 /REMARK:\"%5\"")
                .arg(share, QDir::toNativeSeparators(localRoot), userShown, shareRight, shareRemark));

        // Note mot de passe : seulement pour le montage Linux (fichier d'identifiants).
        note->setVisible(linuxMount);

        // Bouton un-clic : uniquement pour le serveur Linux (topo 0), le seul cas où
        // morfPhoto sait monter lui-même. Les deux autres topologies restent manuelles.
        pushBtn->setVisible(topo == 0);
        pushHint->setVisible(topo == 0);
        credBox->setVisible(topo == 0);
        stepsLabel->setVisible(topo == 0);
        stepsView->setVisible(topo == 0);

        if (topo == 0) {
            // Serveur Linux : installer cifs-utils au besoin, monter (ro ou rw selon la
            // case « qualifiable »), rendre le montage permanent, déclarer la racine.
            // uid/gid 1000 = utilisateur du service morfPhoto (à vérifier avec `id`).
            step2Label->setText(QStringLiteral("<b>Étape 2 - sur le serveur Linux (à coller dans un terminal)</b>"));
            serverCmd->setPlainText(QStringLiteral(
                "# Client SMB (si absent) : sudo apt install -y cifs-utils\n"
                "sudo mkdir -p %1\n"
                "sudo tee %5 >/dev/null <<'EOF'\n"
                "username=%2\n"
                "password=VOTRE_MOT_DE_PASSE_WINDOWS\n"
                "EOF\n"
                "sudo chmod 600 %5\n"
                "sudo chown root:root %5\n"
                "sudo mount -t cifs //%3/%4 %1 -o credentials=%5,%6,uid=1000,gid=1000,iocharset=utf8,vers=3.0\n"
                "findmnt -t cifs %1 && ls %1\n"
                "\n"
                "# Montage permanent (au redémarrage), seulement après validation :\n"
                "echo '//%3/%4 %1 cifs credentials=%5,%6,uid=1000,gid=1000,iocharset=utf8,vers=3.0,nofail,x-systemd.automount 0 0' | sudo tee -a /etc/fstab\n"
                "sudo systemctl daemon-reload\n"
                "\n"
                "# Enfin : ajouter \"%1\" au champ \"roots\" de morfphoto.json (sans retirer les racines existantes), valider le JSON, puis redémarrer morfPhoto.")
                .arg(serverRoot, userShown, ipShown, share, credFile, cifsMode));
        } else if (topo == 1) {
            // Ce PC : morfPhoto et les photos sur la même machine. Aucun partage,
            // aucun montage : il suffit de déclarer le dossier local dans roots.
            step2Label->setText(QStringLiteral("<b>Sur cette machine - configuration de morfPhoto</b>"));
            serverCmd->setPlainText(QStringLiteral(
                "# morfPhoto et les photos sont sur cette machine : aucun partage, aucun montage.\n"
                "# Dans morfphoto.json (à côté du binaire morfPhoto), déclarez le dossier local\n"
                "# (en slashs avant) dans \"roots\" :\n"
                "\n"
                "    \"roots\": [ \"%1\" ]\n"
                "\n"
                "# exiftool.exe doit être présent dans le PATH.\n"
                "# Dans PhotoHub, aucun mappage n'est nécessaire (le chemin local EST le chemin serveur).")
                .arg(serverRoot));
        } else {
            // Autre PC Windows : partage ici, puis racine UNC là-bas (pas de montage).
            step2Label->setText(QStringLiteral("<b>Étape 2 - sur l'autre PC Windows - configuration de morfPhoto</b>"));
            serverCmd->setPlainText(QStringLiteral(
                "# morfPhoto tourne sur un autre PC Windows : aucun montage à faire.\n"
                "# Dans son morfphoto.json (à côté du binaire morfPhoto), déclarez la racine UNC :\n"
                "\n"
                "    \"roots\": [ \"%1\" ]\n"
                "\n"
                "# Le compte qui EXÉCUTE le service morfPhoto doit avoir accès au partage \\\\%2\\%3.\n"
                "# exiftool.exe doit être présent dans le PATH de cette machine.")
                .arg(serverRoot, pcShown, share));
        }
    };
    connect(topoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [refresh](int){ refresh(); });
    connect(mapCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), &dlg, [refresh](int){ refresh(); });
    // Basculer « Source qualifiable » réécrit aussitôt les commandes affichées (ro/rw).
    connect(writableChk, &QCheckBox::toggled, &dlg, [refresh](bool){ refresh(); });
    refresh();

    connect(copyWinBtn, &QPushButton::clicked, &dlg, [winCmd]() {
        QGuiApplication::clipboard()->setText(winCmd->toPlainText());
    });
    connect(copyServerBtn, &QPushButton::clicked, &dlg, [serverCmd]() {
        QGuiApplication::clipboard()->setText(serverCmd->toPlainText());
    });

    // Un-clic : pousser la source vers morfPhoto (topologie serveur Linux). Remplace
    // le copier-coller des commandes de l'étape 2.
    connect(pushBtn, &QPushButton::clicked, &dlg, [&, this]() {
        if (!m_client->hasBase()) {
            QMessageBox::information(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Aucun serveur morfPhoto sélectionné. Choisissez-en un dans la "
                               "barre de PhotoHub, puis réessayez."));
            return;
        }
        const int i = mapCombo->currentIndex();
        if (i < 0 || i >= m_pathMappings.size())
            return;
        if (ip.isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Adresse IP de ce PC introuvable : impossible de composer le partage."));
            return;
        }
        const QString localRoot = m_pathMappings[i].first;
        const QString share     = shareNameFor(localRoot);
        const QString account   = userEdit->text().trimmed();
        const QString pwd       = pwdEdit->text();
        if (account.isEmpty() || pwd.isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Renseignez le nom d'utilisateur Windows ET le mot de passe "
                               "avant d'envoyer la config.\n\n"
                               "L'identifiant est le nom de session Windows de cette machine "
                               "(pas l'e-mail Microsoft).\n"
                               "Compte local : mot de passe de session.\n"
                               "Compte Microsoft : mot de passe du compte Microsoft.\n"
                               "Jamais le PIN Windows Hello."));
            return;
        }
        pushBtn->setEnabled(false);
        stepsView->setPlainText(QStringLiteral("Vérification du serveur morfPhoto…"));
        const QString hostname = pc;
        const bool writable = writableChk->isChecked();
        m_client->checkSourcesReady(
            [this, i, stepsView, pushBtn, ip, share, account, pwd, hostname, writable](bool ready, const QJsonObject& readyReport) {
                if (!ready) {
                    stepsView->setPlainText(formatSourceReport(readyReport));
                    pushBtn->setEnabled(true);
                    QMessageBox::warning(pushBtn->window(), QStringLiteral("PhotoHub"),
                        readyReport.value(QStringLiteral("detail")).toString(
                            QStringLiteral("morfPhoto n'est pas pret a monter une source "
                                           "(helper privilegie). Reinstaller le paquet "
                                           "morfPhoto sur le serveur.")));
                    return;
                }
                stepsView->setPlainText(QStringLiteral("Envoi de la configuration…"));
                m_client->pushSource(ip, share, account, pwd, hostname, writable,
            [this, i, stepsView, pushBtn](bool ok, const QJsonObject& report) {
                stepsView->setPlainText(formatSourceReport(report));
                const QString mountpoint = report.value(QStringLiteral("mountpoint")).toString();
                if (!ok) {
                    pushBtn->setEnabled(true);
                    return;
                }
                if (!mountpoint.isEmpty() && i >= 0 && i < m_pathMappings.size()) {
                    m_pathMappings[i].second = mountpoint;
                    saveMappings();
                }
                const bool waitRestart = report.value(QStringLiteral("restart_needed")).toBool();
                if (waitRestart)
                    stepsView->appendPlainText(QStringLiteral("\nAttente du redémarrage de morfPhoto…"));
                m_client->confirmSourceRoot(mountpoint, waitRestart,
                    [stepsView, pushBtn](bool confirmed, const QJsonObject& extra) {
                        QString extraText;
                        extraText += QStringLiteral("\n%1  %2")
                            .arg(stepLabel(QStringLiteral("service_active")), -38)
                            .arg(extra.value(QStringLiteral("service_active")).toBool()
                                     ? QStringLiteral("✓") : QStringLiteral("✗"));
                        extraText += QStringLiteral("\n%1  %2")
                            .arg(stepLabel(QStringLiteral("root_in_api")), -38)
                            .arg(extra.value(QStringLiteral("root_in_api")).toBool()
                                     ? QStringLiteral("✓") : QStringLiteral("✗"));
                        if (!confirmed) {
                            extraText += QStringLiteral(
                                "\n\nmorfPhoto a redémarré mais la racine est absente de l'API, "
                                "ou le service n'est pas opérationnel.");
                        }
                        stepsView->appendPlainText(extraText);
                        pushBtn->setEnabled(true);
                    }, pushBtn);   // contexte : enfant du dialogue, meurt avec lui
            }, pushBtn);
            }, &dlg);
    });

#ifdef Q_OS_WIN
    connect(createBtn, &QPushButton::clicked, &dlg, [&, this]() {
        const int i = mapCombo->currentIndex();
        if (i < 0 || i >= m_pathMappings.size())
            return;
        const QString localRoot = QDir::toNativeSeparators(m_pathMappings[i].first);
        const QString share = shareNameFor(m_pathMappings[i].first);
        const QString userShown = user.isEmpty() ? QString() : user;
        if (userShown.isEmpty()) {
            QMessageBox::warning(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Compte Windows introuvable : créez le partage à la main "
                               "avec la commande affichée (en tant qu'administrateur)."));
            return;
        }
        // Échapper les apostrophes pour PowerShell (doublage).
        const auto psq = [](const QString& v) { return psQuote(v); };
        // Source qualifiable : partage en écriture (Change) + NTFS Modify pour le compte,
        // afin que morfPhoto puisse écrire le sidecar de contexte. Sinon lecture seule.
        const bool writable = writableChk->isChecked();
        const QString accessRight   = writable ? QStringLiteral("Change") : QStringLiteral("Read");
        const QString newAccessArg  = writable ? QStringLiteral("-ChangeAccess") : QStringLiteral("-ReadAccess");
        const QString shareDesc     = writable ? QStringLiteral("morfPhoto - lecture/ecriture (qualification)")
                                               : QStringLiteral("morfPhoto - lecture seule");
        // NTFS : accorder Modify au compte quand on veut l'écriture (le droit de partage
        // seul ne suffit pas ; l'effectif est le plus restrictif des deux).
        const QString ntfsLine = writable
            ? QStringLiteral("icacls $p /grant \"$($u):(OI)(CI)M\" | Out-Null\n")
            : QString();
        // Script élévé : crée le partage, ou (s'il existe) garantit le bon niveau d'accès.
        const QString script = QStringLiteral(
            "$ErrorActionPreference='Stop'\n"
            "$n='%1'; $p='%2'; $u='%3'\n"
            "if (Get-SmbShare -Name $n -ErrorAction SilentlyContinue) {\n"
            "  Grant-SmbShareAccess -Name $n -AccountName $u -AccessRight %4 -Force | Out-Null\n"
            "} else {\n"
            "  New-SmbShare -Name $n -Path $p %5 $u -Description '%6' | Out-Null\n"
            "}\n"
            "%7"
            "Write-Host 'Partage pret'\n")
            .arg(psq(share), psq(localRoot), psq(userShown), accessRight, newAccessArg, shareDesc, ntfsLine);
        // Fichier temporaire à nom ALÉATOIRE créé en exclusivité (droits propriétaire
        // seul) : un nom fixe dans %TEMP% laisserait un autre processus le remplacer
        // avant l'élévation UAC, et le script s'exécuterait alors en administrateur.
        // Le script s'efface lui-même (première ligne), d'où autoRemove=false.
        QTemporaryFile f(QDir(QDir::tempPath()).filePath(QStringLiteral("photohub-share-XXXXXX.ps1")));
        f.setAutoRemove(false);
        if (!f.open()) {
            QMessageBox::warning(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Impossible d'écrire le script temporaire."));
            return;
        }
        const QString scriptPath = f.fileName();
        f.write(QByteArrayLiteral("Remove-Item -LiteralPath $PSCommandPath -Force "
                                  "-ErrorAction SilentlyContinue\n") + script.toUtf8());
        f.close();
        // Lance une élévation UAC : PowerShell rejoue le script en administrateur.
        const bool ok = QProcess::startDetached(QStringLiteral("powershell"), {
            QStringLiteral("-NoProfile"), QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
            QStringLiteral("-Command"),
            QStringLiteral("Start-Process powershell -Verb RunAs -ArgumentList "
                           "'-NoProfile','-ExecutionPolicy','Bypass','-File','\"%1\"'").arg(psQuote(scriptPath))});
        if (ok)
            QMessageBox::information(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Une fenêtre d'autorisation (UAC) va s'ouvrir pour créer le "
                               "partage « %1 » (%2).\n\nAcceptez-la, puis passez à "
                               "l'étape 2 sur le Pi.")
                    .arg(share, writable ? QStringLiteral("lecture/écriture, qualification")
                                         : QStringLiteral("lecture seule")));
        else
            QMessageBox::warning(&dlg, QStringLiteral("Assistant d'accès réseau"),
                QStringLiteral("Lancement de PowerShell impossible. Créez le partage à la main "
                               "avec la commande affichée (en tant qu'administrateur)."));
    });
#else
    createBtn->setEnabled(false);
    createBtn->setToolTip(QStringLiteral("Création automatique disponible sous Windows uniquement."));
#endif

    dlg.exec();
}

// =============================================================================
// Mises à jour / À propos
// =============================================================================

void MainWindow::checkForUpdates(bool manual) {
    // Même mécanisme que SiteWatch / ComponentHub (morfUpdate, GitHub Releases).
    morfupdate::morfUpdateConfig cfg;
    cfg.owner          = QStringLiteral("morfredus");
    cfg.repo           = QStringLiteral("PhotoHub");
    cfg.currentVersion = QStringLiteral(PHOTOHUB_VERSION);
    // manual : affiche aussi « à jour » et les erreurs ; démarrage : silencieux.
    morfupdate::checkAndNotify(this, QStringLiteral("PhotoHub"), cfg, /*silentIfUpToDate=*/!manual);
}

void MainWindow::showAbout() {
    QMessageBox::about(this, QStringLiteral("À propos de PhotoHub"),
        QStringLiteral("<b>PhotoHub</b> %1<br><br>"
                       "Application desktop du domaine photo de morfSystem.<br>"
                       "Client de <b>morfPhoto</b> : découverte par capacité "
                       "<code>photo_index</code>, gestion des dossiers surveillés et "
                       "de l'indexation. Ne lit jamais les fichiers, ne connaît pas la base.<br><br>"
                       "© 2026 morfredus - GPL-3.0-only").arg(QStringLiteral(PHOTOHUB_VERSION)));
}

// =============================================================================
// Découverte
// =============================================================================

void MainWindow::onSourcesChanged() {
    const QList<ServiceInfo> found = m_discovery->withCapability(QLatin1String(kCapPhoto));
    const QString current = m_sourceCombo->currentData().toString();

    m_sourceCombo->blockSignals(true);
    m_sourceCombo->clear();
    int restore = -1;
    for (const ServiceInfo& s : found) {
        m_sourceCombo->addItem(s.label(), s.baseUrl());
        if (s.baseUrl() == current)
            restore = m_sourceCombo->count() - 1;
    }
    m_sourceCombo->blockSignals(false);

    if (found.isEmpty()) {
        m_connLabel->setText(QStringLiteral("Aucun morfPhoto détecté sur le réseau."));
        m_client->setBaseUrl(QString());
    } else if (restore >= 0) {
        m_sourceCombo->setCurrentIndex(restore);        // conserve le choix courant
    } else {
        m_sourceCombo->setCurrentIndex(0);              // auto-sélection du premier
        onSourceSelected(0);
    }

    // Enrichissement optionnel : bouton vers morfAnalytics si au moins une instance
    // annonce la capacité. L'instance CIBLE et l'URL finale sont choisies au clic,
    // en fonction du morfPhoto sélectionné (voir openAnalyticsClicked) : le contexte
    // et l'hôte sont ainsi conservés même quand plusieurs machines du parc tournent.
    const QList<ServiceInfo> analytics = m_discovery->withCapability(QLatin1String(kCapAnalytics));
    m_analyticsBtn->setVisible(!analytics.isEmpty());

    // La qualification des contextes s'appuie sur le morfPhoto sélectionné.
    m_contextsBtn->setEnabled(!found.isEmpty());
}

void MainWindow::onSourceSelected(int index) {
    if (index < 0) return;
    const QString url = m_sourceCombo->itemData(index).toString();
    m_client->setBaseUrl(url);
    m_client->setApiKey(ApiKeyStore::load(url));   // vide si ce serveur n'exige pas de cle
    m_authPrompted = false;
    m_libDetail = QJsonObject();
    m_libStatus = QJsonObject();
    m_libHasBlock = false;
    updateLibraryPanel();
    m_client->fetchLibrarySidecars([this](const QJsonObject& r) {
        m_libDetail = r;
        updateLibraryPanel();
    }, this);
    m_connLabel->setText(QStringLiteral("Connecté à %1").arg(m_sourceCombo->itemText(index)));
    statusBar()->clearMessage();   // le message « Recherche de morfPhoto… » n'a plus lieu d'être
    m_contextsBtn->setEnabled(true);
    m_client->refreshAll();
    checkSourcesHealth();
}

void MainWindow::checkSourcesHealth() {
    if (!m_client->hasBase())
        return;
    m_client->fetchSources([this](const QJsonArray& items) {
        const QString pc = detectPcName();
        const QString ip = detectLanIp();
        QStringList lines;
        bool mine = false;   // une source injoignable est celle de CE PC : on sait la reconfigurer
        for (const QJsonValue& v : items) {
            const QJsonObject s = v.toObject();
            if (s.value(QStringLiteral("reachable")).toBool(true))
                continue;
            const QString name = s.value(QStringLiteral("hostname")).toString();
            const QString host = s.value(QStringLiteral("host")).toString();
            if (name.compare(pc, Qt::CaseInsensitive) == 0) {
                mine = true;
                const QHostAddress recorded(host);
                const bool ipChanged = !recorded.isNull() && !ip.isEmpty() && host != ip;
                lines << (ipChanged
                    ? QStringLiteral("Le serveur n'atteint plus ce PC : il utilise l'adresse %1, "
                                     "mais ce PC est maintenant en %2.").arg(host, ip)
                    : QStringLiteral("Le serveur n'atteint plus ce PC (%1). Vérifiez qu'il est "
                                     "allumé sur le réseau, ou reconfigurez l'accès.").arg(name));
            } else {
                lines << QStringLiteral("La machine « %1 » est injoignable depuis le serveur "
                                        "(éteinte ou hors réseau ?).").arg(name);
            }
        }
        m_accessBannerText->setText(lines.join(QLatin1Char('\n')));
        m_accessBannerBtn->setVisible(mine);
        m_accessBanner->setVisible(!lines.isEmpty());
    });
}

// =============================================================================
// Retours de morfPhoto
// =============================================================================

void MainWindow::onSummary(const QJsonObject& s) {
    const auto num = [&s](const char* k) { return QString::number(s.value(QLatin1String(k)).toInt()); };
    m_statFiles->setText(num("files_present"));
    m_statCameras->setText(num("cameras"));
    m_statLenses->setText(num("lenses"));
    m_statFolders->setText(num("folders_active"));
    m_statMissing->setText(num("files_missing"));
}

void MainWindow::onFolders(const QJsonArray& folders) {
    // Séparer les dossiers RETIRÉS (retrait doux, deleted_at renseigné) des dossiers
    // surveillés : la fenêtre principale ne montre que ces derniers, pour ne pas
    // l'encombrer. Les retirés vivent dans une fenêtre dédiée (Fichier > Dossiers
    // retirés). m_folders reste aligné sur les lignes du tableau (selectedFolderId).
    m_folders = QJsonArray();
    m_removedFolders = QJsonArray();
    for (const QJsonValue& v : folders) {
        const QJsonObject f = v.toObject();
        if (f.value(QStringLiteral("deleted_at")).isNull())
            m_folders.append(f);
        else
            m_removedFolders.append(f);
    }

    m_foldersTable->setRowCount(m_folders.size());
    for (int i = 0; i < m_folders.size(); ++i) {
        const QJsonObject f = m_folders[i].toObject();
        m_foldersTable->setItem(i, 0, new QTableWidgetItem(f.value(QStringLiteral("path")).toString()));
        m_foldersTable->setItem(i, 1, new QTableWidgetItem(folderState(f)));
        m_foldersTable->setItem(i, 2, new QTableWidgetItem(folderSupport(f)));
    }

    // Refléter le nombre de retirés dans l'entrée de menu (grisée si aucun).
    if (m_removedAction) {
        const int n = m_removedFolders.size();
        m_removedAction->setText(n > 0
            ? QStringLiteral("Dossiers retirés (%1)…").arg(n)
            : QStringLiteral("Dossiers retirés…"));
        m_removedAction->setEnabled(n > 0);
    }
}

void MainWindow::updateLibraryPanel() {
    // morfPhoto sans bloc `library` (version anterieure a 0.19.0) : rien a montrer.
    if (!m_libHasBlock) {
        setLibraryTabVisible(false);
        m_folderAlert->setVisible(false);
        return;
    }
    setLibraryTabVisible(true);
    if (!m_libStatus.value(QStringLiteral("enabled")).toBool()) {
        m_libSummary->setText(QStringLiteral(
            "Bibliothèque éteinte. Pour lire la note, les étiquettes et les mots-clés posés par darktable, "
            "Lightroom, digiKam ou un autre logiciel, nommer au moins un fournisseur dans le champ "
            "« sidecars.providers » de la configuration de morfPhoto."));
        m_libTable->setVisible(false);
        m_libFooter->setVisible(false);
        return;
    }
    // Noms lisibles des fournisseurs (l'identifiant de morfPhoto reste la cle).
    static const QHash<QString, QString> kNames{
        {QStringLiteral("darktable"), QStringLiteral("darktable")},
        {QStringLiteral("xmp"), QStringLiteral("XMP générique (Lightroom, digiKam, Bridge…)")},
        {QStringLiteral("dxo"), QStringLiteral("DxO PhotoLab")},
        {QStringLiteral("lightcraft"), QStringLiteral("Lightcraft (drapeau)")},
        {QStringLiteral("file"), QStringLiteral("XMP embarqué dans l'image")},
    };
    const QJsonObject bySource = m_libStatus.value(QStringLiteral("by_source")).toObject();
    const int withSidecar = m_libStatus.value(QStringLiteral("photos_with_sidecar")).toInt();
    m_libSummary->setText(withSidecar > 0
        ? QStringLiteral("%1 photo%2 portent un sidecar.").arg(QLocale().toString(withSidecar))
              .arg(withSidecar > 1 ? QStringLiteral("s") : QString())
        : QStringLiteral("Aucun sidecar détecté pour l'instant (lancer une indexation après avoir activé la bibliothèque)."));
    const QJsonArray providers = m_libStatus.value(QStringLiteral("providers")).toArray();
    m_libTable->setVisible(true);
    m_libTable->setRowCount(providers.size());
    for (int i = 0; i < providers.size(); ++i) {
        const QString id = providers[i].toString();
        m_libTable->setItem(i, 0, new QTableWidgetItem(kNames.value(id, id)));
        auto* count = new QTableWidgetItem(QLocale().toString(bySource.value(id).toInt()));
        count->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_libTable->setItem(i, 1, count);
    }
    // Hauteur au plus juste : la table ne doit pas pousser les dossiers hors de la fenetre.
    // Hauteurs REELLES (lignes ajustees au contenu, en-tete par son sizeHint) : le calcul
    // avec defaultSectionSize() ignorait la hauteur effective des lignes et l'en-tete pas
    // encore affiche (0), d'ou une table trop courte qui passait sous le pied de page.
    m_libTable->resizeRowsToContents();
    m_libTable->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    // Hauteur MAXIMALE (pas fixe) : la table prend sa hauteur naturelle quand il y a la place et
    // se comprime sinon, sans jamais passer sous le pied de page.
    m_libTable->setMaximumHeight(m_libTable->horizontalHeader()->sizeHint().height()
                                 + m_libTable->verticalHeader()->length()
                                 + 2 * m_libTable->frameWidth() + 4);

    // Detail du rapport : photos sans sidecar, sidecars illisibles.
    QStringList foot;
    if (m_libDetail.contains(QStringLiteral("without_sidecar")))
        foot << QStringLiteral("%1 sans sidecar").arg(QLocale().toString(m_libDetail.value(QStringLiteral("without_sidecar")).toInt()));
    const int unreadable = m_libDetail.value(QStringLiteral("unreadable")).toInt();
    if (unreadable > 0)
        // Lien cliquable (couleur explicite : le style de lien par defaut jure sur fond sombre).
        foot << QStringLiteral("<a href=\"unreadable\" style=\"color:#e0a030\">%1 sidecar%2 illisible%2</a>")
                    .arg(unreadable).arg(unreadable > 1 ? QStringLiteral("s") : QString());
    // Meme constat repris en tete de l'onglet Dossiers : on n'a pas a ouvrir Sidecars pour le voir.
    m_folderAlert->setVisible(unreadable > 0);
    if (unreadable > 0)
        m_folderAlert->setText(QStringLiteral(
            "<a href=\"sidecars\" style=\"color:#e0a030\">&#9888; %1 sidecar%2 illisible%2 : voir l'onglet Sidecars</a>")
                .arg(unreadable).arg(unreadable > 1 ? QStringLiteral("s") : QString()));
    m_libFooter->setVisible(!foot.isEmpty());
    m_libFooter->setText(foot.join(QStringLiteral("  ·  ")));
    m_libFooter->setStyleSheet(unreadable > 0 ? QStringLiteral("color:#e0a030") : QStringLiteral("color:#99a1ad"));
}

// Montre un fichier dans le gestionnaire de fichiers du systeme. Windows : Explorateur avec le
// fichier selectionne (/select, en argument natif : QProcess ne doit pas re-echapper les
// guillemets). Linux : pas de commande portable pour selectionner un fichier, on ouvre son
// dossier avec le gestionnaire par defaut (xdg-open via QDesktopServices). Rend false si ni le
// fichier ni son dossier n'existent sur cette machine.
static bool revealInFileManager(const QString& nativePath) {
    const QFileInfo fi(nativePath);
    if (!fi.exists() && !fi.dir().exists())
        return false;
#if defined(Q_OS_WIN)
    if (fi.exists()) {
        QProcess p;
        p.setProgram(QStringLiteral("explorer.exe"));
        p.setNativeArguments(QStringLiteral("/select,\"%1\"").arg(QDir::toNativeSeparators(fi.absoluteFilePath())));
        return p.startDetached();
    }
#elif defined(Q_OS_MACOS)
    if (fi.exists())
        return QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), fi.absoluteFilePath()});
#endif
    return QDesktopServices::openUrl(QUrl::fromLocalFile(fi.exists() ? fi.absolutePath() : fi.dir().absolutePath()));
}

void MainWindow::showUnreadableSidecarsDialog() {
    m_client->fetchUnreadableSidecars([this](const QJsonObject& r) {
        // Objet vide = la requete a echoue : le service morfPhoto ne connait pas encore cette
        // liste (route ajoutee en 0.25.0). Distinct d'une liste vide (reponse 200 sans element).
        if (!r.contains(QStringLiteral("items"))) {
            QMessageBox::information(this, QStringLiteral("Sidecars illisibles"),
                QStringLiteral("La liste détaillée n'est pas disponible.\n\n"
                               "PhotoHub est à jour, mais le service morfPhoto auquel il est connecté "
                               "(%1) ne propose pas encore cette fonction : il faut le mettre à jour "
                               "en version 0.25.0 ou plus.").arg(m_sourceCombo->currentText()));
            return;
        }
        const QJsonArray items = r.value(QStringLiteral("items")).toArray();
        if (items.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Sidecars illisibles"),
                QStringLiteral("Aucun sidecar illisible actuellement."));
            return;
        }
        const int total = r.value(QStringLiteral("total")).toInt(items.size());
        QString head = QStringLiteral("%1 sidecar(s) illisible(s)").arg(total);
        if (r.value(QStringLiteral("truncated")).toBool())
            head += QStringLiteral(" (les %1 premiers affichés)").arg(items.size());
        showPathListDialog(QStringLiteral("Sidecars illisibles"), head, items, QStringLiteral("Sidecar"),
                           QStringLiteral("sidecar_name"), QStringLiteral("sidecar_path"));
    }, this);
}

void MainWindow::showPathListDialog(const QString& title, const QString& head, const QJsonArray& items,
                                    const QString& column, const QString& nameKey, const QString& pathKey) {
    auto* dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setWindowTitle(title);
    dlg->resize(860, 440);
    auto* lay = new QVBoxLayout(dlg);
    auto* hint = new QLabel(head + QStringLiteral(". Double-clic : ouvrir dans l'explorateur. "
                                                   "Clic droit : copier le chemin."));
    hint->setWordWrap(true);
    lay->addWidget(hint);

    auto* table = new QTableWidget(items.size(), 2, dlg);
    table->setHorizontalHeaderLabels({column, QStringLiteral("Chemin local")});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setColumnWidth(0, 240);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setContextMenuPolicy(Qt::CustomContextMenu);
    for (int i = 0; i < items.size(); ++i) {
        const QJsonObject o = items[i].toObject();
        const QString server = o.value(pathKey).toString();
        // Chemin local d'apres les mappages ; sans mappage, le chemin serveur tel quel
        // (juste si PhotoHub tourne sur la meme machine que morfPhoto).
        QString local = photohub::serverToLocalPath(m_pathMappings, server);
        const bool mapped = !local.isEmpty();
        if (!mapped)
            local = QDir::toNativeSeparators(server);
        auto* name = new QTableWidgetItem(nameKey.isEmpty() ? QFileInfo(server).fileName()
                                                             : o.value(nameKey).toString());
        auto* path = new QTableWidgetItem(local);
        path->setData(Qt::UserRole, server);          // chemin serveur d'origine
        path->setToolTip(mapped ? local : QStringLiteral("%1\n(aucun mappage ne couvre ce chemin : "
                                                          "voir Fichier > Mappage de chemins)").arg(server));
        table->setItem(i, 0, name);
        table->setItem(i, 1, path);
    }
    lay->addWidget(table, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, dlg);
    connect(buttons, &QDialogButtonBox::rejected, dlg, &QDialog::close);
    lay->addWidget(buttons);

    auto localAt = [table](int row) {
        return table->item(row, 1) ? table->item(row, 1)->text() : QString();
    };
    auto reveal = [this, localAt](int row) {
        if (row < 0) return;
        if (!revealInFileManager(localAt(row)))
            statusBar()->showMessage(QStringLiteral("Chemin introuvable sur cette machine : configurer "
                                                    "le mappage (Fichier > Mappage de chemins)."), 6000);
    };
    connect(table, &QTableWidget::cellDoubleClicked, dlg, [reveal](int row, int) { reveal(row); });
    connect(table, &QTableWidget::customContextMenuRequested, dlg, [this, table, localAt, reveal](const QPoint& pos) {
        const int row = table->rowAt(pos.y());
        if (row < 0) return;
        table->selectRow(row);
        QMenu menu(table);
        QAction* copyLocal  = menu.addAction(QStringLiteral("Copier le chemin local"));
        QAction* copyServer = menu.addAction(QStringLiteral("Copier le chemin serveur"));
        menu.addSeparator();
        QAction* open = menu.addAction(QStringLiteral("Ouvrir dans l'explorateur"));
        QAction* chosen = menu.exec(table->viewport()->mapToGlobal(pos));
        if (chosen == copyLocal)
            QGuiApplication::clipboard()->setText(localAt(row));
        else if (chosen == copyServer)
            QGuiApplication::clipboard()->setText(table->item(row, 1)->data(Qt::UserRole).toString());
        else if (chosen == open)
            reveal(row);
    });
    dlg->show();
}

void MainWindow::showUnreadableFilesDialog() {
    if (!m_client->hasBase()) {
        statusBar()->showMessage(QStringLiteral("Aucun morfPhoto sélectionné."), 4000);
        return;
    }
    m_client->fetchUnreadableFiles([this](const QJsonObject& r) {
        const QString title = QStringLiteral("Fichiers illisibles");
        if (!r.contains(QStringLiteral("items"))) {
            QMessageBox::information(this, title, QStringLiteral(
                "La liste n'est pas disponible : mettre à jour morfPhoto en version 0.31.0 ou plus."));
            return;
        }
        const QJsonArray items = r.value(QStringLiteral("items")).toArray();
        if (items.isEmpty()) {
            QMessageBox::information(this, title, QStringLiteral(
                "Aucun fichier illisible. Après une mise à jour de morfPhoto, une réindexation "
                "complète est nécessaire pour les repérer."));
            return;
        }
        QString head = QStringLiteral("%1 fichier(s) illisible(s) : vides, abîmés ou qui ne sont pas des images")
                           .arg(r.value(QStringLiteral("total")).toInt(items.size()));
        if (r.value(QStringLiteral("truncated")).toBool())
            head += QStringLiteral(" (les %1 premiers affichés)").arg(items.size());
        showPathListDialog(title, head, items, QStringLiteral("Fichier"), QString(), QStringLiteral("path"));
    });
}

// Les dossiers retirés d'un coup, puis les dossiers disparus du disque, une question chacun.
// Rien n'est effacé avant la dernière réponse : Annuler laisse tout en place. « Non » est le
// choix par défaut, une touche pressée trop vite ne doit rien effacer.
void MainWindow::purgeUnwatchedClicked() {
    if (!m_client->hasBase()) {
        statusBar()->showMessage(QStringLiteral("Aucun morfPhoto sélectionné."), 4000);
        return;
    }
    m_client->fetchFoldersOnDisk([this](const QJsonArray& folders) {
        const QString title = QStringLiteral("Purger les dossiers non surveillés");
        int removed = 0;
        QList<QJsonObject> gone;
        for (const QJsonValue& v : folders) {
            const QJsonObject f = v.toObject();
            if (!f.value(QStringLiteral("deleted_at")).isNull())
                ++removed;
            else if (f.value(QStringLiteral("gone")).toBool())
                gone << f;
        }
        if (removed == 0 && gone.isEmpty()) {
            QMessageBox::information(this, title, QStringLiteral(
                "Aucun dossier retiré ni disparu du disque : rien à purger."));
            return;
        }
        const bool purgeRemoved = removed > 0 && QMessageBox::warning(this, title, QStringLiteral(
            "Effacer de morfPhoto les données des %1 dossier(s) non surveillé(s) ?\n\n"
            "Cette action est irréversible : seule une nouvelle indexation les ferait revenir. "
            "Les photos sur le disque ne sont pas touchées.").arg(removed),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
        QList<int> confirmed;
        for (const QJsonObject& f : gone) {
            const auto answer = QMessageBox::warning(this, title, QStringLiteral(
                "%1 est introuvable sur le disque.\n\nS'il est sur une clé USB, un disque externe "
                "ou un partage réseau non connecté, répondre Non.\n\nEffacer ses données ? Cette "
                "action est irréversible.").arg(f.value(QStringLiteral("path")).toString()),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::No);
            if (answer == QMessageBox::Cancel)
                return;
            if (answer == QMessageBox::Yes)
                confirmed << f.value(QStringLiteral("id")).toInt();
        }
        if (purgeRemoved)
            m_client->purge(QStringLiteral("removed"), QVariant());
        for (int id : confirmed)
            m_client->purge(QStringLiteral("folder"), id);
    });
}

QString MainWindow::remainingText(qint64 seconds) {
    if (seconds < 60) return QStringLiteral("moins d'une minute");
    const qint64 minutes = (seconds + 30) / 60;
    if (minutes < 60) return QStringLiteral("environ %1 min").arg(minutes);
    return QStringLiteral("environ %1 h %2 min").arg(minutes / 60).arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

void MainWindow::onIndexStatus(const QJsonObject& status) {
    const bool indexing = status.value(QStringLiteral("state")).toString() == QLatin1String("indexing");
    // Réindexation conseillée : seulement hors passe (pendant une passe complète, elle est déjà en cours).
    const QJsonObject re = status.value(QStringLiteral("needs_reindex")).toObject();
    const bool reNeeded = !indexing && re.value(QStringLiteral("needed")).toBool();
    m_reindexHint->setVisible(reNeeded);
    if (reNeeded)
        m_reindexHint->setText(QStringLiteral(
            "Réindexation complète conseillée : les %1 photos ont été lues avec moins de détails que ce que "
            "morfPhoto sait lire maintenant (niveau %2 sur %3). Les informations manquantes n'arrivent que par "
            "une lecture complète, qui peut être longue ; le travail peut continuer pendant ce temps.")
            .arg(QLocale().toString(re.value(QStringLiteral("photos")).toInt()))
            .arg(re.value(QStringLiteral("read_level")).toInt())
            .arg(re.value(QStringLiteral("required_level")).toInt()));
    // Bibliotheque : le bloc arrive a chaque rafraichissement ; le rapport detaille n'est
    // redemande qu'a la fin d'une passe (c'est la qu'il change).
    m_libHasBlock = status.contains(QStringLiteral("library"));
    m_libStatus = status.value(QStringLiteral("library")).toObject();
    updateLibraryPanel();
    if (m_wasIndexing && !indexing && m_libStatus.value(QStringLiteral("enabled")).toBool()) {
        m_client->fetchLibrarySidecars([this](const QJsonObject& r) {
            m_libDetail = r;
            updateLibraryPanel();
        }, this);
    }
    m_wasIndexing = indexing;
    m_progress->setVisible(indexing);
    // Pendant une passe, interroger plus souvent : un gros dossier ne doit pas
    // laisser la barre figée 3 secondes d'affilée.
    m_refresh->setInterval(indexing ? 400 : 3000);
    if (indexing) {
        const QJsonObject prog = status.value(QStringLiteral("progress")).toObject();
        const int foldersTotal = prog.value(QStringLiteral("folders_total")).toInt();
        const int foldersDone  = prog.value(QStringLiteral("folders_done")).toInt();
        const qint64 filesSeen = static_cast<qint64>(
            prog.value(QStringLiteral("files_seen")).toDouble());
        const QJsonValue pctVal = prog.value(QStringLiteral("percent"));
        // Une seule ligne : perception d'avancement. Le bilan (connus, ajoutés…)
        // n'a de sens qu'une fois la passe close, dans le bloc ci-dessous.
        const int folderNo = foldersTotal <= 0
            ? 0
            : qBound(1, foldersDone < foldersTotal ? foldersDone + 1 : foldersTotal,
                     foldersTotal);
        QString txt = QStringLiteral("Indexation…");
        if (folderNo > 0)
            txt += QStringLiteral(" dossier %1/%2").arg(folderNo).arg(foldersTotal);
        // « X / N photos traitées » : un compteur chiffré évite l'effet « bloqué à 99 % »
        // quand les derniers fichiers (nouveaux, lus en entier sur le réseau) sont lents.
        // Tant que le total n'est pas final (parcours en cours), il est précédé de « ~ ».
        const qint64 filesTotal = static_cast<qint64>(
            prog.value(QStringLiteral("files_total")).toDouble());
        const bool totalFinal = prog.value(QStringLiteral("files_total_final")).toBool();
        if (filesTotal > 0) {
            txt += QStringLiteral(" · %1 / %2%3 photos traitées")
                       .arg(QLocale().toString(filesSeen), totalFinal ? QString() : QStringLiteral("~"),
                            QLocale().toString(filesTotal));
        } else {
            txt += QStringLiteral(" · %1 photos traitées").arg(QLocale().toString(filesSeen));
        }
        // Temps restant, calculé par morfPhoto sur l'allure de la dernière minute (absent au début).
        const QString phase = prog.value(QStringLiteral("phase")).toString();
        if (phase == QLatin1String("counting"))
            txt = QStringLiteral("Comptage des photos…");
        else if (phase == QLatin1String("library"))
            txt += QStringLiteral(" · lecture des sidecars…");
        const QJsonValue eta = prog.value(QStringLiteral("eta_seconds"));
        if (eta.isDouble())
            txt += QStringLiteral(" · %1 restantes").arg(remainingText(static_cast<qint64>(eta.toDouble())));
        m_indexLabel->setText(txt);

        m_progress->setTextVisible(true);
        if (pctVal.isDouble()) {
            m_progress->setRange(0, 100);
            m_progress->setFormat(QStringLiteral("%p%"));
            m_progress->setValue(qBound(0, qRound(pctVal.toDouble()), 100));
        } else {
            m_progress->setRange(0, 0);
            m_progress->setFormat(QString());
        }
        return;
    }
    // Cadence de l'indexation automatique (exposée par morfPhoto). Utile pour voir
    // d'un coup d'œil si une passe de fond tourne, et à quelle fréquence, ou si tout
    // se fait à la demande. Le bouton « indexer les changements » reste la voie manuelle.
    const QJsonObject watch = status.value(QStringLiteral("watch")).toObject();
    m_watch = watch;
    QString autoTxt;
    if (watch.contains(QStringLiteral("auto"))) {
        if (!watch.value(QStringLiteral("auto")).toBool()) {
            autoTxt = QStringLiteral("  ·  auto désactivée (à la demande)");
        } else {
            const qint64 ms = static_cast<qint64>(watch.value(QStringLiteral("interval_ms")).toDouble());
            QString every;
            if (ms % 86400000 == 0)
                every = (ms / 86400000 == 1) ? QStringLiteral("une fois par jour")
                                             : QStringLiteral("tous les %1 jours").arg(ms / 86400000);
            else if (ms % 3600000 == 0) every = QStringLiteral("toutes les %1 h").arg(ms / 3600000);
            else if (ms % 60000 == 0)   every = QStringLiteral("toutes les %1 min").arg(ms / 60000);
            else                        every = QStringLiteral("toutes les %1 s").arg(ms / 1000);
            autoTxt = QStringLiteral("  ·  auto : %1").arg(every);
        }
    }

    const QJsonObject run = status.value(QStringLiteral("last_run")).toObject();
    if (run.isEmpty()) {
        m_indexLabel->setText(QStringLiteral("Aucune indexation encore exécutée.%1").arg(autoTxt));
        return;
    }
    const int seen      = run.value(QStringLiteral("files_seen")).toInt();
    const int created   = run.value(QStringLiteral("files_new")).toInt();
    const int updated   = run.value(QStringLiteral("files_updated")).toInt();
    const int missing   = run.value(QStringLiteral("files_missing")).toInt();
    const int errors    = run.value(QStringLiteral("errors_count")).toInt();
    const int folders   = run.value(QStringLiteral("folders_total")).toInt();
    const int unchanged = qMax(0, seen - created - updated);
    QString summary = QStringLiteral(
        "Indexation terminée\n"
        "%1 fichiers examinés\n"
        "%2 déjà connus\n"
        "%3 ajoutés\n"
        "%4 mis à jour\n"
        "%5 disparus\n"
        "%6 erreur%7")
                          .arg(QLocale().toString(seen))
                          .arg(QLocale().toString(unchanged))
                          .arg(QLocale().toString(created))
                          .arg(QLocale().toString(updated))
                          .arg(QLocale().toString(missing))
                          .arg(QLocale().toString(errors))
                          .arg(errors > 1 ? QStringLiteral("s") : QString());
    if (folders > 0)
        summary += QStringLiteral("\n%1 dossiers parcourus").arg(folders);
    summary += autoTxt;
    m_indexLabel->setText(summary);
}

void MainWindow::onActionResult(bool ok, const QString& message) {
    statusBar()->showMessage(message, 5000);
    if (!ok)
        QMessageBox::warning(this, QStringLiteral("PhotoHub"), message);
}

void MainWindow::onAuthRequired(bool hadKey) {
    m_connLabel->setText(hadKey
        ? QStringLiteral("Clé d'API refusée par ce morfPhoto.")
        : QStringLiteral("Ce morfPhoto exige une clé d'API."));
    // Une seule fenetre par selection : plusieurs requetes en vol recevront ce 401
    // en meme temps, la personne ne doit pas voir dix dialogues d'affilee.
    if (m_authPrompted)
        return;
    m_authPrompted = true;
    QTimer::singleShot(0, this, [this, hadKey] { showApiKeyDialog(hadKey); });
}

void MainWindow::showApiKeyDialog(bool refused) {
    const QString url = m_client->baseUrl();
    if (url.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Clé d'API"),
            QStringLiteral("Aucun morfPhoto n'est sélectionné."));
        return;
    }
    const QString label = refused
        ? QStringLiteral("La clé d'API est refusée par %1.\nSaisir la bonne clé (vide pour l'oublier) :").arg(url)
        : QStringLiteral("Clé d'API de %1 (le champ « api_key » ou la variable MORFPHOTO_API_KEY du serveur).\n"
                         "Laisser vide si le serveur n'en exige pas :").arg(url);
    bool ok = false;
    const QString key = QInputDialog::getText(this, QStringLiteral("Clé d'API"), label,
                                              QLineEdit::Password, QString(), &ok).trimmed();
    if (!ok)
        return;
    ApiKeyStore::save(url, key);
    m_client->setApiKey(key);
    m_authPrompted = false;      // un nouveau 401 pourra redemander
    m_client->refreshAll();
}

void MainWindow::onFailed(const QString& message) {
    statusBar()->showMessage(QStringLiteral("morfPhoto injoignable : %1").arg(message), 4000);
}

void MainWindow::onRoots(const QStringList& roots) {
    m_allowedRoots = roots;
    if (roots.isEmpty())
        m_rootsLabel->setText(QStringLiteral("Racines autorisées : aucune. "
            "Déclarer un périmètre dans la configuration de morfPhoto (champ « roots »)."));
    else
        m_rootsLabel->setText(QStringLiteral("Racines autorisées : %1").arg(roots.join(QStringLiteral("  ·  "))));
}

// =============================================================================
// Actions dossiers
// =============================================================================

int MainWindow::selectedFolderId(bool* enabled) const {
    const int row = m_foldersTable->currentRow();
    if (row < 0 || row >= m_folders.size())
        return -1;
    const QJsonObject f = m_folders[row].toObject();
    if (enabled) *enabled = f.value(QStringLiteral("enabled")).toInt() == 1;
    return f.value(QStringLiteral("id")).toInt();
}

QJsonObject MainWindow::selectedFolder() const {
    const int row = m_foldersTable->currentRow();
    if (row < 0 || row >= m_folders.size())
        return {};
    return m_folders[row].toObject();
}

// -----------------------------------------------------------------------------
// addFolderClicked
//
// Workflow cross-platform :
//   1. QFileDialog ouvre le dossier Pictures local (Windows) : navigation naturelle.
//   2. applyPathMapping() traduit le chemin local en chemin serveur si un mappage
//      est configuré (ex. C:\Users\frede\Pictures\2016 → /mnt/photos/2016).
//   3. Un dialogue de confirmation affiche les deux chemins et laisse l'utilisateur
//      corriger le chemin serveur si nécessaire.
//   4. morfPhoto reçoit le chemin serveur et reste l'autorité finale.
//
// Si aucun mappage n'est configuré, le dialogue de confirmation affiche un
// avertissement et laisse l'utilisateur saisir le chemin serveur à la main.
// -----------------------------------------------------------------------------
void MainWindow::addFolderClicked() {
    if (!m_client->hasBase()) {
        statusBar()->showMessage(QStringLiteral("Aucun morfPhoto sélectionné."), 4000);
        return;
    }
    if (m_allowedRoots.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("PhotoHub"),
            QStringLiteral("Aucune racine autorisée n'est configurée dans morfPhoto.\n\n"
                           "Ajouter le périmètre voulu au champ « roots » de sa configuration "
                           "(morfphoto.json), puis redémarrer morfPhoto."));
        return;
    }

    // Étape 1 : sélection d'UN OU PLUSIEURS dossiers locaux. Un CD contient souvent
    // plusieurs dossiers (par année, par événement) : les ajouter un par un serait
    // pénible. Le sélecteur natif Windows ne sait pas choisir plusieurs dossiers ;
    // on passe donc par le sélecteur Qt (non natif) et on active la sélection
    // multiple sur sa vue interne (Ctrl/Maj pour cocher plusieurs entrées d'un même
    // dossier parent, ex. les dossiers d'un CD).
    const QString startDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QFileDialog fileDlg(this, QStringLiteral("Sélectionner un ou plusieurs dossiers (Ctrl/Maj pour plusieurs)"),
                        startDir);
    fileDlg.setFileMode(QFileDialog::Directory);
    fileDlg.setOption(QFileDialog::ShowDirsOnly, true);
    fileDlg.setOption(QFileDialog::DontUseNativeDialog, true);   // requis pour la multi-sélection
    if (auto* lv = fileDlg.findChild<QListView*>(QStringLiteral("listView")))
        lv->setSelectionMode(QAbstractItemView::ExtendedSelection);
    if (auto* tv = fileDlg.findChild<QTreeView*>())
        tv->setSelectionMode(QAbstractItemView::ExtendedSelection);
    QStringList localDirs;
    if (fileDlg.exec() == QDialog::Accepted)
        localDirs = fileDlg.selectedFiles();
    localDirs.removeAll(QString());
    if (localDirs.isEmpty())
        return;

    // Étape 2 : dialogue de confirmation. Une ligne par dossier : chemin local (fixe)
    // et chemin serveur (éditable, pré-rempli par le mappage). L'utilisateur corrige
    // au besoin le chemin envoyé à morfPhoto.
    QDialog dlg(this);
    dlg.setWindowTitle(localDirs.size() > 1 ? QStringLiteral("Confirmer les dossiers à ajouter")
                                            : QStringLiteral("Confirmer le dossier à ajouter"));
    dlg.resize(680, 440);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    layout->addWidget(new QLabel(QStringLiteral(
        "%1 dossier(s) sélectionné(s). Le <b>chemin serveur</b> (colonne de droite) est "
        "ce qui sera envoyé à morfPhoto ; corrigez-le si un mappage manque.")
        .arg(localDirs.size())));

    auto* table = new QTableWidget(localDirs.size(), 2);
    table->setHorizontalHeaderLabels(
        {QStringLiteral("Dossier local"), QStringLiteral("Chemin serveur morfPhoto (éditable)")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    bool anyUnmapped = false;
    for (int i = 0; i < localDirs.size(); ++i) {
        const QString local  = localDirs[i];
        const QString server = applyPathMapping(local);
        if (server == QDir::fromNativeSeparators(local))
            anyUnmapped = true;
        auto* locItem = new QTableWidgetItem(QDir::toNativeSeparators(local));
        locItem->setFlags(locItem->flags() & ~Qt::ItemIsEditable);   // informatif
        table->setItem(i, 0, locItem);
        table->setItem(i, 1, new QTableWidgetItem(server));
    }
    layout->addWidget(table, 1);

    if (anyUnmapped) {
        auto* warn = new QLabel(
            QStringLiteral("<span style='color:#e09000;'>⚠ Un ou plusieurs dossiers n'ont "
                           "pas de mappage : vérifiez leur chemin serveur ci-dessus. "
                           "(<i>Fichier &gt; Mappage de chemins…</i>)</span>"));
        warn->setWordWrap(true);
        layout->addWidget(warn);
    }

    auto* rootsInfo = new QLabel(
        QStringLiteral("Racines autorisées : %1").arg(m_allowedRoots.join(QStringLiteral("  ·  "))));
    rootsInfo->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    rootsInfo->setWordWrap(true);
    layout->addWidget(rootsInfo);

    // --- Support amovible (CD/DVD, disque d'archive), appliqué à TOUS les dossiers ---
    // Cas d'usage principal : plusieurs dossiers d'un même CD partagent le même volume.
    // morfPhoto NE marque JAMAIS disparues les photos d'un dossier amovible support absent.
    auto* removableChk = new QCheckBox(
        QStringLiteral("Support amovible (CD/DVD, disque d'archive) - appliqué à tous les dossiers ci-dessus"));
    layout->addWidget(removableChk);
    auto* removableHint = new QLabel(
        QStringLiteral("Ne jamais marquer ses photos disparues quand le support est absent : "
                       "l'archive reste dans la base et dans les analyses, support éjecté."));
    removableHint->setWordWrap(true);
    removableHint->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(removableHint);

    auto* volRow = new QHBoxLayout;
    volRow->addWidget(new QLabel(QStringLiteral("Nom du support :")));
    auto* volEdit = new QLineEdit;
    volEdit->setPlaceholderText(QStringLiteral("ex. PHOTOS-2015 (pour reconnaître le disque)"));
    volEdit->setEnabled(false);   // pertinent seulement pour un support amovible
    volRow->addWidget(volEdit, 1);
    layout->addLayout(volRow);
    connect(removableChk, &QCheckBox::toggled, volEdit, &QLineEdit::setEnabled);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    btns->button(QDialogButtonBox::Ok)->setText(
        localDirs.size() > 1 ? QStringLiteral("Ajouter les %1 dossiers").arg(localDirs.size())
                             : QStringLiteral("Ajouter"));
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(btns);

    if (dlg.exec() != QDialog::Accepted)
        return;

    // morfPhoto est l'autorité finale : il valide le périmètre, l'existence de chaque
    // dossier et les droits. Un dossier en échec remonte via onActionResult sans
    // empêcher les autres. Le support amovible et le nom de volume valent pour tous.
    const bool removable = removableChk->isChecked();
    const QString vol = removable ? volEdit->text().trimmed() : QString();
    int sent = 0;
    for (int i = 0; i < table->rowCount(); ++i) {
        const QString server = table->item(i, 1) ? table->item(i, 1)->text().trimmed() : QString();
        if (server.isEmpty())
            continue;
        m_client->addFolder(server, removable, vol);
        ++sent;
    }
    if (sent > 0)
        statusBar()->showMessage(QStringLiteral("%1 dossier(s) envoyé(s) à morfPhoto.").arg(sent), 4000);
}

void MainWindow::toggleFolderClicked() {
    bool enabled = false;
    const int id = selectedFolderId(&enabled);
    if (id < 0) { statusBar()->showMessage(QStringLiteral("Sélectionner un dossier."), 3000); return; }
    m_client->setFolderEnabled(id, !enabled);
}

void MainWindow::removeFolderClicked() {
    const int id = selectedFolderId();
    if (id < 0) { statusBar()->showMessage(QStringLiteral("Sélectionner un dossier."), 3000); return; }
    const auto answer = QMessageBox::question(this, QStringLiteral("Retirer le dossier"),
        QStringLiteral("Retirer ce dossier de la surveillance ?\n\n"
                       "L'historique est conservé (retrait doux) : les fichiers sont "
                       "marqués absents, jamais supprimés."));
    if (answer == QMessageBox::Yes)
        m_client->removeFolder(id);
}

// -----------------------------------------------------------------------------
// editMediaClicked
//
// Régler APRÈS COUP le caractère amovible d'une sélection et le nom de son volume :
// un dossier ordinaire déclaré trop vite peut devenir « archive CD », ou l'inverse.
// -----------------------------------------------------------------------------
void MainWindow::editMediaClicked() {
    const QJsonObject f = selectedFolder();
    if (f.isEmpty()) { statusBar()->showMessage(QStringLiteral("Sélectionner un dossier."), 3000); return; }
    const int id = f.value(QStringLiteral("id")).toInt();
    const bool removableNow = f.value(QStringLiteral("removable")).toInt() == 1;
    const QString volNow = f.value(QStringLiteral("volume_label")).toString();

    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Support du dossier – PhotoHub"));
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    auto* info = new QLabel(
        QStringLiteral("Un support amovible (CD/DVD, disque d'archive) : morfPhoto ne "
                       "marque jamais ses photos disparues quand le support est absent. "
                       "Elles restent dans la base et dans les analyses, support éjecté "
                       "et même après un redémarrage."));
    info->setWordWrap(true);
    info->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(info);

    layout->addWidget(new QLabel(QDir::toNativeSeparators(f.value(QStringLiteral("path")).toString())));

    auto* removableChk = new QCheckBox(QStringLiteral("Support amovible"));
    removableChk->setChecked(removableNow);
    layout->addWidget(removableChk);

    auto* volRow = new QHBoxLayout;
    volRow->addWidget(new QLabel(QStringLiteral("Nom du support :")));
    auto* volEdit = new QLineEdit(volNow);
    volEdit->setPlaceholderText(QStringLiteral("ex. PHOTOS-2015"));
    volEdit->setEnabled(removableNow);
    volRow->addWidget(volEdit, 1);
    layout->addLayout(volRow);
    connect(removableChk, &QCheckBox::toggled, volEdit, &QLineEdit::setEnabled);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    layout->addWidget(btns);

    if (dlg.exec() != QDialog::Accepted)
        return;
    const bool removable = removableChk->isChecked();
    m_client->setFolderMedia(id, removable, removable ? volEdit->text().trimmed() : QString());
}

// -----------------------------------------------------------------------------
// toggleAnalyticsExclusionClicked
//
// Sortir (ou réintégrer) une sélection des analyses SANS effacer ses données. Geste
// réversible et non destructif : les photos restent indexées, seuls les agrégats de
// morfAnalytics les ignorent. À distinguer nettement de la suppression.
// -----------------------------------------------------------------------------
void MainWindow::toggleAnalyticsExclusionClicked() {
    const QJsonObject f = selectedFolder();
    if (f.isEmpty()) { statusBar()->showMessage(QStringLiteral("Sélectionner un dossier."), 3000); return; }
    const int id = f.value(QStringLiteral("id")).toInt();
    const bool excluded = f.value(QStringLiteral("analytics_excluded")).toInt() == 1;
    m_client->setFolderAnalyticsExcluded(id, !excluded);
}

// -----------------------------------------------------------------------------
// showPurgeDialog
//
// Suppression DÉFINITIVE de données côté morfPhoto (irréversible), sélective ou
// totale. Distincte du retrait doux (qui conserve l'historique) : ici les lignes
// sont vraiment effacées. On récupère d'abord les années et boîtiers connus pour
// proposer des choix, puis on confronte l'utilisateur à une confirmation ferme.
// -----------------------------------------------------------------------------
void MainWindow::showPurgeDialog() {
    if (!m_client->hasBase()) {
        statusBar()->showMessage(QStringLiteral("Aucun morfPhoto sélectionné."), 4000);
        return;
    }
    const QJsonObject sel = selectedFolder();
    // Récupérer années puis boîtiers avant d'ouvrir le dialogue (choix pré-remplis).
    m_client->fetchYears([this, sel](const QJsonArray& years) {
        m_client->fetchCameras([this, sel, years](const QJsonArray& cameras) {
            buildPurgeDialog(sel, years, cameras);
        });
    });
}

void MainWindow::buildPurgeDialog(const QJsonObject& sel, const QJsonArray& years,
                                  const QJsonArray& cameras) {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Supprimer des données – PhotoHub"));
    dlg.resize(560, 380);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(10);
    layout->setContentsMargins(16, 16, 16, 16);

    auto* warn = new QLabel(QStringLiteral(
        "<span style='color:#e0534e;'><b>Suppression définitive.</b></span> Contrairement "
        "au retrait d'un dossier (réversible, historique conservé), cette action <b>efface "
        "réellement</b> les photos choisies de la base de morfPhoto. Les fichiers d'origine "
        "sur le disque ou le CD ne sont pas touchés ; seules les données indexées disparaissent."));
    warn->setWordWrap(true);
    layout->addWidget(warn);

    // Choix de la portée.
    auto* group = new QButtonGroup(&dlg);
    auto* rbFolder = new QRadioButton;
    if (!sel.isEmpty())
        rbFolder->setText(QStringLiteral("Le dossier sélectionné : %1")
                              .arg(sel.value(QStringLiteral("path")).toString()));
    else
        rbFolder->setText(QStringLiteral("Le dossier sélectionné (aucun sélectionné)"));
    rbFolder->setEnabled(!sel.isEmpty());
    auto* rbYear   = new QRadioButton(QStringLiteral("Une année de prise de vue :"));
    auto* rbCamera = new QRadioButton(QStringLiteral("Un boîtier :"));
    auto* rbAll    = new QRadioButton(QStringLiteral("Toutes les données (remise à zéro complète)"));
    group->addButton(rbFolder); group->addButton(rbYear);
    group->addButton(rbCamera); group->addButton(rbAll);

    // Année : liste déroulante des années connues.
    auto* yearCombo = new QComboBox;
    for (const QJsonValue& v : years) {
        const QJsonObject o = v.toObject();
        const int y = o.value(QStringLiteral("year")).toInt();
        const int c = o.value(QStringLiteral("count")).toInt();
        yearCombo->addItem(QStringLiteral("%1  (%2 photos)").arg(y).arg(c), y);
    }
    yearCombo->setEnabled(false);

    // Boîtier : liste déroulante des boîtiers connus.
    auto* cameraCombo = new QComboBox;
    for (const QJsonValue& v : cameras) {
        const QJsonObject o = v.toObject();
        const QString cam = o.value(QStringLiteral("camera")).toString();
        const int c = o.value(QStringLiteral("count")).toInt();
        cameraCombo->addItem(QStringLiteral("%1  (%2 photos)").arg(cam).arg(c), cam);
    }
    cameraCombo->setEnabled(false);

    layout->addWidget(rbFolder);
    auto* yearRow = new QHBoxLayout;
    yearRow->addWidget(rbYear);
    yearRow->addWidget(yearCombo, 1);
    layout->addLayout(yearRow);
    auto* camRow = new QHBoxLayout;
    camRow->addWidget(rbCamera);
    camRow->addWidget(cameraCombo, 1);
    layout->addLayout(camRow);
    layout->addWidget(rbAll);

    // Confirmation ferme pour la remise à zéro totale : saisir SUPPRIMER.
    auto* confirmRow = new QHBoxLayout;
    auto* confirmLabel = new QLabel(QStringLiteral("Pour tout supprimer, saisir SUPPRIMER :"));
    auto* confirmEdit = new QLineEdit;
    confirmEdit->setEnabled(false);
    confirmRow->addWidget(confirmLabel);
    confirmRow->addWidget(confirmEdit, 1);
    layout->addLayout(confirmRow);

    layout->addStretch(1);

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* okBtn = btns->button(QDialogButtonBox::Ok);
    okBtn->setText(QStringLiteral("Supprimer définitivement"));
    okBtn->setEnabled(false);
    layout->addWidget(btns);

    // Active les contrôles liés à la portée choisie et la garde de validité de l'OK.
    const auto refresh = [&]() {
        yearCombo->setEnabled(rbYear->isChecked());
        cameraCombo->setEnabled(rbCamera->isChecked());
        confirmEdit->setEnabled(rbAll->isChecked());
        bool ready = false;
        if (rbFolder->isChecked() && !sel.isEmpty()) ready = true;
        else if (rbYear->isChecked() && yearCombo->count() > 0) ready = true;
        else if (rbCamera->isChecked() && cameraCombo->count() > 0) ready = true;
        else if (rbAll->isChecked()) ready = (confirmEdit->text() == QLatin1String("SUPPRIMER"));
        okBtn->setEnabled(ready);
    };
    connect(rbFolder, &QRadioButton::toggled, &dlg, [refresh]() { refresh(); });
    connect(rbYear,   &QRadioButton::toggled, &dlg, [refresh]() { refresh(); });
    connect(rbCamera, &QRadioButton::toggled, &dlg, [refresh]() { refresh(); });
    connect(rbAll,    &QRadioButton::toggled, &dlg, [refresh]() { refresh(); });
    connect(confirmEdit, &QLineEdit::textChanged, &dlg, [refresh]() { refresh(); });
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return;

    // Dernier garde-fou explicite avant le geste irréversible.
    QString what;
    QString scope;
    QVariant value;
    if (rbFolder->isChecked()) {
        scope = QStringLiteral("folder");
        value = sel.value(QStringLiteral("id")).toInt();
        what = QStringLiteral("le dossier « %1 »").arg(sel.value(QStringLiteral("path")).toString());
    } else if (rbYear->isChecked()) {
        scope = QStringLiteral("year");
        value = yearCombo->currentData().toInt();
        what = QStringLiteral("l'année %1").arg(yearCombo->currentData().toInt());
    } else if (rbCamera->isChecked()) {
        scope = QStringLiteral("camera");
        value = cameraCombo->currentData().toString();
        what = QStringLiteral("le boîtier « %1 »").arg(cameraCombo->currentData().toString());
    } else {
        scope = QStringLiteral("all");
        what = QStringLiteral("TOUTES les données photo");
    }
    const auto answer = QMessageBox::warning(this, QStringLiteral("Suppression définitive"),
        QStringLiteral("Supprimer définitivement %1 de morfPhoto ?\n\n"
                       "Cette action est irréversible.").arg(what),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes)
        m_client->purge(scope, value);
}

// -----------------------------------------------------------------------------
// showRemovedFoldersDialog
//
// Fenêtre séparée des dossiers retirés (retrait doux). On les sort de la fenêtre
// principale pour ne pas l'encombrer : ici on les consulte et on peut les
// restaurer. Le retrait doux conserve tout l'historique côté morfPhoto ; une
// restauration relance simplement la surveillance et une passe d'indexation
// ravive les fichiers.
// -----------------------------------------------------------------------------
void MainWindow::showRemovedFoldersDialog() {
    QDialog dlg(this);
    dlg.setWindowTitle(QStringLiteral("Dossiers retirés – PhotoHub"));
    dlg.resize(620, 340);
    auto* layout = new QVBoxLayout(&dlg);
    layout->setSpacing(8);
    layout->setContentsMargins(16, 16, 16, 16);

    auto* info = new QLabel(
        QStringLiteral("Ces dossiers ont été retirés de la surveillance. Leur historique "
                       "est conservé (aucune photo n'est supprimée). Restaurer un dossier "
                       "relance sa surveillance et ravive ses photos."));
    info->setWordWrap(true);
    info->setStyleSheet(QStringLiteral("color:#99a1ad;"));
    layout->addWidget(info);

    auto* table = new QTableWidget(0, 2);
    table->setHorizontalHeaderLabels({QStringLiteral("Dossier"), QStringLiteral("Retiré le")});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    for (const QJsonValue& v : m_removedFolders) {
        const QJsonObject f = v.toObject();
        const int row = table->rowCount();
        table->insertRow(row);
        auto* pathItem = new QTableWidgetItem(f.value(QStringLiteral("path")).toString());
        // Mémoriser l'id de la sélection sur la ligne : c'est lui qu'attend l'API.
        pathItem->setData(Qt::UserRole, f.value(QStringLiteral("id")).toInt());
        table->setItem(row, 0, pathItem);
        // deleted_at est un horodatage ISO UTC : l'afficher en heure locale lisible.
        const QString iso = f.value(QStringLiteral("deleted_at")).toString();
        const QDateTime dt = QDateTime::fromString(iso, Qt::ISODate);
        table->setItem(row, 1, new QTableWidgetItem(
            dt.isValid() ? dt.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")) : iso));
    }
    if (table->rowCount() > 0)
        table->selectRow(0);
    layout->addWidget(table, 1);

    auto* btns = new QDialogButtonBox;
    auto* restoreBtn = btns->addButton(QStringLiteral("Restaurer"), QDialogButtonBox::AcceptRole);
    btns->addButton(QStringLiteral("Fermer"), QDialogButtonBox::RejectRole);
    restoreBtn->setEnabled(table->rowCount() > 0);
    auto* eraseBtn = btns->addButton(QStringLiteral("Supprimer les données…"), QDialogButtonBox::DestructiveRole);
    eraseBtn->setEnabled(table->rowCount() > 0);
    layout->addWidget(btns);
    connect(eraseBtn, &QPushButton::clicked, &dlg, [this, table, &dlg]() {
        const int row = table->currentRow();
        if (row < 0)
            return;
        if (QMessageBox::warning(&dlg, QStringLiteral("Suppression définitive"), QStringLiteral(
                "Effacer de morfPhoto les données de %1 ?\n\nCette action est irréversible. "
                "Les photos sur le disque ne sont pas touchées.").arg(table->item(row, 0)->text()),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
        m_client->purge(QStringLiteral("folder"), table->item(row, 0)->data(Qt::UserRole).toInt());
        dlg.accept();
    });

    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    connect(restoreBtn, &QPushButton::clicked, &dlg, [this, table, &dlg]() {
        const int row = table->currentRow();
        if (row < 0)
            return;
        const int id = table->item(row, 0)->data(Qt::UserRole).toInt();
        m_client->restoreFolder(id);   // le rafraîchissement suit (refreshAll)
        dlg.accept();
    });

    dlg.exec();
}

void MainWindow::openAnalyticsClicked() {
    const QList<ServiceInfo> analytics = m_discovery->withCapability(QLatin1String(kCapAnalytics));
    if (analytics.isEmpty())
        return;

    // morfPhoto sélectionné : c'est LUI qui décide vers quel morfAnalytics aller.
    const QString source = m_sourceCombo->currentData().toString();
    const QString sourceHost = QUrl(source).host();

    // Choisir le morfAnalytics du MÊME hôte que le morfPhoto sélectionné : sur un
    // parc multi-machines (p. ex. pi4fred et un autre hôte), chaque machine a son
    // couple morfPhoto/morfAnalytics, et l'analyse doit rester locale à sa source.
    // À défaut d'instance co-localisée, on retombe sur la première entendue : le
    // paramètre `source` ci-dessous garantit qu'elle analysera quand même la bonne
    // photothèque (morfAnalytics sait la rapatrier à la demande).
    ServiceInfo target = analytics.first();
    for (const ServiceInfo& a : analytics) {
        if (!sourceHost.isEmpty() && (a.ip == sourceHost || a.host == sourceHost)) {
            target = a;
            break;
        }
    }

    // Conserver le contexte : ouvrir les analyses de la MÊME photothèque, sans
    // redemander la source. morfAnalytics lit `source` et rapatrie cette instance.
    QString url = target.baseUrl() + QStringLiteral("/photo");
    if (!source.isEmpty())
        url += QStringLiteral("?source=") + QString::fromUtf8(QUrl::toPercentEncoding(source));
    QDesktopServices::openUrl(QUrl(url));
}

void MainWindow::showContextDialog() {
    if (!m_client->hasBase()) {
        QMessageBox::information(this, QStringLiteral("Contextes photographiques"),
            QStringLiteral("Aucun morfPhoto sélectionné. Choisissez-en un dans la barre de "
                           "PhotoHub, puis réessayez."));
        return;
    }
    // Écran dédié (client de GET /contexts et PUT /context). morfPhoto reste l'unique
    // écrivain du `.morfphoto.json` ; PhotoHub ne fait que déclarer le contexte.
    ContextDialog dlg(m_client, this);
    dlg.exec();
}

} // namespace photohub
