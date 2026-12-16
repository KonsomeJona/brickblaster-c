# Audit de fidélité — 14 septembre 2026

## Conclusion de publication

**Une fidélité globale de 100 % n'est pas démontrée.** Ce projet est un port
de l'éditeur assembleur avec des extensions explicites et un moteur de test
issu du port C. Il ne doit pas être publié comme une reproduction certifiée
identique du programme de 1999.

L'audit a comparé le code aux sources assembleur locales, corrigé les écarts
ci-dessous et ajouté des vérifications. Il n'a pas exécuté le binaire WinEOS
original avec les mêmes entrées pour comparer tous ses états et images à chaque
frame. Les tests de régression du port ne remplacent pas cette comparaison.

## Éléments vérifiés

| Élément | Référence originale | Vérification |
| --- | --- | --- |
| Écran 640 × 480, panneau 101 × 238 en (535,16), curseur, flèches | `Blaster.inc:355–388`, `EDITOR.ASM:33–75` | Rectangles de l'atlas et captures réelles |
| F1–F4 types, F5–F8 couleurs, F9 téléporteur | `EDITOR.ASM:151–185,223–316` | Test graphique F8/F9, tests des 20 codes de pinceau |
| F10 échange des 390 octets | `EDITOR.ASM:336–368` | Échange aller/retour, historique |
| Ajout après le dernier niveau, maximum 80 | `EDITOR.ASM:372–399` | Tests de limite, sentinelle FF et annulation |
| Format monde de 31 200 octets, blocs de 390 octets | `FILE.ASM:1184–1232`, `MAIN.ASM:5025–5041` | Import/export sans aucune différence d'octet sur les trois mondes originaux |
| Couleur des briques incassables | `MAIN.ASM:4942–4945,4975–4979` | Tests des quatre lignes de l'atlas |
| Sprite multiple différent en édition et en jeu | `MAIN.ASM:4966–4973` | Tests : x=33 en édition, x=66 en jeu puis +33 par coup |
| Reflet incassable décroissant | `MAIN.ASM:4056–4061,6220–6240` | Coordonnées des étapes ; pas de redémarrage lors d'un second impact actif |
| Animation téléporteur, 6 étapes espacées de 5 frames | `MAIN.ASM:6150–6200`, `Blaster.inc:416` | Tests des transitions et du retour à la première image |
| Curseur : souris Y=32…400, clavier Y=0…400 | `EDITOR.ASM:69–74,190–218`, `Blaster.inc:445–448` | Test graphique de maintien jusqu'à la limite basse |
| Répétition des flèches | `EDITOR.ASM:190–218`, macro `Attente` dans `Blaster.inc:490` | Maintien testé ; 4/5 attentes + attente normale du tour |
| Test du niveau sans écraser le dessin | Extension demandée | Collision réelle, destruction, relance et comparaison du document inchangé |

## Écarts corrigés dans cette révision

1. Les briques incassables utilisaient toujours la ligne verte de l'atlas.
2. Le moteur de test utilisait le sprite multiple de l'éditeur comme image
   initiale en jeu. Le branchement `cmp game_mode,EDIT` impose deux images différentes.
3. Le reflet incassable était réduit à une image fixe et redémarrait à chaque
   impact ; il utilise désormais les étapes de l'atlas.
4. Les téléporteurs étaient visuellement immobiles pendant le test.
5. Le curseur pouvait atteindre des lignes en dessous de `limite_y=416` et les
   flèches n'avançaient que d'une case par pression.

6. La priorité des entrées simultanées différait : Espace précède Suppr,
   puis seul le bouton droit efface ; le bouton milieu ou gauche+droite dessine.
7. L’application omettait les deux avances initiales du générateur aléatoire
   et l’avance de `wait_synchro` à chaque pas de simulation.
8. L’expiration des bonus se produisait après le calcul des propriétés de la
   raquette ; elle précède maintenant ce calcul, avec le son de fin associé.
9. Le libellé de l’écran d’édition était traduit ; il reprend `level editor`.

Les tests supplémentaires couvrent les 120 niveaux dans les trois difficultés,
200 000 résultats du générateur face aux instructions originales interprétées,
les commandes simultanées et un contrôle ASan/UBSan. Les 19 fichiers graphiques
et les trois banques sont comparés aux originaux ; la capture d’édition est
comparée à une composition indépendante des ressources, avec zéro pixel différent.
Cette comparaison ne fait pas exécuter le programme WinEOS original.

