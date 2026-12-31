# Tutoriels Arduino en français, Axobotic

Les programmes des tutoriels d'[Axobotic](https://axobotic.fr), la boutique des robots et de la tech. Ils sont courts, en français, et faits pour être modifiés.

Les tutoriels complets, avec les schémas et les réglages, seront en ligne à l'ouverture du site, fin janvier 2027.

## Les programmes

| Dossier | Ce que fait le montage | Matériel |
|---|---|---|
| [`robot_evite_obstacles`](robot_evite_obstacles) | Le robot avance, voit un obstacle, recule et tourne | Arduino Uno R3, capteur HC-SR04, module L298N, châssis à deux moteurs, alimentation pour les moteurs |
| [`servomoteur_mg996r`](servomoteur_mg996r) | Vous tapez un angle sur l'ordinateur, le moteur s'y place en douceur | Arduino Uno R3, servomoteur MG996R, alimentation séparée de 5 à 6 V et 3 A |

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

## Sécurité

- Coupez l'alimentation avant de toucher au câblage et vérifiez les polarités.
- N'alimentez jamais le servomoteur par la broche 5V de la carte.
- Ces moteurs peuvent pincer. Avec un enfant, un adulte reste présent.

## Essais

Les programmes ont été compilés pour Arduino Uno. Vérifiez votre câblage avant le premier essai, moteurs libres. Une erreur, une idée ? Ouvrez une « issue ».

## In English

Short Arduino sketches from the French tutorials of [Axobotic](https://axobotic.fr), a robot and tech store opening in late January 2027. Comments are in French, code is under the MIT licence.

## Licence

[MIT](LICENSE). Vous pouvez utiliser, modifier et partager ces programmes, même en classe.
