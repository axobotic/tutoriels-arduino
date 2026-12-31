// Robot qui evite les obstacles : Arduino Uno, capteur HC-SR04, module L298N
// Coupez l'alimentation avant de modifier le cablage.
// Licence MIT, Axobotic, https://axobotic.fr

const int TRIG = 9;
const int ECHO = 10;
const int ENA = 5, IN1 = 2, IN2 = 3;
const int ENB = 6, IN3 = 4, IN4 = 7;
const int VITESSE = 160;
const int DISTANCE_MIN = 20;

void moteurs(int gauche, int droite) {
  digitalWrite(IN1, gauche > 0); digitalWrite(IN2, gauche < 0);
  digitalWrite(IN3, droite > 0); digitalWrite(IN4, droite < 0);
  analogWrite(ENA, gauche == 0 ? 0 : VITESSE);
  analogWrite(ENB, droite == 0 ? 0 : VITESSE);
}

long distanceCm() {
  digitalWrite(TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long duree = pulseIn(ECHO, HIGH, 30000);
  return duree == 0 ? 400 : duree / 58;
}

void setup() {
  int sorties[] = {TRIG, ENA, IN1, IN2, ENB, IN3, IN4};
  for (int broche : sorties) pinMode(broche, OUTPUT);
  pinMode(ECHO, INPUT);
}

void loop() {
  if (distanceCm() < DISTANCE_MIN) {
    moteurs(0, 0);   delay(200);
    moteurs(-1, -1); delay(400);
    moteurs(1, -1);  delay(350);
  } else {
    moteurs(1, 1);
  }
  delay(60);
}