## Extensions et limites qui empêchent l'affirmation « 100 % »

- **Entrée souris** : pointage absolu raylib dans la fenêtre. L'original lit les
  déplacements relatifs INT 33h, avec `control_mouse_speed`, décalages et retenue
  de `SAR`/`ADC` (`MOUSE.ASM:229–355`). La sensibilité n'est donc pas identique.
- **Temporisation de l'édition** : répétition non bloquante, à durée équivalente.
  L'assembleur bloque la boucle dans `Attente`; les autres animations et les
  entrées concurrentes ne sont pas nécessairement traitées au même instant.
- **F11/F12** : les octets sont compatibles, mais un dialogue choisit le fichier.
  L'original relit/réécrit le fichier du monde courant, dérivé du nom de l'exécutable.
  L'import d'un monde dans l'outil sélectionne son premier niveau.
- **Fonctions supplémentaires** : niveaux individuels `.lvl`, clics sur le panneau,
  annuler/rétablir, nouveau document, menus Échap, confirmations,
  sauvegarde temporaire puis remplacement, redimensionnement de la fenêtre.
- **Mode test isolé** : il repart du niveau et d'un moteur réinitialisé. L'original
  bascule entre les modes du même programme. L'état global des animations,
  du générateur aléatoire et des autres systèmes n'est pas comparé bit à bit.
- **Cas non standard** : fichier vide/invalide refusé proprement, tolérance à
  certains octets inhabituels, 80 niveaux utilisables. L'original peut quitter par
  `Error_File`, notamment si aucune sentinelle de fin n'est trouvée.
- **Périmètre moteur** : les autres règles du moteur C sont héritées. Le présent
  audit ciblé ne certifie pas l'intégralité des collisions, scores, bonus,
  monstres et états du programme original sur toutes les entrées possibles.
- **Plateformes** : compilation et exécution vérifiées localement sous Linux
  ARM64. Windows et macOS nécessitent leur propre validation.

## Formulation recommandée pour une version

« Éditeur C/raylib reprenant l'écran, les sprites, les touches et le format de
niveaux de Brick Blaster (1999), avec import/export et test intégré. Vérifications
de fidélité documentées ; extensions et limites décrites dans FIDELITY.md. »

La version publiée est présentée comme un port C/raylib autonome avec
extensions documentées. Elle ne revendique pas une équivalence intégrale avec
l’exécutable de 1999.
## Adaptation navigateur dans le monorepo

La version web utilise le même document C, les mêmes ressources et le même
moteur de test que le programme natif. Le framebuffer reste en 640 × 480,
mis à l'échelle en 4:3 par CSS. Les événements de souris sont convertis par
GLFW ; le focus empêche la saisie des formulaires de dessiner des briques.
La boucle du navigateur est planifiée par requestAnimationFrame, le test
avance par pas de 1/60 s. Les touches de l'éditeur restent accessibles quand
le canevas est actif. Le choix d'un fichier, son téléchargement et le partage
public sont des adaptations nouvelles, pas des routines du programme de 1999.

Les trois banques ont passé un aller-retour navigateur à l'octet près. Les
contrôles graphiques couvrent dessin, F11/F12, historique, test/retour et
redimensionnement. Le partage vérifie le contenu téléchargé par SHA-256 et
par comparaison aux octets envoyés depuis un second contexte navigateur.
Ces contrôles ne prouvent pas une équivalence complète de tous les états
du logiciel original, ni un rythme de retrace identique à son environnement.

## Chargement des créations dans le jeu complet

La page 0.3.0 utilise le jeu complet, issu du commit consigné dans
`../game/ORIGIN.txt`. Les ressources préchargées sont extraites du paquet web
précédent ; `../game/assets-sha256.json` conserve le hash de chacun des 541
fichiers, y compris les images dont les offsets étaient écrits en notation
scientifique dans le JavaScript minifié. Tous ont été comparés aux octets du
paquet d'origine. Le module custom_level ajoute une campagne en mémoire ;
les fichiers des mondes d'origine restent intacts. Le chargement, la progression
et l'écran de fin utilisent la machine d'états du jeu complet. La sélection
publique ne lance plus la prévisualisation de l'éditeur.
