# TP Four — Régulation de température avec une carte ADLINK PCI-9111

Application **Qt 6 / C++** (Visual Studio) qui pilote un four via une carte d'acquisition **ADLINK PCI-9111DG** :
lecture de la température, réglage de la puissance de chauffe et affichage d'une courbe de température en temps réel.

## Fonctionnalités

- **Initialisation de la carte** PCI-9111DG au démarrage (`Register_Card`) avec affichage du résultat dans le journal.
- **Consigne** réglable de 20 °C à 65 °C (curseur), limitée à 65 °C par sécurité.
- **Puissance** de chauffe réglable de 0 à 100 % (curseur), convertie en tension 0–10 V sur la sortie analogique `AO 0`.
- **Bouton Chauffer / Arrêt** pour démarrer ou couper le chauffage.
- **Lecture de la température** toutes les 10 s sur l'entrée analogique `AI 0` (±10 V), convertie avec :
  `température (°C) = 43,76 × tension − 58,29`
- **Régulation simple** : la puissance augmente de 10 % si la température est sous la consigne, et diminue de 10 % (minimum 10 %) si elle est au-dessus.
- **Graphique** température / temps (minutes) et liste de toutes les mesures.

## Structure du projet

| Fichier | Rôle |
|---|---|
| `main.cpp` | Point d'entrée : crée la fenêtre `Four` |
| `Four.h` / `Four.cpp` | Classe principale : carte, régulation, graphique |
| `four.ui` | Interface (curseurs, bouton, statistiques, journal, graphique) |
| `four.qrc` | Ressources Qt |
| `Include/` | En-têtes ADLINK (`Dask64.h`, `Dask.h`, `DAQHeader.h`) |
| `Lib/` | Bibliothèque ADLINK (`PCI-Dask64.lib`, `PCI-Dask64.dll`) |

## Prérequis

- Windows 10/11, **Visual Studio** avec le composant C++ (toolset v145)
- **Qt 6.12.0 msvc2022_64** + extension **Qt Visual Studio Tools**
- Pilote **ADLINK PCIS-DASK** installé et carte **PCI-9111DG** branchée (pour le fonctionnement réel)

## Compilation

1. Ouvrir `four.slnx` dans Visual Studio.
2. Choisir la configuration **Debug | x64**.
3. **Générer > Générer la solution**.
4. Vérifier que `PCI-Dask64.dll` se trouve à côté de `four.exe` (dans `x64\Debug\`), sinon la copier depuis `Lib/`.

Les chemins sont relatifs au projet (`$(ProjectDir)Include` et `$(ProjectDir)Lib`), il n'y a rien à configurer à la main.

> Sans carte branchée, le programme se lance quand même et affiche « Erreur d'ouverture de la carte » dans le journal.

## Remarque technique : conflit `Dask.h` / Qt

`Dask.h` définit la macro `#define NoError 0`, qui casse les en-têtes de Qt 6 (`qstringconverter_base.h`, une centaine d'erreurs).
Solution utilisée dans `Four.h` : inclure **tous les en-têtes Qt d'abord**, puis `Dask64.h`, puis `#undef NoError`.

## Câblage utilisé

| Signal | Voie de la carte |
|---|---|
| Capteur de température | Entrée analogique `AI 0` (±10 V) |
| Commande de puissance du four | Sortie analogique `AO 0` (0–10 V) |

## Auteur

Jules — BTS CIEL
