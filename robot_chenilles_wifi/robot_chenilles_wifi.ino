// Pack Robot à chenilles Wi-Fi : le robot crée son Wi-Fi, le téléphone le pilote.
// Carte : ESP32 (ESP32 Dev Module). Bibliothèque à installer : U8g2.
// Montage à essayer, chenilles en l'air la première fois.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <U8g2lib.h>

// ---------- Vos réglages ----------
const char WIFI_NOM[] = "Robot-Axobotic";
constexpr char WIFI_CODE[] = "";     // à choisir : 8 caractères au moins
const bool INVERSER_GAUCHE = false;  // true si la chenille gauche tourne à l'envers
const bool INVERSER_DROITE = false;  // true si la chenille droite tourne à l'envers

static_assert(sizeof(WIFI_CODE) > 8,
  "Choisissez votre mot de passe Wi-Fi sur la ligne WIFI_CODE (8 caracteres au moins)");

// ---------- Les broches ----------
const int IN1 = 26, IN2 = 27;        // chenille gauche
const int IN3 = 25, IN4 = 33;        // chenille droite
// Écran, facultatif : SDA sur 21, SCL sur 22

const unsigned long SANS_ORDRE = 500; // sans nouvelle du téléphone, arrêt (en ms)
const int PAS_VITESSE = 12;           // démarrage en douceur

U8G2_SSD1306_128X64_NONAME_F_HW_I2C ecran(U8G2_R0, U8X8_PIN_NONE);
volatile int vouluG = 0, vouluD = 0;
volatile unsigned long dernierOrdre = 0;
int reelG = 0, reelD = 0;

