// Pack Plantes connectées : deux pots surveillés, à l'écran et sur le téléphone.
// Carte : ESP32 (ESP32 Dev Module). Bibliothèque à installer : U8g2.
// Montage à essayer. Débranchez le câble USB avant de toucher à un fil.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <U8g2lib.h>

// ---------- Vos réglages ----------
const char WIFI_NOM[] = "";          // votre Wi-Fi. Laissez vide pour vous en passer
const char WIFI_CODE[] = "";
const bool ETALONNAGE = true;        // true : l'écran montre les mesures brutes

struct Pot {
  const char *nom;                   // 9 lettres au plus, sans accent
  int broche;
  int sec;                           // mesure en terre sèche, en millivolts
  int humide;                        // mesure juste après l'arrosage, en millivolts
  int seuil;                         // en dessous de ce pourcentage : à arroser
  int mv, pourcent;
  bool soif, absent;
};
Pot pots[2] = {
  {"Basilic", 34, 2600, 1200, 30, 0, 0, false, false},
  {"Ficus",   35, 2600, 1200, 30, 0, 0, false, false},
};

// ---------- Les broches ----------
const int LED = 26;                  // LED rouge, avec une résistance de 220 ohms
// Capteurs sur 34 et 35. Écran : SDA sur 21, SCL sur 22

const unsigned long ENTRE_MESURES = 10000;      // 10 secondes
const unsigned long ENTRE_POINTS = 600000;      // un point de courbe toutes les 10 min
const int NB_POINTS = 144;                      // soit 24 heures

U8G2_SSD1306_128X64_NONAME_F_HW_I2C ecran(U8G2_R0, U8X8_PIN_NONE);
WebServer serveur(80);
int8_t courbe[2][NB_POINTS];
int nbPoints = 0;
unsigned long derniereMesure = 0, dernierPoint = 0;
bool serveurLance = false;

void mesurer(Pot &p) {
  long somme = 0;
  for (int i = 0; i < 20; i++) { somme += analogReadMilliVolts(p.broche); delay(5); }
  p.mv = somme / 20;
  p.absent = p.mv < 400;             // un capteur branché ne descend pas si bas
  if (p.absent) { p.soif = false; return; }
  int ecart = p.sec - p.humide;
  p.pourcent = ecart > 0 ? constrain((p.sec - p.mv) * 100L / ecart, 0L, 100L) : 0;
  // 8 points d'écart entre l'alerte et sa fin, pour que la LED n'hésite pas
  if (p.pourcent < p.seuil) p.soif = true;
  else if (p.pourcent > p.seuil + 8) p.soif = false;
}

void afficher() {
  char t[24];
  ecran.clearBuffer();
  for (int i = 0; i < 2; i++) {
    Pot &p = pots[i];
    int y = i * 27;
    ecran.setFont(u8g2_font_7x13B_tf);
    ecran.drawStr(0, y + 11, p.nom);
    if (p.absent)        strcpy(t, "capteur ?");
    else if (ETALONNAGE) snprintf(t, sizeof t, "%d mV", p.mv);
    else if (p.soif)     strcpy(t, "a arroser");
    else                 snprintf(t, sizeof t, "%d %%", p.pourcent);
    ecran.drawStr(128 - ecran.getStrWidth(t), y + 11, t);
    ecran.drawFrame(0, y + 15, 128, 8);
    if (!p.absent) ecran.drawBox(2, y + 17, 124 * p.pourcent / 100, 4);
  }
  ecran.setFont(u8g2_font_6x10_tf);
  if (ETALONNAGE)                         strcpy(t, "Etalonnage en cours");
  else if (strlen(WIFI_NOM) == 0)         strcpy(t, "Sans Wi-Fi");
  else if (WiFi.status() != WL_CONNECTED) strcpy(t, "Recherche du Wi-Fi");
  else                                    snprintf(t, sizeof t, "%s", WiFi.localIP().toString().c_str());
  ecran.drawStr(0, 63, t);
  ecran.sendBuffer();
}

void noterPoint() {
  if (nbPoints == NB_POINTS) {
    for (int i = 0; i < 2; i++) memmove(courbe[i], courbe[i] + 1, NB_POINTS - 1);
    nbPoints--;
  }
  for (int i = 0; i < 2; i++) courbe[i][nbPoints] = pots[i].absent ? -1 : pots[i].pourcent;
  nbPoints++;
}

const char HAUT[] PROGMEM = R"(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><meta http-equiv="refresh" content="30">
<title>Mes plantes</title><style>
body{font:17px system-ui,sans-serif;margin:0;padding:20px;background:#F6F7F9;color:#1B1E24}
main{max-width:520px;margin:auto}h1{font-size:24px}
section{background:#fff;border-radius:16px;padding:18px;margin:0 0 16px}
h2{margin:0;font-size:19px}b{font-size:38px}.s{color:#B5380B;font-weight:700}
svg{width:100%;height:90px;display:block;margin-top:10px}small{color:#5A6170}
</style></head><body><main><h1>Mes plantes</h1>)";

void page() {
  String h = FPSTR(HAUT);
  for (int i = 0; i < 2; i++) {
    Pot &p = pots[i];
    h += "<section><h2>"; h += p.nom; h += "</h2>";
    if (p.absent) h += "<p class=s>Capteur débranché ?</p>";
    else {
      h += "<b>"; h += p.pourcent; h += " %</b><p";
      h += p.soif ? " class=s>À arroser" : ">Tout va bien";
      h += "</p><svg viewBox='0 0 143 100' preserveAspectRatio=none><line x1=0 x2=143 y1=";
      h += 100 - p.seuil; h += " y2="; h += 100 - p.seuil;
      h += " stroke='#E56A33' stroke-dasharray=3 /><polyline fill=none stroke='#1C6DD0' stroke-width=1.5 points='";
      for (int k = 0; k < nbPoints; k++)
        if (courbe[i][k] >= 0) { h += k; h += ','; h += 100 - courbe[i][k]; h += ' '; }
      h += "'/></svg><small>Dernières 24 heures. Pointillé : seuil d'arrosage.</small>";
    }
    h += "</section>";
  }
  h += "<small>Le pourcentage est une tendance, pas une mesure exacte.</small></main></body></html>";
  serveur.send(200, "text/html; charset=utf-8", h);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);
  ecran.begin();
  if (strlen(WIFI_NOM) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_NOM, WIFI_CODE);
  }
  for (Pot &p : pots) mesurer(p);
  noterPoint();
  afficher();
}

void loop() {
  unsigned long t = millis();

  if (!serveurLance && WiFi.status() == WL_CONNECTED) {
    MDNS.begin("plantes");           // adresse : http://plantes.local
    serveur.on("/", page);
    serveur.begin();
    serveurLance = true;
    afficher();
  }
  if (serveurLance) serveur.handleClient();

  if (t - derniereMesure >= (ETALONNAGE ? 1000 : ENTRE_MESURES)) {
    derniereMesure = t;
    for (Pot &p : pots) {
      mesurer(p);
      Serial.printf("%s : %d mV, %d %%\n", p.nom, p.mv, p.pourcent);
    }
    digitalWrite(LED, !ETALONNAGE && (pots[0].soif || pots[1].soif));
    afficher();
  }
  if (t - dernierPoint >= ENTRE_POINTS) {
    dernierPoint = t;
    noterPoint();
  }
  delay(2);
}
