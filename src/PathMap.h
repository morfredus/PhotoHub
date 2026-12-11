/*
 * PhotoHub
 * Copyright (C) 2026 morfredus
 * SPDX-License-Identifier: GPL-3.0-only
 */

#pragma once
#include <QDir>
#include <QList>
#include <QPair>
#include <QString>

namespace photohub {

// Chemin serveur (Linux, ex. /mnt/photos_pc-fred/2026/a.xmp) -> chemin local de CETTE machine,
// d'apres les mappages « local <-> serveur » du dialogue Mappage de chemins. Sens inverse de
// MainWindow::applyPathMapping. Le serveur est sensible a la casse et le prefixe doit
// s'arreter sur une frontiere de dossier (/mnt/photos ne couvre pas /mnt/photos2). Le mappage
// le plus specifique (racine serveur la plus longue) l'emporte. Rend un chemin aux separateurs
// natifs (\ sous Windows, / sous Linux), ou une chaine vide si aucun mappage ne couvre le chemin.
inline QString serverToLocalPath(const QList<QPair<QString, QString>>& mappings,
                                 const QString& serverPath) {
    int bestLen = -1;
    QString best;
    for (const auto& [localRoot, serverRoot] : mappings) {
        QString root = serverRoot;
        while (root.size() > 1 && root.endsWith(QLatin1Char('/')))
            root.chop(1);
        if (root.isEmpty() || !serverPath.startsWith(root))
            continue;
        const QString tail = serverPath.mid(root.size());
        if (!tail.isEmpty() && !tail.startsWith(QLatin1Char('/')) && root != QLatin1String("/"))
            continue;
        if (root.size() <= bestLen)
            continue;
        bestLen = root.size();
        QString local = QDir::fromNativeSeparators(localRoot);
        while (local.size() > 1 && local.endsWith(QLatin1Char('/')))
            local.chop(1);
        best = QDir::toNativeSeparators(local + tail);
    }
    return best;
}

} // namespace photohub
