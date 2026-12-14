# Rogue-Like-MMO
# Rogue Like Lite

*by Rogue Innovation : Lanja RAKOTONANAHARY, Amal MADI M'HADJI, Raphaël GONTHIER, Maxence COUROUNADIN-MOUNY*

Un rogue-like en C avec [raylib](https://www.raylib.com/). Un chevalier explore un donjon infini et doit vaincre tous les monstres d'une salle pour passer à la suivante. Plus il avance, plus les monstres sont forts, mais plus les objets trouvés sont rares.

Projet réalisé pour la SAé « Explore ta singularité » (L2 Informatique, Université de La Réunion).

---

## 1. Installer et compiler

### Sous Windows

1. **Installer raylib**
   Télécharger l'installeur de raylib pour Windows sur [raylib.com](https://www.raylib.com/) et l'installer dans le dossier proposé, `C:\raylib`. Il contient aussi le compilateur (w64devkit) et l'outil `make`.

2. **Compiler**
   Ouvrir un terminal (Git Bash ou PowerShell) dans le dossier du projet, puis taper simplement :

   ```bash
   make
   ```

   L'exécutable est créé dans le dossier `bin/`.

3. **Lancer le jeu**
   Toujours depuis le dossier du projet (le jeu a besoin des dossiers `assets/` et `data/`) :

   ```bash
   ./bin/<nom-de-l-executable>
   ```

#### Si `make` ne fonctionne pas

Si le terminal affiche `make : le terme « make » n'est pas reconnu` (ou `command not found`), ou une erreur avec `mkdir -p`, c'est que Windows ne trouve pas les outils de raylib. Il faut ajouter leur dossier au **Path** :

1. Dans le menu Démarrer, chercher **« Modifier les variables d'environnement système »** et l'ouvrir.
2. Cliquer sur **Variables d'environnement…**
3. Dans **Variables utilisateur**, sélectionner la ligne **Path**, puis cliquer sur **Modifier…**
4. Cliquer sur **Nouveau** et ajouter :

   ```
   C:\raylib\w64devkit\bin
   ```

5. Valider avec **OK** dans les trois fenêtres.
6. **Fermer et rouvrir le terminal** (et VS Code s'il était ouvert), puis relancer `make`.

Pour vérifier que tout est en place :

```bash
make --version
gcc --version
```

Les deux commandes doivent afficher un numéro de version.

### Sous Linux

Installer raylib (par exemple depuis les paquets de votre distribution ou depuis les sources), puis dans le dossier du projet :

```bash
make
./bin/<nom-de-l-executable>
```

### Compiler sans make (avec gcc directement)

Si `make` n'est pas disponible, on peut compiler à la main depuis le dossier du projet.

**Linux :**

```bash
gcc *.c -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -o jeu.exe
./jeu.exe
```

**Windows :**

```bash
gcc *.c -o roguelike.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./roguelike.exe
```

`*.c` compile tous les fichiers du jeu d'un coup. Sous Windows, `gcc` doit lui aussi être trouvé par le terminal : si ce n'est pas le cas, voir la partie sur le **Path** ci-dessus.

### Recompiler depuis zéro

Après une mise à jour des fichiers (par exemple après un `git pull`), en cas d'erreur étrange :

```bash
make clean
make
```
### Pour installer sur MacOs

1. Installer le compilateur
xcode-select --install


2. Installer Raylib
Si Homebrew est déjà installé :
brew install raylib pkg-config


Sinon, il faut d'abord installer Homebrew.
3. Compiler le jeu
Se placer à la racine du projet, puis exécuter :
clang *.c -o roguelike \
$(pkg-config --cflags --libs raylib) \
-framework OpenGL \
-framework Cocoa \
-framework IOKit \
-framework CoreVideo


4. Lancer le jeu
./roguelike

---

## 2. Comment jouer

### Les commandes

| Touche | Action |
| --- | --- |
| **Entrée** | Lancer la partie depuis le menu |
| **Z Q S D** | Se déplacer (clavier AZERTY) |
| **Espace** | Attaquer à l'épée, dans la direction du regard |
| **E** | Ouvrir un coffre |
| **1 à 5** | Utiliser ou équiper l'objet de la case correspondante |
| **R** | Recommencer avec un nouveau donjon |
| **F11** | Plein écran |

### Le but

Explorer le donjon le plus loin possible sans mourir. Le chevalier commence avec **100 points de vie** ; quand ils tombent à 0, la partie est perdue (touche **R** pour recommencer).

### Déroulement d'une partie

1. **La salle de départ** est calme : pas de monstre, une seule sortie.
2. **En entrant dans une nouvelle salle**, des grilles tombent sur toutes les portes : impossible de ressortir tant qu'il reste des monstres.
3. **Battre tous les monstres** de la salle avec l'épée (Espace).
4. **Les grilles remontent** et le chevalier récupère **15 PV**.
5. **Ouvrir le coffre** s'il y en a un (touche **E**), ramasser les objets en marchant dessus, puis passer à la salle suivante.

### Les monstres

| Monstre | Attaque |
| --- | --- |
| Squelette guerrier | Fonce sur le joueur et frappe au corps à corps |
| Squelette archer | Garde ses distances et tire des flèches |
| Squelette mage | Lance un sort de feu sous le joueur et se téléporte |

Toutes les 3 salles, le **niveau** augmente : les monstres ont plus de points de vie, font plus de dégâts et attaquent plus vite.

### L'inventaire

L'inventaire a **5 cases**, affichées en bas de l'écran. Appuyer sur la touche **1 à 5** d'une case pour :

- **boire une potion** (+30 ou +60 PV) ; les potions identiques s'empilent ;
- **équiper une épée, un bouclier ou des bottes** ; l'objet porté prend sa place dans la case.

| Objet | Effet |
| --- | --- |
| Épées (fer, or, diamant) | Plus de dégâts |
| Boucliers (bois, fer, or, diamant) | Moins de dégâts reçus |
| Bottes | Plus de vitesse |

Plus on avance dans le donjon, plus les objets rares (en or ou en diamant) sortent souvent des coffres.

### Conseils

- Garder ses potions pour les salles difficiles.
- Esquiver en se déplaçant pendant que le monstre prépare son coup.
- S'occuper des archers et des mages en premier : ils attaquent de loin.

---

## 3. Organisation du projet

| Dossier ou fichier | Contenu |
| --- | --- |
| `*.c`, `*.h` | Le code du jeu |
| `assets/` | Les images |
| `data/monstres.csv` | Les statistiques des monstres |
| `data/objets.csv` | Les objets (nom, effet, valeur, rareté) |
| `Makefile` | La compilation |

Les fichiers CSV peuvent être modifiés pour équilibrer le jeu sans recompiler.