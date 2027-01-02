// Pack labo Découverte : un robot qui évite les obstacles, avec un visage.
// Carte : Arduino Uno. Bibliothèque à installer : U8g2.
// Montage à essayer. Coupez l'alimentation avant de toucher à un fil.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Wire.h>
#include <U8g2lib.h>

// ---------- Vos réglages ----------
const int VITESSE = 170;             // de 120 (lent) à 255 (rapide)
const int DISTANCE_MIN = 25;         // en cm : plus près, le robot s'arrête et tourne
const bool INVERSER_GAUCHE = false;  // true si le moteur gauche tourne à l'envers
const bool INVERSER_DROITE = false;  // true si le moteur droit tourne à l'envers

// ---------- Les broches ----------
const int TRIG = 7, ECHO = 8;
const int IN1 = 5, IN2 = 6;          // moteur gauche
const int IN3 = 9, IN4 = 10;         // moteur droit
// Écran : SDA sur A4, SCL sur A5

U8G2_SSD1306_128X32_UNIVISION_1_HW_I2C ecran(U8G2_R0, U8X8_PIN_NONE);

const int RIEN = 400;                // valeur donnée quand aucun écho ne revient
bool enRoute = false;
bool tournerADroite = true;

// Un moteur : de -255 (arrière) à 255 (avant), 0 pour l'arrêt
void moteur(int a, int b, int v, bool inverser) {
  if (inverser) v = -v;
  analogWrite(a, v > 0 ? v : 0);
  analogWrite(b, v < 0 ? -v : 0);
}

void rouler(int gauche, int droite) {
  moteur(IN1, IN2, gauche, INVERSER_GAUCHE);
  moteur(IN3, IN4, droite, INVERSER_DROITE);
}

int uneMesure() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long duree = pulseIn(ECHO, HIGH, 25000UL);
  return duree == 0 ? RIEN : (int)(duree / 58);
}

// Trois mesures, on garde celle du milieu : un écho raté ne compte pas
int distanceCm() {
  int a = uneMesure(); delay(12);
  int b = uneMesure(); delay(12);
  int c = uneMesure();
  return max(min(a, b), min(max(a, b), c));
}

// regard : -1 à gauche, 0 devant, 1 à droite. ouvert : hauteur des yeux
void visage(int regard, int ouvert) {
  ecran.firstPage();
  do {
    for (int i = 0; i < 2; i++) {
      int x = 24 + i * 48;
      ecran.setDrawColor(1);
      ecran.drawRBox(x, 16 - ouvert / 2, 32, ouvert, 3);
      if (ouvert > 16) {
        ecran.setDrawColor(0);
        ecran.drawBox(x + 11 + regard * 8, 11, 10, 10);
      }
    }
  } while (ecran.nextPage());
}

void message(const __FlashStringHelper *ligne1, const __FlashStringHelper *ligne2) {
  ecran.firstPage();
  do {
    ecran.setDrawColor(1);
    ecran.setFont(u8g2_font_6x13_tf);
    ecran.setCursor(0, 13); ecran.print(ligne1);
    ecran.setCursor(0, 29); ecran.print(ligne2);
  } while (ecran.nextPage());
}

void setup() {
  const int sorties[] = {TRIG, IN1, IN2, IN3, IN4};
  for (int broche : sorties) {
    pinMode(broche, OUTPUT);
    digitalWrite(broche, LOW);
  }
  pinMode(ECHO, INPUT);
  ecran.begin();
  message(F("Main devant le"), F("capteur : depart"));
}

void loop() {
  int d = distanceCm();

  // Le robot attend votre main. C'est aussi le test du capteur :
  // s'il est mal branché, le robot ne part pas.
  if (!enRoute) {
    if (d > 1 && d < 15) {
      visage(0, 28);
      delay(2000);                   // le temps de retirer la main
      enRoute = true;
    }
    delay(50);
    return;
  }

  if (d < DISTANCE_MIN) {
    rouler(0, 0);
    visage(0, 8);                    // il plisse les yeux
    delay(250);
    rouler(-VITESSE, -VITESSE);      // recule
    delay(400);
    rouler(0, 0);
    delay(150);
    visage(tournerADroite ? 1 : -1, 28);
    if (tournerADroite) rouler(VITESSE, -VITESSE);
    else                rouler(-VITESSE, VITESSE);
    delay(350);
    rouler(0, 0);
    delay(150);
    tournerADroite = !tournerADroite;
    visage(0, 28);
  } else {
    rouler(VITESSE, VITESSE);
  }
}
