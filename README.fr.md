# PhotoHub

*Lire dans une autre langue : [English](README.md) · **Français** (ce document).*

[![Version](https://img.shields.io/badge/version-0.27.1-blue)](CHANGELOG.md)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus)
![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)
![Build](https://img.shields.io/badge/CMake-3.21+-064F8C?logo=cmake)
![License](https://img.shields.io/badge/License-GPL--3.0--only-blue)

**PhotoHub est l'application desktop du domaine photo.** C'est un **client pur** de
morfPhoto : il ne lit jamais les fichiers, ne lance jamais ExifTool, ne connaît pas
SQLite. Il trouve morfPhoto sur le réseau local par sa **capacité** morfBeacon
(`photo_index`) - aucune adresse codée en dur - et dialogue avec son contrat HTTP
`/api/v1`.

## Aperçu

![Fenêtre principale de PhotoHub (données d'exemple)](docs/pictures/interface.png)

*Capture d'illustration : la source morfPhoto sélectionnée, les statistiques de la
photothèque, et les dossiers surveillés avec leur état (support amovible, exclusion
des analyses). Les valeurs, chemins et hôtes sont des **données d'exemple
anonymisées**.*

## Architecture de déploiement type

```
Windows (poste de travail)          Linux ARM64 (Raspberry Pi)
─────────────────────────           ──────────────────────────
C:\Users\frede\Pictures\  ←── Samba/SMB ───→  /mnt/photos_<hostname>/   (montage en lecture)
                                               morfPhoto       (indexeur, API HTTP)
PhotoHub  ──────────────────── HTTP /api/v1 ──→ morfPhoto
```

- Les **photos restent sur Windows**, jamais déplacées ni modifiées par morfPhoto.
- morfPhoto monte le partage Samba **en lecture seule** et n'écrit jamais dans les
  dossiers Windows.
- PhotoHub tourne sur Windows et utilise un **mappage de chemins**
  (`Fichier > Mappage de chemins…`) pour traduire les chemins locaux Windows
  (`C:\Users\frede\Pictures\…`) en chemins de montage Linux (`/mnt/photos_<hostname>/…`)
  avant de les envoyer à l'API de morfPhoto.

## Mettre en place l'accès (assistant)

morfPhoto indexe des **chemins locaux à la machine où il tourne** (son champ `roots`).
Selon l'endroit où il tourne, l'accès aux photos se prépare différemment. L'**Assistant
d'accès réseau** (`Fichier > Assistant d'accès réseau…`) part d'un choix de situation et
adapte les étapes.

Quand morfPhoto tourne sur une **autre machine**, l'assistant avance **pas à pas** : il ne
demande que l'information utile à chaque étape (dossier, autorisation Windows, mot de
passe) et ne passe à la suivante qu'une fois l'étape **vérifiée** (serveur prêt, partage
créé, identifiants acceptés, partage monté et visible dans l'API). En cas d'échec, il
explique la cause en clair et reste sur l'étape. Le bouton « Mode manuel… » donne
l'ancien écran à commandes à copier. Quand morfPhoto tourne sur **ce PC**, l'écran
manuel s'ouvre directement. L'assistant monte le partage par le **nom du PC** (l'adresse IP ne sert qu'en repli) et PhotoHub affiche un **bandeau « Reconfigurer l'accès… »** quand une source devient injoignable (PC éteint, adresse changée). Les trois cas :

- **Un serveur Linux (Raspberry Pi ou autre), photos partagées depuis ce PC.** Il crée
  le **partage Windows en lecture seule** en un clic (autorisation administrateur / UAC)
  et **envoie la configuration** à morfPhoto, qui monte `//IP/partage` sous
  `/mnt/photos_<hostname>` avec un fichier d'identifiants dédié. Les commandes
  serveur équivalentes restent générées (nom du PC, IP, compte, nom de partage).
- **Ce PC Windows (morfPhoto et les photos sur la même machine).** Aucun partage, aucun
  montage : l'assistant donne le bloc `roots` à mettre dans `morfphoto.json` avec le
  dossier local (en slashs avant). Aucun mappage de chemins n'est alors nécessaire.
- **Un autre PC Windows, photos partagées depuis ce PC.** Il crée le partage ici, puis
  donne la **racine UNC** (`//NOM-DU-PC/partage`) à déclarer dans le `roots` de la machine
  morfPhoto - sans montage. Le compte qui exécute le service morfPhoto doit avoir accès au
  partage.

Pour les cas avec partage SMB depuis Linux, il faut le **nom d'utilisateur
Windows de cette machine** (pas l'adresse e-mail) et le mot de passe adapté :

- **compte local** : mot de passe de session Windows ;
- **compte lié à Microsoft** : mot de passe du compte Microsoft associé.

Un PIN Windows Hello, une empreinte, la reconnaissance faciale ou une passkey
ne fonctionnent pas pour le réseau. Windows refuse un mot de passe vide. Il
n'est pas nécessaire de créer un compte local dédié. Le détail, les erreurs
(`STATUS_ACCOUNT_LOCKED_OUT`, etc.) et la topologie validée (plusieurs PhotoHub
Windows, un seul morfPhoto sur le Pi) sont dans la notice du dépôt morfSystem :
[PHOTOS-SOURCES-RESEAU](https://github.com/morfredus/morfSystem/blob/main/docs/PHOTOS-SOURCES-RESEAU.md).
Le partage reste **en lecture seule**. Dans tous les cas,
**exiftool** doit être installé sur la machine morfPhoto (sinon les fichiers
sont indexés mais les métadonnées EXIF restent vides).

Pendant une indexation, PhotoHub n'affiche qu'une ligne d'état et une barre de
pourcentage. Le détail de la passe (connus, ajoutés, erreurs) revient quand la
barre disparaît, comme bilan.

## Ce qu'il fait

- **Découvre morfPhoto** par capacité sur le réseau local (heartbeats UDP).
- **Disposition de la fenêtre** : les chiffres de la photothèque en haut, le bloc d'indexation en bas, et entre les deux deux onglets, **Sidecars** (affiché seulement quand morfPhoto lit la bibliothèque) et **Dossiers surveillés**. Chaque colonne des tableaux se redimensionne à la souris, et un double-clic sur un séparateur ajuste la colonne à son contenu. Un bouton **Quitter** se trouve en haut à droite.
- **Gère les dossiers surveillés** : déclarer un dossier, l'activer/désactiver, le
  retirer (retrait doux qui conserve l'historique - les fichiers passent absents,
  jamais supprimés).
- **Nettoie le catalogue** (menu « Dossiers ») : purger les dossiers non surveillés ou
  disparus du disque, supprimer des données, voir les fichiers illisibles. Les photos
  sur le disque ne sont jamais touchées.
- **Pilote l'indexation** : lancer une passe incrémentale ou complète et suivre son
  état.
- **Qualifie les journées photographiques** (bouton « Contextes photographiques… ») :
  déclare, par dossier, un **contexte** (conditions de la séance) et un **sujet**
  dominant, deux dimensions séparées. Enregistré dans un `.morfphoto.json` à côté des
  photos (écrit par morfPhoto). Distingue les journées jamais examinées, laissées à
  `INCONNU`, ou dont le fichier est invalide. Qualification progressive. Un **aperçu**
  de quelques photos du dossier (vignettes servies par morfPhoto) aide à voir ce que
  le dossier contient avant de choisir.
- **Montre la photothèque d'un coup d'œil** : photos présentes, boîtiers, objectifs,
  dossiers actifs, fichiers disparus, et le résultat de la dernière passe.
- **Mappage de chemins** (`Fichier > Mappage de chemins…`) : traduit automatiquement
  les chemins Windows en chemins serveur Linux. Configuré une seule fois, persisté
  dans les préférences Windows (registre).
- **Assistant d'accès réseau** (`Fichier > Assistant d'accès réseau…`) : crée le
  partage Windows en lecture seule et génère les commandes de montage du Pi (voir
  la section dédiée ci-dessus).
- **Panneau Sidecars** : quand morfPhoto lit la bibliothèque photo (0.19.0 et suivantes, option
  `sidecars.providers`), un panneau liste les logiciels qui ont laissé des sidecars et sur combien
  de photos (darktable, XMP générique, XMP embarqué dans l'image), avec les photos sans sidecar et
  les sidecars illisibles. Le nombre de sidecars illisibles est un lien : il ouvre la liste (morfPhoto 0.25.0 et suivantes), où un double-clic montre le fichier dans l'explorateur et un clic droit copie le chemin local ou serveur (le chemin local vient des mappages de chemins). Il montre seulement ; explorer les notes, étiquettes et mots-clés est le
  travail de morfAnalytics. Sans la bibliothèque, le panneau explique comment l'allumer, et un
  morfPhoto plus ancien le masque.
- **Clé d'API** : quand un morfPhoto en exige une (`api_key`), PhotoHub la demande une
  fois et la garde chiffrée sur le compte Windows (`Fichier > Clé d'API de ce morfPhoto…`).
- **Enrichissement optionnel** : si un service annonce la capacité `photo_analytics`
  (morfAnalytics), un bouton ouvre l'analyse Photo avancée. Aucune dépendance forte :
  PhotoHub fonctionne seul.

morfPhoto refuse (403) tout dossier hors des racines autorisées déclarées dans sa
propre configuration ; PhotoHub ne fait que relayer ce message.

## Compiler

Nécessite **Qt 6** (Widgets, Network). Aucune autre dépendance.

```sh
cmake --preset mingw        # ou linux / linux-arm64
cmake --build --preset mingw
```

## Lancer

```sh
./build-mingw/PhotoHub.exe   # Windows ; ./build/PhotoHub sous Linux
```

Le lancer sur un réseau où une instance morfPhoto s'annonce : elle apparaît
automatiquement dans la liste des sources.

## Intégration continue

Des workflows GitHub Actions vivent dans `.github/workflows/` (générés par le script morfTools
`gen-ci-workflows.py`) :

- **`ci.yml`** : à chaque push sur une branche (donc au merge vers `main`), sur un tag `v*` dont
  le commit n'a pas encore de run réussi, et sur les pull requests de forks, compile et lance les tests sous
  Windows (MSYS2 UCRT64). Les changements de documentation seule l'ignorent et un run périmé est annulé
  par un commit plus récent.
- **`packages.yml`** : sur les mêmes déclencheurs ou en lancement manuel (*Actions > Packages >
  Run workflow*), construit les paquets Windows. Les paquets sont des artefacts du workflow conservés
  14 jours ; les releases sont publiées par l'outillage morfSystem, qui télécharge les paquets du run
  du commit publié et ne les compile jamais en local.

## Licence

GPL-3.0-only - © 2026 morfredus (Frédéric Biron).
