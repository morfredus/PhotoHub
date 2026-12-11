// Tests des fonctions pures de PhotoHub (sans reseau ni interface).
#include "PsQuote.h"
#include "PathMap.h"

#include <cstdio>
#include <cstdlib>

#define CHECK(cond) do { if (!(cond)) { std::printf("ECHEC ligne %d : %s\n", __LINE__, #cond); \
    std::exit(1); } } while (0)

int main()
{
    using photohub::psQuote;
    CHECK(psQuote(QStringLiteral("C:/Users/Jean/Temp/x.ps1")) == QStringLiteral("C:/Users/Jean/Temp/x.ps1"));
    // Apostrophe doublee : sinon elle fermerait la chaine PowerShell.
    CHECK(psQuote(QStringLiteral("C:/Users/L'hote/x.ps1")) == QStringLiteral("C:/Users/L''hote/x.ps1"));
    // Tentative d'injection : l'apostrophe est neutralisee, pas le reste (inerte dans '...').
    CHECK(psQuote(QStringLiteral("a'; calc; '")) == QStringLiteral("a''; calc; ''"));
    CHECK(psQuote(QString()).isEmpty());
    // Chemin serveur -> chemin local (mappage inverse).
    using photohub::serverToLocalPath;
    const QList<QPair<QString, QString>> maps{
        {QStringLiteral("C:/Users/fred/Photos"), QStringLiteral("/mnt/photos_pc-fred")},
        {QStringLiteral("D:/Archives"), QStringLiteral("/mnt/photos_pc-fred/archives")},
    };
    CHECK(serverToLocalPath(maps, QStringLiteral("/mnt/photos_pc-fred/2026/a.xmp"))
          == QDir::toNativeSeparators(QStringLiteral("C:/Users/fred/Photos/2026/a.xmp")));
    // Mappage le plus specifique : la racine serveur la plus longue l'emporte.
    CHECK(serverToLocalPath(maps, QStringLiteral("/mnt/photos_pc-fred/archives/x.xmp"))
          == QDir::toNativeSeparators(QStringLiteral("D:/Archives/x.xmp")));
    // Frontiere de dossier : /mnt/photos_pc-fred2 n'est pas sous /mnt/photos_pc-fred.
    CHECK(serverToLocalPath(maps, QStringLiteral("/mnt/photos_pc-fred2/x.xmp")).isEmpty());
    // Aucun mappage ne couvre : vide (l'appelant decide du repli).
    CHECK(serverToLocalPath(maps, QStringLiteral("/srv/archives-photo/x.xmp")).isEmpty());
    CHECK(serverToLocalPath({}, QStringLiteral("/mnt/photos_pc-fred/x.xmp")).isEmpty());
    // Racines avec « / » final, dossier exact.
    CHECK(serverToLocalPath({{QStringLiteral("C:/P/"), QStringLiteral("/mnt/p/")}}, QStringLiteral("/mnt/p"))
          == QDir::toNativeSeparators(QStringLiteral("C:/P")));
    std::puts("OK");
    return 0;
}
