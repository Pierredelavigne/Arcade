# Arcade

Moteur d'arcade modulaire en C++20. Les jeux et les rendus graphiques sont des plugins dynamiques (`.so`) chargés à la volée via `dlopen`.

---

## Prérequis

| Dépendance | Usage |
|---|---|
| `g++` ≥ 10 (C++20) | Compilation |
| `libSDL2-dev` + `libSDL2_ttf-dev` | Display SDL2 |
| `libsfml-dev` | Display SFML |
| `libncurses-dev` | Display ncurses |

```bash
# Fedora / RHEL
sudo dnf install SDL2-devel SDL2_ttf-devel SFML-devel ncurses-devel

# Ubuntu / Debian
sudo apt install libsdl2-dev libsdl2-ttf-dev libsfml-dev libncurses-dev
```

---

## Build

```bash
make          # compile tout (core + displays + jeux)
make re       # rebuild complet
make clean    # supprime les .o
make fclean   # supprime les .o et les .so / binaires
```

---

## Lancement

```bash
./arcade lib/<display>.so
```

**Exemples :**
```bash
./arcade lib/arcade_sfml.so
./arcade lib/arcade_sdl2.so
./arcade lib/arcade_ncurses.so
```

> Le binaire doit être lancé **depuis la racine du projet** (les chemins des assets sont relatifs à `./Object/`).

---

## Contrôles globaux

| Touche | Action |
|---|---|
| `A` / `Z` | Changer de display (précédent / suivant) |
| `O` / `P` | Changer de jeu (précédent / suivant) |
| `Échap` | Retourner au menu |
| `Q` | Quitter |

---

## Menu principal

Navigation au clavier :
- `←/→` : switcher entre la liste Graphismes et la liste Jeux
- `↑/↓` : se déplacer dans la liste
- `Entrée` : sélectionner
- Tapez votre nom avec le clavier, puis appuyez `Entrée` sur **Start**

---

## Jeux disponibles

### Pacman (`arcade_pacman.so`)
Classique Pacman avec 4 fantômes (rouge, rose, bleu, orange), super-gommes, tunnels de téléportation.

**Contrôles :** `↑ ↓ ← →`

---

### Nibbler (`arcade_nibbler.so`)
Snake — mangez les pommes pour grandir, évitez les murs et votre propre queue.

**Contrôles :** `↑ ↓ ← →` · `SPACE` : restart

---

### Breakout (`arcade_breakout.so`)
Détruisez toutes les briques avec la balle. 3 vies. La balle accélère légèrement selon où elle touche la raquette.

| Touche | Action |
|---|---|
| `← →` | Déplacer la raquette |
| `SPACE` | Lancer la balle / Recommencer |

**Scoring :** +10 pts par brique · +200 pts si toutes les briques effacées (bonus niveau suivant)

---

### Space Invaders (`arcade_spaceinvaders.so`)
3 rangées de 10 aliens descendent progressivement et tirent aléatoirement. Détruisez-les avant qu'ils atteignent votre vaisseau.

| Touche | Action |
|---|---|
| `← →` | Déplacer le vaisseau |
| `SPACE` | Tirer / Lancer / Recommencer |

**Scoring :** +10 pts par alien détruit  
**Game over :** aliens atteignent la rangée du vaisseau, ou 3 tirs encaissés

---

### Tetris (`arcade_tetris.so`)
7 pièces (I, O, T, S, Z, J, L) tombent depuis le haut. Formez des lignes complètes pour les effacer. La vitesse augmente avec le niveau. La pièce fantôme (grise) indique où la pièce va atterrir.

| Touche | Action |
|---|---|
| `← →` | Déplacer la pièce |
| `↑` | Rotation |
| `↓` | Descente rapide (×1 case) |
| `SPACE` | Drop instantané / Lancer / Recommencer |

**Scoring :** 100 × n² par n lignes effacées simultanément  
**Niveau** : +1 tous les 10 lignes — vitesse de chute augmente jusqu'à 50ms/case

---

## Architecture

```
Arcade/
├── arcade              ← binaire principal
├── lib/                ← plugins .so chargés à la volée
│   ├── arcade_ncurses.so
│   ├── arcade_sdl2.so
│   ├── arcade_sfml.so
│   ├── arcade_breakout.so
│   ├── arcade_spaceinvaders.so
│   ├── arcade_tetris.so
│   ├── arcade_nibbler.so
│   └── arcade_pacman.so
├── include/
│   ├── Arcade.hpp      ← types partagés (TypeObj, Touche, IObjects)
│   ├── Game.hpp        ← interface IGame + déclarations des jeux
│   └── Display.hpp     ← interface IGraphic + déclarations des displays
├── src/                ← core engine (chargement libs, menu, scores)
├── display/
│   ├── SDL2/
│   ├── SFML/
│   └── ncurses/
├── game/
│   ├── Pacman/
│   ├── nibbler/
│   ├── breakout/
│   ├── spaceinvaders/
│   └── tetris/
└── Object/             ← assets (sprites .png/.bmp, fonts, scores)
```

### Interfaces clés

**`IGame`** (`include/Game.hpp`) — implémentée par chaque jeu :
```cpp
virtual void start();                          // appelé chaque frame
virtual void inpsend(ArcadeObject::Touche);    // envoi d'input
virtual std::vector<IObjects*> getObjs();      // liste des objets à afficher
virtual std::string nameget();                 // nom du jeu
virtual void setname(std::string);             // nom du joueur
```

**`IGraphic`** (`include/Display.hpp`) — implémentée par chaque display :
```cpp
virtual void initialisation();                 // init fenêtre/curseur
virtual void dispupdate(vector<IObjects*>);    // reçoit les objets
virtual void dispclear();                      // efface l'écran
virtual void printdraw();                      // dessine et flip
virtual ArcadeObject::Touche getevents();      // lit les inputs
virtual void stopdisp();                       // ferme la fenêtre
```

---

## Ajouter un nouveau jeu

1. Créer `game/<nom>/` avec `<nom>.cpp` et `Makefile`
2. Implémenter `IGame` et exporter `entryPoint()` :
   ```cpp
   extern "C" IGame *entryPoint() { return new MonJeu; }
   ```
3. Ajouter le nom `.so` dans `src/Lib.cpp` → `isGameName()`
4. Ajouter `make -C <nom>` dans `game/Makefile`
5. Utiliser uniquement les `TypeObj` définis dans `include/Arcade.hpp` (ou en ajouter de nouveaux et mettre à jour les 3 displays)

---

## Ajouter un nouveau display

1. Créer `display/<nom>/` avec `<nom>Display.cpp` et `Makefile`
2. Implémenter `IGraphic` et exporter `entryPoint()`
3. Ajouter le nom `.so` dans `src/Lib.cpp` → `isDisplayName()`
4. Ajouter dans `display/Makefile`
5. Mettre à jour les tableaux `_name` des autres displays (menu sprites)

---

## Scores

Les scores sont sauvegardés dans `Object/Score.csv` (format `nom,score`).  
Les 5 meilleurs scores sont affichés dans le menu principal.
