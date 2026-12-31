// Servomoteur MG996R pilote depuis le moniteur serie (9600 bauds)
// Alimentez le moteur a part (5 a 6 V, 3 A), masses reliees. Jamais sur la broche 5V.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Servo.h>

const int BROCHE_SERVO = 9;
const int ANGLE_MIN = 30;
const int ANGLE_MAX = 150;
const int PAUSE_MS = 15;

Servo moteur;
int angleActuel = 90;

void allerA(int cible) {
  cible = constrain(cible, ANGLE_MIN, ANGLE_MAX);
  while (angleActuel != cible) {
    angleActuel += (cible > angleActuel) ? 1 : -1;
    moteur.write(angleActuel);
    delay(PAUSE_MS);
  }
}

void setup() {
  Serial.begin(9600);
  moteur.write(angleActuel);
  moteur.attach(BROCHE_SERVO);
  Serial.println("Tapez un angle entre 30 et 150");
}

void loop() {
  if (Serial.available() == 0) return;
  String texte = Serial.readStringUntil('\n');
  texte.trim();
  if (texte.length() == 0 || !isDigit(texte[0])) return;
  allerA(texte.toInt());
  Serial.print("Position : ");
  Serial.println(angleActuel);
}
