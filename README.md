# Benchmark

## Creation

```bash
python ./tools/build_benchmarks.py --input ./data/base_data.csv --out-dir data/ --b1-count 1000 --b2-count 11000 --b3-count 45000 --b4-count 100000 --b5-count 45000 --bin
```

> Remarque : l’option `--bin` peut aussi produire des fichiers `.bin` (format binaire float32 SoA) en plus des CSV.

## Source des données

- Les jeux sont générés à partir d’un catalogue **CelesTrak GP** (ex. `data/base_data.csv`) contenant des éléments orbitaux (ex. `MEAN_MOTION`, `ECCENTRICITY`, `INCLINATION`, `RA_OF_ASC_NODE`, `ARG_OF_PERICENTER`, `MEAN_ANOMALY`) et des identifiants (`OBJECT_ID`, `NORAD_CAT_ID`, `OBJECT_NAME`).
- Les objets du catalogue sont dédupliqués et nettoyés (valeurs invalides supprimées). Chaque ligne finale du benchmark contient au minimum : `object_id, object_name, regime, source, a_km, x, y, z, vx, vy, vz`.

## Calcul des valeurs (position / vitesse / demi-grand axe)

- `a_km` (demi-grand axe, km) : calculé à partir de `MEAN_MOTION` (révolutions/jour) via la loi de Kepler (`n = 2π·MEAN_MOTION/86400`, puis `a = (μ_Earth / n²)^(1/3)`, avec `μ_Earth = 398600.4418 km³/s²`).
- `x, y, z, vx, vy, vz` (ECI, km et km/s) : obtenus par conversion des éléments képlériens (degrés → radians) en état cartésien :
  - résolution de l’équation de Kepler pour l’anomalie excentrique (méthode itérative),
  - passage au repère orbital (périfocal),
  - rotation vers ECI avec `RAAN`, `argp`, `inclinaison`.
- Données **synthétiques** (quand générées) : positions/vitesses construites géométriquement sur des coques orbitales (altitudes/rayons cibles) avec une vitesse orbitale cohérente `sqrt(μ_Earth/r)` et de petites variations selon le type (LEO/MEO/GEO) pour rester réalistes.

## Distribution par fichier CSV (`data/`)

Proportions calculées depuis les CSV générés (champ `source`).

- `B1.csv` — **1 000** objets (sous-ensemble de vérification)
  - **Réelles 100%** : `celestrak_gp` 1000/1000 (100%).
  - `regime = VERIFICATION_SUBSET`.

- `B2.csv` — **11 000** objets (constellation LEO dense, style Starlink)
  - **Réelles 100%** : `celestrak_gp` 11000/11000 (100%) (filtrés sur `object_name` commençant par `STARLINK`).
  - `regime = STARLINK_LEO`.

- `B3.csv` — **45 000** objets (catalogue orbital étendu)
  - **Réelles 45,0% / Synthétiques 55,0%** : `celestrak_gp` 20234 (45,0%), `synthetic_leo` 24766 (55,0%).
  - Réelles du catalogue CelesTrak ; complément en **LEO synthétique** (`regime = LEO`, `source = synthetic_leo`). Sert de base pour `B4`.

- `B4.csv` — **100 000** objets (stress test)
  - Par `source` : `perturbed_clone_r1` 45000 (45,0%), `synthetic_leo` 24766 (24,8%), `celestrak_gp` 20234 (20,2%), `perturbed_clone_r2` 10000 (10,0%).
  - Regroupement : **réelles (`celestrak_gp`) 20,2%**, **synthétiques de base (`synthetic_leo`) 24,8%**, **dérivées/clones (`perturbed_clone_r*`) 55,0%** (≈79,8% non “catalogue brut” + 20,2% réelles du pool initial).

- `B5.csv` — **45 000** objets (mix hétérogène LEO/MEO/GEO, mélangé)
  - Par `source` : `celestrak_gp` 20234 (45,0%, **réelles**), `synthetic_meo` 11250 (25,0%, **synthétiques**), `perturbed_clone_r1` 6766 (15,0%, **dérivées/clones**), `synthetic_geo` 6750 (15,0%, **synthétiques**).
  - Regroupement : **réelles 45,0%**, **synthétiques 40,0%** (`synthetic_meo` + `synthetic_geo`), **dérivées 15,0%** (`perturbed_clone_r1`).

