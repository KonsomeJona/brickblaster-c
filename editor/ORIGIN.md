# Provenance de l’atelier

Extraction locale réalisée le 14 septembre 2026.

- Jeu original : Brick Blaster, Media Pocket, 1999 ; sources assembleur de
  `../Brickblaster/work400/Blaster` au moment de l’extraction.
- Moteur C/raylib : arbre de travail de `../brickblaster-c`, base Git
  `da58990a64294847b93d7ea8cb8289769cf80ead`. Cet arbre contenait aussi des modifications locales ;
  les empreintes ci-dessous identifient exactement les fichiers repris.
- `reference/EDITOR.ASM`, `reference/Blaster.inc` et `reference/Blaster.cfg`
  sont des copies des sources originales, sans modification.
- `assets/sprites`, `assets/audio` et `assets/levels` proviennent du port C.
  La provenance détaillée des ressources est conservée dans `PROVENANCE.md`.
- Le code de `engine/` est copié sans modification, sauf les adaptations suivantes :
  `game.c` et `game.h` :
  l’initialisation qui suivait la lecture d’un fichier est extraite dans
  `game_load_level_data`, afin de jouer une grille en mémoire. Les données du document restent séparées du moteur.
  `draw.c` utilise désormais `brick_visual.c/.h` (ajoutés) pour corriger
  les coordonnées de l'atlas et les animations. `collision.c` empêche le
  redémarrage d'un reflet déjà actif, conformément à `MAIN.ASM:4056`.
  `game.c` corrige également l’ordre d’expiration des bonus et le son associé.
  Ces corrections sont détaillées dans `FIDELITY.md`.
- L’écran principal reprend désormais le panneau, le curseur, les flèches,
  les coordonnées et les touches de `EDITOR.ASM` / `Blaster.inc`. Les dialogues
  de fichiers, le menu Échap, le modèle de document, l’import/export et les tests
  sont nouveaux. Les codes des pinceaux et opérations d’édition sont adaptés
  des routines assembleur référencées dans le code.

Les fichiers copiés sont inclus sous la licence GPL v3 du projet source.
La copie de `PROVENANCE.md` décrit le port complet d’origine ; elle ne signifie
pas que tous ses écrans ou toutes ses ressources sont inclus dans l’atelier.

## SHA-256 des sources du moteur au moment de la copie

- `asm_random.c` : `66fb9e5b8a7e9d2a172cca8b32745a42933e683d19906c4eb7d8f6c7d98661f9`
- `asm_random.h` : `af07124ba008bd0c04242cf6efb03f696f8c81ecfff5395acc039167504d5677`
- `assets.c` : `6b6911f060640861adfc487a11d0e5be4c27796b7bb21df2a73c236f1c410557`
- `assets.h` : `20dd92a29fe027c5a193f1e7967451e79018f4e7bcb3b7b7196c780411be838a`
- `audio.c` : `c4aeef4e2fd5e3ac5b9620585629f175c40ee01ed4d1e1828a3048ebc20a9523`
- `audio.h` : `8d62c4d33744e36f0fa33420fb01db9c8b517f6ef764b952ba73c2ed92890593`
- `ball.c` : `a7bb6fcfabf457687efdcc08d3a1aa6e176878301a28ec1e421ec3f1ccddae62`
- `ball.h` : `270abbee32a3d1ebc91ac110f1eb4c3b5cfc72610377f527ea42fd6bfc140330`
- `brick.c` : `73813fbad369a102ea0b16f68037bfa37c6f8c2c6155286ae269b974d2991c43`
- `brick.h` : `b0e12ec630cfc7699bae69a3ee1b6fb68787d783a76d1c2fbcd64bb589c626b4`
- `collision.c` : `455847dda2bc750caa220ff1990e5059d10acf604bc847a077d5c2b8f7edb0a2`
- `collision.h` : `be8e3041811c4b7555fc3471b6d621da2629dee2ef20b5f492d80866d7492e1b`
- `constants.h` : `43408ae1662bd12b7017348d147e9192bb48b7c71f1ef939f1e67a3884174d5c`
- `demo.c` : `e1714fa1329020a28be3e6e818011a069e132568b7b3ef8960b520201144c081`
- `demo.h` : `4860e1f588b7d4cdd2ac0a998d2abf780d1ed05d040862ca59ac3d378e48432c`
- `draw.c` : `595e7899972e4a6069f0459fb799bed51f00a4a25eb1126e33fe617d01888b73`
- `draw.h` : `ba979842eac4a61645ad629a4c8025fe1813761e40ccf8737b9cdd014aa88361`
- `font.c` : `f7fc1562160ddb73d7f27e001059d708e862af541f5508396bcb3844ec86adda`
- `font.h` : `1a973eb34df567dd8f163a728ac2093d0cdd68cbd415a3f1ed29870d0df42476`
- `game.c` : `71fb96de7efd04888cc0a05929d4ad73d735227b622a0025051e986c75f8693d`
- `game.h` : `0aa691954cf35d47d888150b6d89ffcac78eed66a43b8d3b4896b52e0361e517`
- `hiscore.c` : `e3fd888e3f5bdda9f49f9334943276b16de3eeb9bf23a06399dc8451a465d8e4`
- `hiscore.h` : `9286996eac3f5ee845bcf547f2ef280b1eb61693dddfa18df21ffeb64820bce0`
- `i18n.c` : `57cebacd7d12e590ed1eb418451e0a4e534568c9a275a2c07cbcc4146ef04201`
- `i18n.h` : `398f687e7d9f1283287ca0eed759c2c8c28f20fce32f1935f0fea2328d37f951`
- `input_frame.h` : `91372c368a0034f4e68220515a529d144c56304a8a574b67be26f91ac51dd88c`
- `level.c` : `0edb0ab523b7873795523bfa51bc59c25269bbaf70e5799eb6c53f04a52633b1`
- `level.h` : `1e73ca6beef010942c9594139b9acb663a3f401a758ebf16e2529e47b7cdad0e`
- `mobile_controls.h` : `a25d3951fa41a7c898de31534fda6f781d1e566866892d622c1494709e45b14a`
- `monster.c` : `1a836a2b36cdf943c1bfef92c865713f4abc85bd7a2b6268374524e3509a9b36`
- `monster.h` : `cf133fcfbd969163550b732901d484015ec30e284be8a01e5a173d4ddb297adb`
- `music_manager.h` : `109d2b02d89cb0fdcc5fd0f5e44b12eb73a3e97adcc137448e5a0f08685f5190`
- `paddle.c` : `c8b326a6652478275d5c7950d1dee2d893a9c1f3da11b1885c4ef264f6b5043d`
- `paddle.h` : `5254e62da5c0b01023acbed44605266ca91be3873c745dc60aebee769738edfe`
- `powerup.c` : `3cdab326f00a8d92e7083ce8ffeb9f4b4faf8e7d619a887873159ef0d3090901`
- `powerup.h` : `1004ad6c8229291cbdc50ee0fc290aca3722991632072b8b2a58ae4823a0fa2a`
- `screen_manager.h` : `1d2a95df77bad4099c6b629e0035b56021710fd1678962a5e82b093f05a1274c`
- `screen_overlays.h` : `48bfce18cf05f578e5978f5650dd3bea97828fce5a7c27768a23a0346290494d`
- `settings.c` : `ebd8b072d2bd1ad04fc171ee2cf2f4d23cbc43a319ab9a98cc16b0cf61cc0ae6`
- `settings.h` : `e55116bcb517a45cedc7d37cda09d4d933ea8e15ff85bfd2d30a02769cdf3366`
