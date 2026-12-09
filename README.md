# Pilotage

Pilote ton robot en quelques lignes. Pilotage reçoit les commandes d'une télécommande (application, manette, PC), les vérifie, surveille la liaison (failsafe) et peut commander directement tes moteurs.

Projet 1 de **Commande Universelle**. Statut : squelette v0.1, API en brouillon.

```cpp
#include <Pilotage.h>

Pilotage pilote("MaVoiture");
PiloteTB6612 gauche(5, 7, 8);
PiloteTB6612 droite(6, 9, 4);

void setup() {
  Serial.begin(9600);
  pilote.source(Serial);            // USB, HC-05, Serial1...
  pilote.moteurs(gauche, droite);
  pilote.failsafe(500);
}

void loop() {
  pilote.update();
}
```

## Démarrer sans carte (Windows + MSYS2 UCRT64)

1. **Outils** : VS Code + extension PlatformIO, Git, Python 3.
2. **Compilateur pour le PC** (terminal MSYS2 UCRT64) :
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
   puis ajouter `C:\msys64\ucrt64\bin` au PATH de Windows.
3. **Tests du cœur** (aucune carte) :
   ```bash
   cd banc
   pio test -e native
   ```
4. **Robot virtuel + manette Xbox** :
   ```bash
   # terminal 1 (MSYS2 UCRT64)
   sh outils/robot_virtuel/compiler.sh
   ./outils/robot_virtuel/robot_virtuel

   # terminal 2
   pip install pygame pyserial
   python outils/manette_xbox.py
   ```
   Bouge le stick gauche : les barres G et D du robot virtuel bougent. **B** déclenche l'arrêt d'urgence, **Start** réarme. Ferme le script : le robot passe en ARRET après 500 ms (failsafe).

   Si les axes ne correspondent pas : `python outils/manette_xbox.py --debug` affiche les numéros, à reporter en haut du script.

## Avec une vraie carte

```bash
cd banc
pio run -e uno            # compile et affiche la flash / RAM utilisées
pio run -e uno -t upload  # téléverse le programme du banc
python ../outils/manette_xbox.py --serie COM5
```

## Organisation

| Dossier | Contenu |
| --- | --- |
| `src/coeur/` | Protocole CU, CRC, état des entrées, failsafe, mixeur — sans dépendance matérielle |
| `src/pilotes/` | Pilotes moteurs (TB6612FNG ; L298N, servo, ESC à venir) |
| `src/Pilotage.h` | La classe utilisée dans les sketches Arduino |
| `examples/` | Exemples du menu Fichier > Exemples |
| `banc/` | Projet PlatformIO de développement et tests |
| `outils/` | Robot virtuel (C++) et script manette Xbox (Python) |
| `docs/` | Spécification du protocole CU |

## Sécurité

En mode automatique, le failsafe ne peut pas être désactivé. Pour les premiers essais, lève les roues du sol et bride la vitesse avec `vitesseMax()`.

Licence MIT.