const char PAGE[] = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no"><title>Robot</title><style>
*{box-sizing:border-box;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
body{font:17px system-ui,sans-serif;margin:0;padding:20px;background:#171A20;color:#fff;text-align:center;touch-action:manipulation}
h1{font-size:22px;margin:0 0 4px}#e{color:#A9B1BF;min-height:24px}
.g{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;max-width:340px;margin:22px auto}
button{height:92px;border:0;border-radius:20px;background:#2C313B;color:#fff;touch-action:none}
button.on{background:#E4572E}svg{width:38px;height:38px;fill:currentColor;pointer-events:none}
#s{background:#8E1E2F}#s svg{width:30px;height:30px}
label{display:block;max-width:340px;margin:auto}input{width:100%;height:40px;accent-color:#E4572E}
</style></head><body><h1>Robot à chenilles</h1><div id="e">Maintenez une flèche</div><div class="g">
<i></i><button data-g="1" data-d="1" aria-label="Avancer"><svg viewBox="0 0 24 24"><path d="M12 4l9 15H3z"/></svg></button><i></i>
<button data-g="-1" data-d="1" aria-label="Gauche"><svg viewBox="0 0 24 24"><path d="M4 12l15-9v18z"/></svg></button>
<button id="s" data-g="0" data-d="0" aria-label="Stop"><svg viewBox="0 0 24 24"><path d="M4 4h16v16H4z"/></svg></button>
<button data-g="1" data-d="-1" aria-label="Droite"><svg viewBox="0 0 24 24"><path d="M20 12L5 3v18z"/></svg></button>
<i></i><button data-g="-1" data-d="-1" aria-label="Reculer"><svg viewBox="0 0 24 24"><path d="M12 20L3 5h18z"/></svg></button><i></i>
</div><label>Vitesse<input id="v" type="range" min="110" max="255" value="170"></label><script>
let g=0,d=0,occupe=false,b=null;const e=document.getElementById('e'),v=document.getElementById('v');
async function dire(){if(occupe)return;occupe=true;const a=g,c=d;
try{const t=new AbortController(),m=setTimeout(()=>t.abort(),400);
await fetch('/o?g='+a*v.value+'&d='+c*v.value,{signal:t.signal});clearTimeout(m);e.textContent=b?b.ariaLabel:'Prêt'}
catch(x){e.textContent='Robot injoignable'}occupe=false;if(a!=g||c!=d)dire()}
function fin(){if(b)b.classList.remove('on');b=null;g=d=0;dire()}
document.querySelectorAll('button').forEach(k=>{k.onpointerdown=x=>{x.preventDefault();if(b)b.classList.remove('on');
b=k;k.classList.add('on');k.setPointerCapture(x.pointerId);g=+k.dataset.g;d=+k.dataset.d;dire()};
k.onpointerup=k.onpointercancel=fin;k.oncontextmenu=x=>x.preventDefault()});
addEventListener('blur',fin);document.addEventListener('visibilitychange',()=>document.hidden&&fin());
setInterval(()=>{if(b)dire()},150);
</script></body></html>)HTML";

esp_err_t surPage(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  return httpd_resp_send(r, PAGE, HTTPD_RESP_USE_STRLEN);
}

// Un ordre : /o?g=170&d=-170, de -255 à 255 pour chaque chenille
esp_err_t surOrdre(httpd_req_t *r) {
  char q[48], a[8], b[8];
  if (httpd_req_get_url_query_str(r, q, sizeof q) != ESP_OK ||
      httpd_query_key_value(q, "g", a, sizeof a) != ESP_OK ||
      httpd_query_key_value(q, "d", b, sizeof b) != ESP_OK)
    return httpd_resp_send_err(r, HTTPD_400_BAD_REQUEST, "ordre incomplet");
  vouluG = constrain(atoi(a), -255, 255);
  vouluD = constrain(atoi(b), -255, 255);
  dernierOrdre = millis();
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, "ok", 2);
}

void chenille(int a, int b, int v, bool inverser) {
  if (inverser) v = -v;
  ledcWrite(a, v > 0 ? v : 0);
  ledcWrite(b, v < 0 ? -v : 0);
}

int rapprocher(int reel, int voulu) {
  if (voulu == 0) return 0;                       // l'arrêt est immédiat
  if (reel < voulu) return min(reel + PAS_VITESSE, voulu);
  return max(reel - PAS_VITESSE, voulu);
}

void setup() {
  Serial.begin(115200);
  for (int p : {IN1, IN2, IN3, IN4}) {
    ledcAttach(p, 1000, 8);
    ledcWrite(p, 0);
  }
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NOM, WIFI_CODE, 6, 0, 1);      // un seul téléphone à la fois
  String adresse = WiFi.softAPIP().toString();
  Serial.println("http://" + adresse);

  httpd_handle_t serveur = NULL;
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.lru_purge_enable = true;
  if (httpd_start(&serveur, &c) == ESP_OK) {
    httpd_uri_t u = {};
    u.method = HTTP_GET;
    u.uri = "/";  u.handler = surPage;  httpd_register_uri_handler(serveur, &u);
    u.uri = "/o"; u.handler = surOrdre; httpd_register_uri_handler(serveur, &u);
  }

  ecran.begin();
  ecran.clearBuffer();
  ecran.setFont(u8g2_font_6x10_tf);
  ecran.drawStr(0, 9, "Wi-Fi :");
  ecran.drawStr(0, 36, "Puis ouvrez :");
  ecran.setFont(u8g2_font_7x13B_tf);
  ecran.drawStr(0, 23, WIFI_NOM);
  ecran.drawStr(0, 52, adresse.c_str());
  ecran.sendBuffer();
}

void loop() {
  // Téléphone éteint ou trop loin : le robot s'arrête tout seul
  if (millis() - dernierOrdre > SANS_ORDRE) { vouluG = 0; vouluD = 0; }
  reelG = rapprocher(reelG, vouluG);
  reelD = rapprocher(reelD, vouluD);
  chenille(IN1, IN2, reelG, INVERSER_GAUCHE);
  chenille(IN3, IN4, reelD, INVERSER_DROITE);
  delay(10);
}
