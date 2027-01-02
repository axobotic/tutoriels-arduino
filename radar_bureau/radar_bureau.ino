// Pack Radar de bureau : le capteur balaie la pièce, l'écran dessine les obstacles.
// Carte : ESP32 (ESP32 Dev Module). Bibliothèque à installer : U8g2.
// Montage à essayer. Débranchez le câble USB avant de toucher à un fil.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

// ---------- Vos réglages ----------
const bool MONTAGE = true;           // true : tout au milieu, le temps de visser le support
const int PORTEE_CM = 100;           // distance affichée au bord de l'écran
const int ANGLE_MIN = 15;            // le balayage va de ANGLE_MIN à ANGLE_MAX
const int ANGLE_MAX = 165;
const int PAS = 2;                   // en degrés, entre deux mesures
const int INCLINAISON = 90;          // hauteur du regard : ajustez entre 60 et 120
const bool INVERSER = false;         // true si l'image est en miroir de la réalité

// ---------- Les broches ----------
const int SERVO_TOUR = 13, SERVO_HAUT = 14;
const int TRIG = 5, ECHO = 18;       // ECHO passe par les résistances de 1 kΩ
// Écran : SDA sur 21, SCL sur 22

U8G2_SSD1306_128X64_NONAME_F_HW_I2C ecran(U8G2_R0, U8X8_PIN_NONE);

const int NB = (ANGLE_MAX - ANGLE_MIN) / PAS + 1;
int points[NB];                      // dernière distance vue dans chaque direction
int rang = 0, sens = 1;

// Un servomoteur attend une impulsion de 0,5 à 2,4 ms, 50 fois par seconde
void placer(int broche, int angle) {
  angle = constrain(angle, 0, 180);
  uint32_t micro = 500 + (uint32_t)angle * 1900 / 180;
  ledcWrite(broche, micro * 65536 / 20000);
}

int distanceCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long attente = (unsigned long)PORTEE_CM * 58 + 3000;
  unsigned long duree = pulseIn(ECHO, HIGH, attente);
  int cm = duree / 58;
  return (cm < 2 || cm > PORTEE_CM) ? 0 : cm;   // 0 : rien en vue
}

void versEcran(int angle, float rayon, int &x, int &y) {
  float a = (INVERSER ? 180 - angle : angle) * PI / 180.0;
  x = lround(64 + rayon * cos(a));
  y = lround(63 - rayon * sin(a));
}

void dessiner(int angle, int cm) {
  int x, y;
  ecran.clearBuffer();
  for (int r = 20; r <= 60; r += 20)
    ecran.drawCircle(64, 63, r, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  versEcran(angle, 60, x, y);
  ecran.drawLine(64, 63, x, y);
  for (int i = 0; i < NB; i++) {
    if (points[i] == 0) continue;
    versEcran(ANGLE_MIN + i * PAS, points[i] * 60.0 / PORTEE_CM, x, y);
    ecran.drawBox(x - 1, y - 1, 2, 2);
  }
  ecran.setFont(u8g2_font_6x10_tf);
  ecran.setCursor(0, 8);
  if (cm) { ecran.print(cm); ecran.print(" cm"); }
  else    { ecran.print("--"); }
  ecran.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  ecran.begin();
  ecran.clearBuffer();
  ecran.setFont(u8g2_font_7x13B_tf);
  ecran.drawStr(12, 36, "Radar Axobotic");
  ecran.sendBuffer();

  // Un servomoteur à la fois : l'ordinateur fournit peu de courant
  ledcAttach(SERVO_HAUT, 50, 16);
  placer(SERVO_HAUT, INCLINAISON);
  delay(700);
  ledcAttach(SERVO_TOUR, 50, 16);
  placer(SERVO_TOUR, MONTAGE ? 90 : ANGLE_MIN);
  delay(900);
}

// Mode montage : les servomoteurs restent au milieu, l'écran donne la distance
void attendre() {
  int cm = distanceCm();
  ecran.clearBuffer();
  ecran.setFont(u8g2_font_7x13B_tf);
  ecran.drawStr(0, 13, "Montage :");
  ecran.drawStr(0, 30, "tout au milieu");
  ecran.setCursor(0, 56);
  if (cm) { ecran.print(cm); ecran.print(" cm"); }
  else    { ecran.print("-- cm"); }
  ecran.sendBuffer();
  delay(200);
}

void loop() {
  if (MONTAGE) { attendre(); return; }

  int angle = ANGLE_MIN + rang * PAS;
  placer(SERVO_TOUR, angle);
  delay(25);                         // le temps d'arriver et de se stabiliser
  int cm = distanceCm();
  points[rang] = cm;
  dessiner(angle, cm);
  Serial.printf("%d;%d\n", angle, cm);   // à lire sur l'ordinateur, si vous voulez

  rang += sens;
  if (rang >= NB - 1) { rang = NB - 1; sens = -1; }
  if (rang <= 0)      { rang = 0;      sens = 1; }
}
