# Mission Tassili

Pilotez un rover sur un plateau de grès, alignez sa pince sur un échantillon, puis déposez-le dans le bac arrière. Cette scène fictive s’inspire des paysages sahariens. Le rocher photographié utilisé comme ressource provient du Namaqualand.

![Le rover, sa pince et la pierre à prélever dans la scène OpenGL](Apercu.jpg)

## Démarrage sous Windows

1. Extrayez **tout** le ZIP dans un dossier.
2. Pour jouer, lancez **MissionTassili.exe**. L’application Windows x64 nécessite un pilote graphique prenant en charge OpenGL 3.3 Core. Les modèles, les textures et les shaders se chargent localement.
3. Pour travailler sur le code, ouvrez **MissionTassili.sln** dans Visual Studio avec la charge de travail **Développement Desktop en C++** et un SDK Windows 10 ou 11. Sélectionnez **Release | x64** et appuyez sur **F5** dans l’IDE. La configuration Debug est également fournie. Les chemins de la solution sont relatifs au projet.

## Première collecte

La pierre est droit devant le rover au départ. Appuyez sur **E** à l’arrêt pour montrer une prise à vide. Avancez avec **↑** jusqu’à superposer le repère blanc de la pince et le cercle orange de la pierre. Les marques deviennent vertes et le tableau de bord affiche **Prêt à saisir**. Relâchez la flèche, puis appuyez sur **E**. Quand la pierre est en l’air, vous pouvez avancer et tourner pour observer son mouvement avec la pince. Appuyez une deuxième fois sur **E** pour déposer la pierre dans le bac. Elle accompagne alors le rover dans ses déplacements.

Pour une démonstration reproductible, appuyez sur **F5 dans la fenêtre de la scène**. Le rover recommence sa mission, manque une première prise, s’aligne, saisit l’échantillon, le transporte et le dépose. **R** permet à tout moment de reprendre la main au point de départ.

| Commande | Action |
|---|---|
| ↑ / ↓ ou Z / S ou W / S | Avancer / reculer |
| ← / → ou Q / D ou A / D | Pivoter à gauche / à droite |
| E | Tenter une saisie, puis demander le dépôt |
| Clic gauche maintenu et déplacement de la souris | Tourner la caméra autour du rover |
| Molette | Rapprocher ou éloigner la caméra |
| F5 / R | Lancer la démonstration / recommencer en commande manuelle |
| 1 / 2 / 3 | Activer ou couper les ombres, le relief des textures ou la poussière |
| H / Tabulation | Afficher l’aide / masquer ou réafficher toute l’interface |
| Échap | Quitter |

## Construction de la scène

- **Modélisation et transformations.** Le châssis est un maillage OBJ original à pans coupés. Les roues, les suspensions, le mât, le bac et les deux doigts de la pince sont assemblés dans le repère du rover. Une cinématique inverse à deux segments place le poignet à la hauteur voulue. La tourelle pivote vers le bac pendant le transfert.
- **Interaction.** Au moment de la fermeture, la position de la pierre est vérifiée dans le repère local de la pince. La pierre conserve sa pose relative pendant le transport. Au dépôt, elle passe dans le repère du bac. Les animations et le mouvement sont mis à jour à pas fixe.
- **Pipeline du semestre.** OpenGL 3.3 Core, GLFW, GLAD, GLM, buffers de sommets et d’indices, matrices modèle-vue-projection, test de profondeur, import OBJ, normales, UV et lumière ambiante, diffuse et spéculaire.
- **Ombres portées.** Une première passe rend la profondeur depuis le soleil. Le shader de surface la consulte avec un filtrage sur neuf échantillons. Observez l’ombre sous la pierre pendant la levée et comparez avec la touche **1**.
- **Relief des textures.** Les cartes de normales du sable et du grès modifient la direction d’éclairage par fragment. Comparez leur effet de près avec la touche **2**.
- **Poussière et relief du décor.** Les roues en déplacement émettent des particules qui s’élargissent et s’effacent. Le sol périphérique et les formations rocheuses sont générés de manière déterministe. La zone de collecte reste plane.

## Repères dans le code

| Fichier ou dossier | Rôle |
|---|---|
| `src/Application.cpp` | Fenêtre, commandes, caméra, boucle à pas fixe et vérification de la mission |
| `src/Mission.cpp` | États du bras, cinématique, conditions de prise et de dépôt, particules et démo |
| `src/Geometry.cpp` | Lecture des OBJ triangulés avec UV et normales, maillages, buffers GPU |
| `src/Scene.cpp` | Assemblage du rover et disposition du décor |
| `src/Graphics.cpp` | Ressources OpenGL, textures, passe de profondeur et rendu final |
| `src/Hud.cpp` | Repères de visée, aide et état de la collecte |
| `shaders/` | Programmes GLSL de surface, de profondeur, de ciel, de poussière et d’interface |
| `models/`, `textures/` | Maillages, images de matériau et atlas typographique |
| `vendor/`, `licences/` | Dépendances embarquées et notices |

## Ressources externes

- Le modèle de grès **Namaqualand Boulder 02**, photographié par Greg Zaal et modélisé par Rico Cilliers, a été simplifié, redimensionné et converti en OBJ triangulé pour cette scène. Sa couleur et sa carte de normales sont fournies. [Fiche Poly Haven](https://polyhaven.com/a/namaqualand_boulder_02)
- Le sol utilise les cartes couleur et normale OpenGL de **Sandy Gravel 02**, de Dario Barresi. Les deux ressources Poly Haven sont sous CC0. [Fiche du matériau](https://polyhaven.com/a/sandy_gravel_02) · [Licence](https://polyhaven.com/license)
- Les shaders GLSL du projet sont fournis en source. Le chapitre de Joey de Vries explique la technique de projection utilisée pour les ombres. [Shadow Mapping, LearnOpenGL](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping)
- L’interface utilise un atlas raster de **Barlow SemiBold**. GLFW est lié statiquement pour Windows x64. GLAD, GLM et stb_image sont distribués avec leurs notices. La licence de stb_image figure à la fin de son fichier d’en-tête. [Barlow](https://github.com/google/fonts/tree/main/ofl/barlow) · [GLFW](https://www.glfw.org/) · [GLAD](https://github.com/Dav1dde/glad) · [GLM](https://github.com/g-truc/glm) · [stb](https://github.com/nothings/stb)
