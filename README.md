# Salle d'arcade sur STM32H747I-DISCO : version FreeRTOS (trois tâches)

Même arcade que la version sans FreeRTOS (Pong, Space Invaders, Flappy Bird), mais le travail est réparti entre trois tâches FreeRTOS synchronisées.
Auteurs : Meryeme EL JANATI, Malek Mbarek. Enseignant : Mr. Laurent Oyhenart.
Le compte rendu détaillé est dans `docs/Compte_rendu_FreeRTOS_arcade.pdf`.

## Architecture (ARCADE_MODE 2)
- `InputTask` (priorité normale, pile 1 Ko) : lit le joystick et le bouton toutes les 10 ms et dépose l'échantillon dans une **file de messages** (8 entrées de 32 bits).
- `GameTask` (priorité au-dessus de la normale, pile 2 Ko) : attend un échantillon dans la file, puis exécute `Arcade::tick()` en tenant un **mutex**.
- `DisplayTask` (priorité sous la normale, pile 4 Ko) : toutes les 30 ms, exécute `Arcade::draw()` en tenant le même mutex ; fait clignoter la LED bleue toutes les 500 ms.
- Le tas FreeRTOS passe de 2 Ko à 32 Ko (`configTOTAL_HEAP_SIZE`).

Le réglage `ARCADE_MODE` dans `arcade_app.cpp` choisit l'organisation : 0 = boucle unique (sans FreeRTOS), 1 = une tâche, 2 = trois tâches (réglage actuel). Les classes du jeu ne changent pas.

## Compiler et flasher (VS Code, Windows)
Outils : Arm GNU Toolchain (`arm-none-eabi-gcc`), `mingw32-make`, STM32CubeProgrammer, carte reliée en USB (ST-LINK).
- Compiler : tâche **MCU: Build** (Ctrl+Maj+B). Cela produit `build/main_CM4.elf` et `build/main_CM7.elf`.
- Flasher : tâche **MCU: Run**.
- `.vscode/tasks.json` contient les chemins de la salle de TP. `.vscode/tasks.pc-perso.json` contient les chemins pour un PC personnel : renommer ce fichier en `tasks.json` pour l'utiliser.

## Vérification sur la carte
LED verte allumée (démarrage), orange allumée (écran OK), rouge éteinte (aucune erreur), bleue qui clignote (`DisplayTask` tourne), puis le menu « ARCADE < Pong > » à l'écran.
Commandes : voir le README de la version sans FreeRTOS.

## Fichiers
Mêmes classes que la version sans FreeRTOS (`Game`, `Pong`, `SpaceInvaders`, `FlappyBird`, `Arcade`, `IDisplay`, `BoardDisplay`), plus `arcade_app.cpp` (tâches, file, mutex), `main.c`, `LISEZMOI.txt` et `test_pc.cpp` (test sur PC).
