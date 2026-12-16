# Versions

## 0.3.0 — jeu au-dessus, niveaux et mondes dans la vraie partie

- Jeu original, éditeur puis bibliothèque affichés sur une même page défilante.
- Jouer un fichier ou une création publique charge le jeu complet.
- Monde : enchaînement de 1 à 80 niveaux ; sélecteur pour jouer un tableau seul.
- Publication directe du monde complet, explications des deux formats.
- Le dessin et son indicateur de modifications restent intacts pendant le jeu.
- Campagnes originales conservées ; retour au menu original en un bouton.
- Tests du vrai jeu, fin de niveau, progression du monde, sélection et liens partagés.


## 0.2.0 — navigateur et monorepo, 14 septembre 2026

- Même éditeur C/raylib compilé en WebAssembly, canvas original en 4:3.
- Import navigateur, téléchargements niveau/monde et test sans modifier le dessin.
- Bibliothèque publique commune à TakoHi et itch : publication niveau ou fichier,
  liste paginée, métadonnées, SHA-256, téléchargement, édition, test et lien partagé.
- Paquet itch réunissant le jeu web existant et l'éditeur ; guide et captures.
- Tests C natifs, parcours graphique, tests API et parcours navigateur avec fichiers réels.


## 0.1.0 — 14 septembre 2026

Premier éditeur autonome C/raylib, issu des sources de Brick Blaster (1999).

- Écran et panneau d'origine, grille 13 × 30, curseur, flèches et touches F1–F12.
- Import/export des mondes `.lv0/.lv1/.lv2`, et de niveaux individuels `.lvl`.
- Test intégré utilisant une copie du niveau, avec retour au dessin intact.
- Historique, ajout de niveaux et menu de commandes.
- Corrections des couleurs incassables, du rendu des briques multiples, des
  animations de reflet et de téléporteur, et des limites du curseur.

- Priorité des commandes simultanées et libellé de l’écran conformes au code original.
- Initialisation et avance du générateur aléatoire, expiration des bonus corrigées.
- Sources assembleur incluses, guide illustré et binaire Linux ARM64 séparé.

Voir [FIDELITY.md](FIDELITY.md) : la fidélité globale à 100 % n'est pas établie.
Les dialogues et fonctions supplémentaires sont des extensions du port.

![Éditeur de niveaux](docs/smoke-editor.png)
![Test d'un niveau](docs/smoke-test.png)
