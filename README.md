# Tutoriels Arduino en français, Axobotic

Les programmes des tutoriels d'[Axobotic](https://axobotic.fr), la boutique des robots et de la tech. Ils sont courts, en français, et faits pour être modifiés.

Les tutoriels complets, avec les schémas et les réglages, seront en ligne à l'ouverture du site, fin janvier 2027.

## Les programmes

| Dossier | Ce que fait le montage | Matériel |
|---|---|---|
| [`robot_evite_obstacles`](robot_evite_obstacles) | Le robot avance, voit un obstacle, recule et tourne | Arduino Uno R3, capteur HC-SR04, module L298N, châssis à deux moteurs, alimentation pour les moteurs |
| [`servomoteur_mg996r`](servomoteur_mg996r) | Vous tapez un angle sur l'ordinateur, le moteur s'y place en douceur | Arduino Uno R3, servomoteur MG996R, alimentation séparée de 5 à 6 V et 3 A |

**Les programmes des packs labo**

| Dossier | Ce que fait le montage | Carte à choisir |
|---|---|---|
| [`decouverte_robot_obstacles`](decouverte_robot_obstacles) | Le robot évite les obstacles, un petit écran lui donne des yeux | Arduino Uno |
| [`vision_camera_distance`](vision_camera_distance) | L'image de la caméra sur le téléphone, la distance à l'écran | AI Thinker ESP32-CAM |
| [`radar_bureau`](radar_bureau) | Un capteur balaie la pièce, l'écran dessine les obstacles | ESP32 Dev Module |
| [`plantes_connectees`](plantes_connectees) | Humidité de deux pots, LED d'alerte et courbe sur 24 heures | ESP32 Dev Module |
| [`robot_chenilles_wifi`](robot_chenilles_wifi) | Un robot à chenilles piloté depuis le téléphone, sans application | ESP32 Dev Module |

Bibliothèque à installer pour ces cinq programmes : **U8g2**. Pour les cartes ESP32, installez « esp32 par Espressif Systems », version 3 ou plus récente.

## Le câblage

**Robot qui évite les obstacles**

| Module | Broche | Arduino |
|---|---|---|
| HC-SR04 | VCC, GND | 5V, GND |
| HC-SR04 | TRIG, ECHO | 9, 10 |
| L298N | ENA, IN1, IN2 | 5, 2, 3 |
| L298N | ENB, IN3, IN4 | 6, 4, 7 |
| L298N | GND | GND, commun avec la batterie |

Retirez les cavaliers ENA et ENB du module L298N, sinon la vitesse ne se règle pas.

**Servomoteur MG996R**

| Fil du moteur | À relier à |
|---|---|
| Orange (signal) | Broche 9 |
| Rouge (plus) | Borne + de l'alimentation séparée |
| Marron (masse) | Borne - de l'alimentation, reliée aussi au GND de la carte |

**Programmes des packs labo**

| Programme | Écran (SDA, SCL) | Autres broches |
|---|---|---|
| `decouverte_robot_obstacles` | A4, A5 | Trig 7, Echo 8, IN1 à IN4 sur 5, 6, 9, 10 |
| `vision_camera_distance` | 14, 15 | Trig 13, Echo 12 |
| `radar_bureau` | 21, 22 | Servomoteurs 13 et 14, Trig 5, Echo 18 |
| `plantes_connectees` | 21, 22 | Capteurs 34 et 35, LED 26 |
| `robot_chenilles_wifi` | 21, 22 | IN1 à IN4 sur 26, 27, 25, 33 |

Sur une carte ESP32, la sortie Echo du capteur HC-SR04 délivre 5 V : c'est trop. Placez 1 kΩ entre Echo et la broche, puis 2 kΩ entre la broche et la masse. Pour ces programmes, laissez en place les cavaliers ENA et ENB du L298N.

## Sécurité

- Coupez l'alimentation avant de toucher au câblage et vérifiez les polarités.
- N'alimentez jamais le servomoteur par la broche 5V de la carte.
- Ces moteurs peuvent pincer. Avec un enfant, un adulte reste présent.

## Essais

Les programmes ont été compilés pour les cartes indiquées. Ceux des packs labo ont aussi tourné dans un simulateur, mais pas encore sur de vraies pièces : ce sont des montages à essayer. Vérifiez votre câblage avant le premier essai, moteurs libres. Une erreur, une idée ? Ouvrez une « issue ».

## In English

Short Arduino sketches from the French tutorials of [Axobotic](https://axobotic.fr), a robot and tech store opening in late January 2027. Comments are in French, code is under the MIT licence.

## Licence

[MIT](LICENSE). Vous pouvez utiliser, modifier et partager ces programmes, même en classe.
