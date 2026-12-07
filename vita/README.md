# SimCity 2000 sur PS Vita

Portage pour PS Vita de [simcity2000-port](https://github.com/thomasbruninx/simcity2000-port)
(réimplémentation en C++20 + SDL3, licence MIT). Le jeu n'est **pas** inclus : il lit **vos propres
fichiers** de SimCity 2000 pour Windows 95.

> État : portage écrit mais **pas encore testé sur une vraie console**. La première compilation
> peut révéler des erreurs à corriger (voir « Problèmes possibles » plus bas).

## Ce qu'il faut

- Une PS Vita (ou PS TV) avec HENkaku/Ensō et VitaShell.
- SimCity 2000 pour Windows 95. Le port est vérifié sur l'édition **CD Collection 1995 (build .022)**.
  D'autres versions Windows 95 (Special Edition, GOG) peuvent marcher, sans garantie.

## Installer

1. Récupérez `sc2k-vita.vpk` (voir « Compiler » ci-dessous).
2. Copiez-le sur la Vita (FTP ou USB avec VitaShell) puis installez-le avec VitaShell.
3. Copiez le dossier d'installation du jeu (celui qui contient `SIMCITY.EXE`, `BITMAPS`, `CITIES`,
   `SCENARIO`, `SOUNDS`, `DATA_USA.DAT`, `SC2USA.HLP` …) dans :

   ```
   ux0:data/sc2k/
   ```

   On doit donc avoir `ux0:data/sc2k/SIMCITY.EXE`.
4. Lancez « SC2K Port » depuis l'écran d'accueil.

Vos villes sauvegardées, les réglages et le journal d'erreurs vont dans `ux0:data/sc2k-port/`.
En cas de souci, regardez `ux0:data/sc2k-port/log.txt`.

Optionnel : pour le texte du journal (newspaper), mettez une police TrueType à empattements dans
`ux0:data/sc2k-port/fonts/times.ttf` (et `timesbd.ttf` pour le gras). Il faut alors compiler avec
FreeType (`vdpm freetype`). Sans elle, une police simple est utilisée.

## Commandes

| Touche | Action |
|---|---|
| Stick gauche | Déplacer le curseur |
| Croix ✕ | Clic gauche (maintenir pour tracer routes, zones…) |
| Rond ○ | Clic droit (menu rapide ; maintenir pour faire glisser la carte) |
| Stick droit / croix directionnelle | Faire défiler la carte |
| L / R | Zoom arrière / avant |
| Triangle △ | Budget (dans les menus et boîtes de dialogue : Entrée) |
| Carré □ | Pause / reprise de la simulation |
| Start | Menu pause (Échap) |
| Select | Tourner la carte |
| Écran tactile avant | Toucher = clic, glisser = glisser |

Dans le menu principal et les listes, la croix directionnelle sert à se déplacer. Pour taper un nom
(sauvegarde), le clavier de la Vita s'affiche.

## Compiler

### Option A : sur GitHub (rien à installer)

1. Créez un fork de https://github.com/thomasbruninx/simcity2000-port sur votre compte GitHub.
2. Envoyez-y la branche `vita` de ce dossier (`git remote add moi <url de votre fork>` puis
   `git push moi vita`).
3. Onglet **Actions** → « PS Vita build » → la dernière exécution → **Artifacts** → `sc2k-vita`.

### Option B : sur votre PC (Linux ou WSL sous Windows)

```sh
# VitaSDK : https://vitasdk.org (installe dans $VITASDK)
sudo apt install cmake make git python3
sh vita/build.sh          # compile SDL3 pour la Vita la première fois, puis le jeu
# résultat : build-vita/sc2k-vita.vpk
```

Les images de la LiveArea (`vita/sce_sys`) sont dessinées par `python3 -I vita/make_livearea.py`.

## Ce qui a été adapté

| Fichier | Changement |
|---|---|
| `src/platform/vita.h/.cpp` | Nouveau : fréquences CPU/GPU au maximum (444 MHz), tas de 192 Mo, dossiers sur `ux0:data`, messages d'erreur à l'écran, manette → souris/clavier, curseur dessiné |
| `src/app/main.cpp` | Écran 960×544 plein écran, dossier du jeu par défaut `ux0:data/sc2k`, branchement de la manette, vérification des fichiers du jeu au lancement |
| `src/audio/music_backend.cpp` | Réglages dans `ux0:data/sc2k-port/settings.ini` ; pas de `realpath()` sur Vita |
| `src/app/ft_text.cpp` | Police du journal cherchée dans `ux0:data/sc2k-port/fonts` |
| `src/app/file_browser.cpp` | Navigation de fichiers compatible avec les chemins `ux0:` |
| `CMakeLists.txt` | Cible Vita : `eboot.bin` + `sc2k-vita.vpk`, sans les outils de bureau ni les tests |
| `vita/` | LiveArea, script de compilation |
| `.github/workflows/vita.yml` | Compilation automatique dans le conteneur `vitasdk/vitasdk` |

## Problèmes possibles

- **Compilation** : le code demande C++20 et `std::filesystem` ; si le GCC de VitaSDK refuse une
  fonction, c'est là qu'il faudra corriger.
- **Vitesse** : la carte est dessinée par le processeur (rendu logiciel). À 444 MHz cela devrait
  aller en zoom normal, mais le zoom le plus éloigné ou une très grande ville peuvent ralentir.
- **Taille de l'interface** : l'interface a été conçue pour 1280×800 ; en 960×544 certaines
  fenêtres (budget, graphiques) peuvent être serrées.
- **Musique** : seul le synthétiseur intégré est disponible (pas de FluidSynth sur Vita).