# Compilation

## Build CUDA (Windows, `build.ps1`)

```powershell
.\build.ps1                                    # -> bin/main.exe (sm_86 par defaut)
.\bin\main.exe data\B1.csv 3 1.0 50 -v         # csv nbStep dt trigger [-v] [--csv out.md]
```

Options disponibles après les 4 arguments positionnels :

- `-v`, `--verbose` : détail par pas (`step=… variant=… time_ms=… coll=… ok=…`) ;
- `--csv out.md` : exporte le tableau de résultats au format Markdown ;
- `--only VARIANT` : n'exécute qu'une variante (`CPU_NAIVE`, `CPU_OPT`, `GPU_GLOBAL`, `GPU_SHARED`) ;
- `--hash-diag` : lance le diagnostic de hachage hors benchmark (voir ci-dessous, build CUDA uniquement).

Variantes exposées par le build CUDA : `CPU_NAIVE` (référence), `CPU_OPT`
(OpenMP activé côté hôte via `-Xcompiler=/openmp:llvm`), `GPU_GLOBAL` et `GPU_SHARED`.
Le build g++ (Makefile ci-dessous) expose `CPU_NAIVE` et `CPU_OPT` (OpenMP via `-fopenmp`),
avec la même référence.

## Diagnostic du hachage

```powershell
.\bin\main.exe data\B2.csv 1 1 100 --hash-diag
```

Instrumentation hors benchmark : lance `diagComputeBuckets` + `countBuckets` sur GPU,
rapatrie `counts` (D2H), puis compare `tableSize = 2n / 4n / 8n` et trois fonctions de
hachage (`old-xor`, `xor+mix`, `current`). Pour chaque combinaison, affiche `max`, `mean`,
`empty`, `hashCollBuckets`, `maxCells/bucket`, `maxObjects/cell`, le top 10 des buckets
et une cause (`hash-collisions` ou `dense-cells`) permettant de distinguer collisions de
hash et cellules réellement denses.

## Mesure des temps

- Warm-up : un appel non chronométré est effectué pour chaque variante GPU avant la boucle
  de mesure (chargement des kernels et du contexte CUDA).
- `time_ms` : CPU = durée de l'appel complet ; GPU = noyaux seuls (`GpuTimer`, hors
  H2D/D2H et hors `cudaMemset`).
- `wall_ms` : durée totale de l'appel, copies GPU comprises (H2D + memset + noyaux + D2H).
- `speedup` : `time_ms(référence) / time_ms(variante)` ; la référence est la première
  variante exécutée (`CPU_NAIVE` par défaut, ou la variante passée à `--only`).
- `collisions` : moyenne par pas du nombre d'objets marqués `collided`.
- `ok` : `ref` pour la référence, `yes`/`NO` selon que l'ensemble des objets en collision
  est identique à celui de la référence au pas courant.
- Chaque pas propage les positions depuis le pas précédent ; la référence de chaque pas
  repart de l'état sauvegardé avant le pas.

## Build CPU (`Makefile`, Linux/WSL)

- **Simulation CPU seule (`bin/app`)** :

  ```bash
  make
  # ou
  make all
  ```

- **Visualisation 3D Raylib (`bin/visual`)** :
  Les sources de Raylib sont attendues dans `lib/raylib` (en-têtes dans `lib/raylib/include`, librairie statique dans `lib/raylib/lib/libraylib.a`).

  ```bash
  make visual
  ```

- **Nettoyage** :

  ```bash
  make clean
  ```

### Prérequis pour `make visual` (Linux / WSL2)

- `sh setup_raylib_wsl.sh` To install the raylib librairie and all dependencies
- Surcharge possible des chemins via `VISUAL_INCS` et `VISUAL_FLAGS` si Raylib est installé ailleurs.
