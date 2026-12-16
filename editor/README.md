# BrickBlaster — Éditeur de niveaux

Projet autonome **C99 / raylib 5.0**, dérivé de l'éditeur assembleur de
Brick Blaster (1999) et du moteur converti de `brickblaster-c`.
L'écran principal reprend la disposition 640 × 480 de `EDITOR.ASM` : décor
sans quadrillage ajouté, bordures, panneau d'origine, curseur et deux flèches
de sélection issus du même atlas, numéro de niveau et police bitmap d'origine.
La fenêtre s'ouvre en 1280 × 960 (échelle ×2) et conserve le ratio 4:3.

L'éditeur est un **programme séparé du jeu**, nommé `brickblaster-editor`
(`brickblaster-editor.exe` sous Windows). Son moteur de test et ses ressources
sont inclus : `brickblaster-c` n'est pas nécessaire pour dessiner ou tester.

[Sources du jeu](https://github.com/KonsomeJona/brickblaster-c) ·
[Site du jeu](https://brickblaster.takohi.me/) ·
[Jeu sur itch.io](https://konsomejona.itch.io/brickblaster) ·
[Éditeur assembleur original](reference/EDITOR.ASM)

## Dans le navigateur

Ouvrir https://brickblaster.takohi.me/play/index.html ou descendre sous le jeu original sur https://konsomejona.itch.io/brickblaster.

**Importer un fichier** (ou F11) ouvre le sélecteur de fichiers du navigateur.
**Télécharger le niveau** produit un `.lvl` de 390 octets ; **Télécharger le
monde** (ou F12) produit un `.lv0/.lv1/.lv2` de 31 200 octets. Le dessin reste
en mémoire : télécharger un fichier avant de fermer la page.

Un **niveau** (.lvl, 390 octets) est un tableau seul. Un **monde**
(.lv0/.lv1/.lv2, 31 200 octets) contient de 1 à 80 niveaux dans l’ordre.
La palette Espace / Arcade / Monde 3 choisit l’apparence, pas la taille du monde.

**Jouer ce niveau dans le jeu** charge uniquement le tableau affiché dans le
jeu original au-dessus. **Jouer ce monde dans le jeu** charge tous ses niveaux
et les enchaîne jusqu’au dernier. Espace lance la balle. Le dessin reste intact.
**Tester dans l’éditeur** (Tab) reste une prévisualisation ; Tab revient au dessin.

Dans **Niveaux et mondes publics**, publier le niveau affiché, le monde complet,
ou un fichier de l’ordinateur avec un pseudo et un titre. **Jouer le niveau**
ou **Jouer le monde** charge la création dans le jeu au-dessus. Le sélecteur d’un
monde permet de jouer un de ses niveaux seul. **Éditer** ouvre le fichier pour
le modifier ; **Télécharger** enregistre ses octets. Les liens partagés chargent
la création dans le jeu. TakoHi et itch.io utilisent la même bibliothèque.

![Éditeur web avec import, téléchargement et test](docs/web-editor.png)
![Test du niveau dans le navigateur](docs/web-test.png)

![Jeu original puis éditeur et partage](docs/game-and-editor.png)

![Monde chargé dans le jeu](docs/world-in-game.png)

## Programme natif séparé

Le même projet compile également `brickblaster-editor`, séparément du jeu.
La version native utilise des chemins de fichiers dans ses dialogues ; la
version navigateur utilise le sélecteur et les téléchargements du navigateur.
Conserver `assets/` à côté de l'exécutable. Un bureau graphique Linux avec
X11/OpenGL est nécessaire au binaire Linux.

Le développement web courant se trouve dans ce module du monorepo. La version
native historique 0.1.0 du dépôt public reste une version distincte ; elle ne
contient pas la bibliothèque web ajoutée ici.

## Premier niveau dans le programme natif

1. Lancer l'éditeur, ou déposer un monde fourni tel que `assets/levels/Blaster.lv0`
   sur sa fenêtre pour partir d'un niveau existant.
2. Choisir une brique avec **F1–F4** ou **F9**, puis une couleur avec **F5–F8**.
   Dessiner avec le clic gauche ; effacer avec le clic droit.
3. Appuyer sur **Tab**, puis **Espace** pour lancer la balle. **P** met en pause,
   **R** recommence et **Tab** revient au dessin sans modifier les briques éditées.
4. Appuyer sur **F12**, saisir un chemin comme `/home/moi/mon-monde.lv0`, puis
   **Entrée** pour sauvegarder tout le monde. **Ctrl E** exporte seulement le
   niveau courant dans un fichier `.lvl`.
5. Utiliser **F11** pour réimporter ce fichier. **PgUp/PgDn** changent de niveau,
   **Ctrl Inser** ajoute un niveau et **Échap** ouvre le menu des commandes.

## Fidélité

Le panneau, les sprites, les commandes et le format d'origine ont fait l'objet
d'une comparaison ciblée avec l'assembleur et de corrections. **Une équivalence
globale de 100 % n'est pas établie.** Voir [FIDELITY.md](FIDELITY.md) pour les
preuves, les écarts corrigés, les extensions et les limites restantes.

![Éditeur de niveaux](docs/smoke-editor.png)
![Test d'un niveau](docs/smoke-test.png)

## Utilisation native

- Le fichier conserve la grille originale **13 × 30** ; le curseur dessine
  dans les 26 premières lignes, jusqu’à Y=400, comme la zone originale.
- Importer un monde `.lv0`, `.lv1`, `.lv2` de **31 200 octets**, ou un niveau
  individuel `.lvl` de **390 octets**. Le glisser-déposer fonctionne aussi.
- Exporter le niveau actuel ou le monde entier, avec confirmation avant
  remplacement d'un fichier existant.
- Appuyer sur **Tab**, ou choisir **Jouer / Tester** dans le menu **Échap** : le moteur du port C joue le niveau en mémoire,
  avec collisions, bonus, monstres, sons, vies et difficulté sélectionnée.
  **Tab** ou **Échap** revient au dessin intact ; **R** recommence le test.
- Annuler/rétablir jusqu'à 32 opérations ; un trait de souris compte pour
  une opération. Les niveaux restent en mémoire lors de la navigation.

La touche **F11**, l’icône F11 du panneau ou **Importer** dans le menu Échap ouvre un champ de chemin, pas un explorateur de fichiers.
Coller un chemin avec **Ctrl V**, ou déposer le fichier sur la fenêtre.
Les chemins relatifs d'import/export sont résolus depuis le dossier de
l'exécutable. Un chemin passé en argument est résolu depuis le dossier du terminal.
Le dossier de destination d'un export doit déjà exister.

L'astérisque dans le titre de la fenêtre indique que le **monde complet** a changé depuis son dernier
import/export. Exporter uniquement un `.lvl` ne sauvegarde pas les autres
niveaux : utiliser **Exporter monde** pour sauvegarder le document complet.

## Compiler

Prérequis : compilateur C, CMake 3.16+, Git. CMake télécharge raylib 5.0 lors
de la première configuration. Sous Linux, installer également les dépendances
de développement X11/OpenGL nécessaires à raylib.

```sh
git clone git@github.com:KonsomeJona/mono-google-play-apps.git
cd mono-google-play-apps/brickblaster/editor
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Sous Linux : `./build/brickblaster-editor`.
Sous Windows avec Visual Studio : `build\Release\brickblaster-editor.exe`.
Avec un générateur à configuration unique, l'exécutable est directement dans `build`.
Les ressources sont copiées automatiquement à côté de l'exécutable.

Pour ouvrir un fichier dès le lancement :

```sh
./build/brickblaster-editor /chemin/vers/Blaster.lv0
```

Pour réutiliser un checkout raylib déjà disponible, ajouter à la configuration
`-DFETCHCONTENT_SOURCE_DIR_RAYLIB=/chemin/vers/raylib`.

## Commandes

| Commande | Action |
| --- | --- |
| Clic gauche / droit | Poser / effacer une brique |
| Clic milieu, ou gauche + droit | Poser une brique, selon la priorité originale |
| Flèches, Espace, Suppr | Déplacer le curseur, poser, effacer au clavier |
| F1 / F2 / F3 / F4 | Normale / multiple / incassable / transparente |
| F5–F8 ou 1–4 | Vert / bleu / violet / orange |
| F9 | Téléporteur |
| F11 / F12 | Importer / exporter le monde |
| Échap (édition) | Ouvrir / fermer le menu de commandes |
| PgUp / PgDn | Niveau suivant / précédent |
| Ctrl Inser | Ajouter un niveau à la fin, jusqu'à 80 |
| F10 | Échanger le niveau avec le presse-papiers interne |
| Ctrl Z / Ctrl Y | Annuler / rétablir |
| Ctrl N / Ctrl O | Nouveau monde / importer |
| Ctrl S / Ctrl E | Exporter le monde / le niveau |
| Tab | Entrer / sortir du test |
| En test : souris ou flèches | Déplacer la raquette |
| En test : Espace ou clic | Lancer la balle / tirer |
| En test : P / R / Échap | Pause / recommencer / revenir à l'éditeur |

Dans le menu Échap, le sélecteur **Monde** change la palette et l'ambiance du test. La difficulté
est un réglage de test distinct : l'extension `.lv0/.lv1/.lv2` désigne le monde,
pas la difficulté. La victoire ou la défaite termine le test du niveau courant,
sans lancer une campagne ni modifier le fichier importé.

## Format et fidélité

Un monde contient 80 blocs bruts de 390 octets, sans en-tête. Un premier octet
`FF` marque le début des emplacements inutilisés ; les mondes fournis ont
40 niveaux suivis de 40 emplacements inutilisés. L'import/export d'un monde
sans modification préserve **tous les octets**, y compris les emplacements inutilisés.
L'import d'un niveau seul remplace uniquement le niveau sélectionné.
Les fichiers incomplets ou de taille différente sont refusés sans modifier le document.

Les codes des pinceaux suivent les routines de `reference/EDITOR.ASM` :
`21` (normale), `24` (multiple), `08` (incassable), `11` (transparente),
`18` (téléporteur), avec la couleur sur les deux bits de poids fort.
Le `.lvl` individuel est une convention ajoutée par cet outil ; pour le jeu
original, exporter un **monde complet** puis l'installer comme `Blaster.lv0`,
`Blaster.lv1` ou `Blaster.lv2` dans une copie de ses données.

Le panneau est le sprite `(456,94,101,238)` placé en `(535,16)`, le curseur
vient de `(0,163,32,16)` et les flèches de `(33,163,14,16)`, conformément à
`Blaster.inc:355–388`. Les touches suivent le dispatch réel de `EDITOR.ASM` :
F5–F8 sont les couleurs et F9 le téléporteur. F12 ne déclenche plus la capture
automatique de raylib.

Les dialogues de fichiers et le menu Échap sont des ajouts à cette reproduction.
L'historique, les clics sur les icônes et le test intégré sont aussi des extensions.
Le moteur de test reprend le port C avec les corrections de rendu décrites
dans FIDELITY.md ; ses autres règles restent soumises aux limites de ce port. Il n'y a pas de musique dans cet outil.

## Sources et validation

- `src/document.c` : document, historique et import/export.
- `src/main.c` : interface raylib et commandes.
- `src/playtest.c` : préparation du test sur une copie du niveau.
- `engine/` : copie locale du moteur C, avec ajout d'un chargement en mémoire.
- [`reference/EDITOR.ASM`](reference/EDITOR.ASM) : code original de l’éditeur.
- `reference/` : routines assembleur associées, constantes et configuration,
  conservées sans modification ; voir aussi le
  [projet original complet](https://github.com/KonsomeJona/BrickBlaster).
- `tests/test_editor.c` : aller-retour des trois mondes originaux, niveau seul,
  échecs d'import/export, historique, collision et 120 niveaux simulés dans les
  trois difficultés, sans altérer le document.
- `tests/test_engine_parity.c` : régressions du moteur, dont l’expiration des bonus.
- `tests/asm_random_parity.py` : 200 000 résultats comparés aux instructions
  originales exécutées par un interpréteur ciblé.
- `tests/assets_parity.py` : comparaison des ressources et d’une capture à une
  reconstruction indépendante depuis les GIF et palettes originaux.
- `tests/gui_smoke.py` : parcours réel clavier/souris, fichiers et mode test.

Le mode `--smoke` ouvre une fenêtre masquée, charge un monde fourni, lance un
test puis revient à l'éditeur. Il produit `smoke-test.png` et `smoke-editor.png`
à côté de l'exécutable ; sous Linux sans écran, utiliser
`xvfb-run -a ./build/brickblaster-editor --smoke`.

Voir [ORIGIN.md](ORIGIN.md) pour la provenance de cette extraction et
[LICENSE](LICENSE) pour la licence GPL v3.

### Vérification de la version 0.1.0

Vérifications réalisées sous Linux ARM64 avec GCC 13.3 : tests CTest,
parcours graphique Xvfb, 120 niveaux dans trois difficultés, 200 000 résultats
aléatoires et contrôle mémoire AddressSanitizer/UndefinedBehaviorSanitizer.
Les 19 ressources graphiques vérifiées correspondent pixel par pixel aux
originaux après application de leurs palettes ; les trois banques sont
identiques à l’octet près. La capture d’édition correspond à la reconstruction
indépendante de cet écran, ce qui ne certifie pas tous les états du jeu original.

Pour relancer les vérifications supplémentaires sous Linux :

```sh
python3 tests/asm_random_parity.py
xvfb-run -a python3 tests/gui_smoke.py "$PWD/build/brickblaster-editor"
xvfb-run -a ./build/brickblaster-editor --smoke
# Pillow et les ressources du projet original sont nécessaires à cette comparaison :
python3 tests/assets_parity.py /chemin/vers/BrickBlaster/work400/Blaster build/smoke-editor.png
```

Le parcours graphique nécessite Python 3, Xvfb et xdotool. L’interpréteur de
comparaison aléatoire utilise le compilateur `cc` et les références incluses.
La compilation et l’exécution ordinaires de l’éditeur ne nécessitent pas le
projet assembleur original.

## Compiler la version web

Avec Emscripten 4.0.23 activé :

```sh
bash web/build.sh /tmp/brickblaster-web
python3 -m http.server 8080 --directory /tmp/brickblaster-web
```

Ouvrir http://localhost:8080. Le framebuffer conserve ses 640 × 480 pixels ;
CSS ajuste l'affichage en 4:3 et GLFW convertit les coordonnées de souris.
La boucle navigateur utilise requestAnimationFrame ; le test simule ses pas
à 60 Hz. `src/document.c` et le moteur sont partagés avec la version native.

```sh
python3 tests/web_smoke.py http://localhost:8080
python3 -m unittest discover -s web/community -p 'test_*.py'
```

Le parcours `tests/full_game_web.py URL --publish` du module crée un niveau et un monde publics de QA.
Leurs identifiants sont enregistrés dans `/tmp/brickblaster-qa-ids.json` pour
un nettoyage administratif ciblé. Ne pas activer ce drapeau sans autorisation
de publier sur l'API configurée. Les tests unitaires de l'API restent hors ligne.

Voir le README du module parent pour le déploiement du site et du paquet itch.io.
