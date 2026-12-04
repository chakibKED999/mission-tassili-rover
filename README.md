# Mission Tassili — Un rover géologique en OpenGL

Mission Tassili est un projet de synthèse d’image en **C++17 et OpenGL 3.3 Core**. Vous pilotez un rover à six roues sur un plateau de grès inspiré du Sahara. Votre mission est de prélever une pierre avec sa pince articulée, de la transporter et de la déposer dans le bac arrière.

![Le rover à six roues, son bras articulé et la pierre à prélever sur le plateau de grès](Apercu.jpg)

## Lancer le projet

L’application fonctionne hors ligne sous **Windows x64** avec un pilote graphique compatible **OpenGL 3.3 Core**. Les modèles, textures, shaders et bibliothèques sont inclus.

- **Depuis le ZIP**, extrayez l’archive entière, puis lancez `MissionTassili.exe`.
- **Depuis les sources**, ouvrez [MissionTassili.sln](MissionTassili.sln) dans Visual Studio avec la charge de travail **Développement Desktop en C++** et un SDK Windows 10 ou 11. Choisissez **Release | x64**, puis appuyez sur **F5** pour compiler et lancer la scène. Le projet a été testé avec Visual Studio 2026.

Une fois la scène ouverte, appuyez sur **F5 dans la fenêtre du rover** pour voir une démonstration automatique. Elle commence par une prise à vide et se termine avec l’échantillon à bord.

## Réussir le premier prélèvement

1. Au départ, appuyez sur **E**. La pince se ferme à côté de la pierre, qui reste au sol.
2. Avancez avec **↑**. Le repère blanc indique où la pince descendra et le cercle orange entoure l’échantillon. Arrêtez-vous lorsque les deux repères deviennent verts et que **Prêt à saisir** apparaît.
3. Appuyez sur **E** pour saisir la pierre. Une fois le bras levé, faites pivoter le rover pour observer la pierre suivre la pince.
4. Appuyez de nouveau sur **E**. Le bras pivote vers l’arrière, descend et relâche la pierre. Vous pouvez repartir avec l’échantillon dans le bac.

| Commande | Action |
|---|---|
| ↑ / ↓ et ← / → | Avancer, reculer et pivoter. ZQSD et WASD fonctionnent également. |
| E | Saisir la pierre ou la déposer dans le bac |
| Clic gauche maintenu + déplacement de la souris | Tourner la caméra autour du rover |
| Molette | Régler le zoom |
| F5 / R | Lancer la démonstration / recommencer en pilotage manuel |
| 1 / 2 / 3 | Basculer respectivement les ombres, le relief des textures et la poussière |
| H / Tabulation / Échap | Afficher l’aide, masquer ou afficher l’interface, quitter |

## Comment fonctionne la saisie ?

Le bras possède deux segments. À chaque étape, la **cinématique inverse** calcule les angles de l’épaule et du coude qui placent le poignet à la position voulue. À la fermeture des doigts, le programme vérifie si la pierre se trouve dans la zone de prise.

Si la prise réussit, la position et l’orientation de la pierre sont mémorisées **par rapport à la pince**. Le rover peut donc avancer ou tourner sans que l’échantillon glisse. Au dépôt, le programme exprime la pose de la pierre **par rapport au bac**. Ces changements de repère sont visibles pendant toute la manœuvre. [Logique et animation du bras](src/Mission.cpp)

## Techniques de rendu

| Technique | Ce qu’on peut observer |
|---|---|
| Modélisation et transformations hiérarchiques | Le châssis est un maillage OBJ original. Les roues tournent autour de leurs axes et la tourelle entraîne les deux segments du bras. |
| Éclairage et ombres portées | Une carte de profondeur calculée depuis le soleil projette l’ombre du rover et de la pierre. Avec **1**, comparez l’ombre au sol avant et pendant la levée. |
| Textures et *normal mapping* | Les cartes de normales modifient l’éclairage du sable et de la roche. Zoomez sur l’échantillon puis appuyez sur **2** pour observer le relief de surface. |
| Particules et décor procédural | Les roues en mouvement soulèvent de la poussière qui se disperse derrière le rover. Les formations de grès et le relief périphérique sont générés par le programme. |

Le rendu utilise GLFW pour la fenêtre et les entrées, GLAD pour charger OpenGL, GLM pour les calculs géométriques et des shaders GLSL pour les différentes passes. [Assemblage de la scène](src/Scene.cpp) · [Rendu OpenGL](src/Graphics.cpp) · [Shaders](shaders/)

## Crédits

- **Roche** — *Namaqualand Boulder 02*, photographié par Greg Zaal et modélisé par Rico Cilliers. Le modèle a été simplifié et converti en OBJ pour la scène. [Modèle Poly Haven](https://polyhaven.com/a/namaqualand_boulder_02)
- **Sol** — *Sandy Gravel 02*, de Dario Barresi. Les ressources de la roche et du sol sont distribuées sous CC0. [Texture Poly Haven](https://polyhaven.com/a/sandy_gravel_02) · [Licence des ressources](https://polyhaven.com/license)
- **Interface** — Les textes utilisent un atlas de la police Barlow SemiBold. [Licence de la police](licences/Barlow.txt)
