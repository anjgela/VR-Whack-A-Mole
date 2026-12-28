# VR Whack-A-Mole

A VR Whack-A-Mole game made in Unreal Engine for Meta Quest. Moles pop up from holes all around you, so you have to listen for them, turn around and hit them with a mallet before they hide again. Watch out for decoys: hitting one takes points away.

![Gameplay](Docs/Images/gameplay.gif)

## Features

- Holes placed 360° around the player
- Grab the mallet and swing it to hit moles
- Spatial audio cues so you can hear where a mole popped up
- Decoy moles that take points away when hit
- Coins and a scoreboard and timer on your wrist
- Choose a 30, 60 or 90 second round
- Main menu, time selection menu and results screen

![Decoy moles](Docs/Images/decoys.gif)

## Level

![Level overview](Docs/Images/level_overview.png)

## Menus

| Main Menu | Time Selection | Results Screen |
|---|---|---|
| ![Main Menu](Docs/Images/main_menu.png) | ![Time Selection](Docs/Images/time_selection.png) | ![Results Screen](Docs/Images/results_screen.png) |

## Built with

- Unreal Engine 5.8 (C++ and Blueprints)
- Meta XR plugins
- Target platform: Meta Quest

## Running the project

1. Install Git LFS and run `git lfs install`
2. Clone the repository
3. Open `VR_Whack_A_Mole.uproject` with Unreal Engine 5.8 and click Yes when it asks to rebuild
4. Start from the `MainMenu` level and use VR Preview with a headset connected

## Team

- **Zayan Khan – Audio Designer:** spatial audio cues that tell the player where moles appear and hammer sound effect.
- **Angela Liguori – Physics Programmer:** mole and hammer physics, including pop-up movement, hit detection and decoy logic.
- **Faith Onyechere – Gameplay Programmer, UX and VR Lead:** game flow (start → game → end), VR functionality, and designing and building the menu.
- **Satyender Singh – Animation & Runtime SFX Integration:** coin creation and supported Blueprint and collision channel work.
- **Zeynep Yıldırım – 3D Environment, Lighting and Visual Assets:** set up the initial Unreal project and prepared the team's GitHub repository for Unreal, designed and built the scene layout and visual style, set up the lighting and sourced the visual assets for the menu.

## Assets

- [Moles and Hammers](https://www.fab.com/listings/c64ace17-bb34-42ae-928d-eb13492f7fff) by Zekirak
- [Low Poly Simple Nature Pack](https://www.fab.com/listings/dbc49f41-e739-40c4-a09c-3587d30180de) by JustCreate
- [Cozy UI](https://dobo-ui.itch.io/cozy-ui) by dobo-ui
- [Fredoka](https://fonts.google.com/specimen/Fredoka) font
- [Mole squeak](https://hugesounds.com/en/animal-sounds/sounds-of-a-mole-animal/657-single-squeak-of-a-mole.html) (Hugesounds) and [mallet bonk](https://www.casper.tw/sound-effects/bonk/#mallet-mole-bonk) (Casper) sounds
