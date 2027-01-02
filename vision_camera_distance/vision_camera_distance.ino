// Pack labo Vision : l'image de la caméra sur le téléphone, la distance à l'écran.
// Carte : AI Thinker ESP32-CAM. Bibliothèque à installer : U8g2.
// Montage à essayer. Coupez l'alimentation avant de toucher à un fil.
// Licence MIT, Axobotic, https://axobotic.fr

#include <Arduino.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <esp_http_server.h>
#include <U8g2lib.h>

// ---------- Vos réglages ----------
const char WIFI_NOM[] = "Camera-Axobotic";
constexpr char WIFI_CODE[] = "";     // à choisir : 8 caractères au moins
const bool RETOURNER = false;        // true si l'image est à l'envers

static_assert(sizeof(WIFI_CODE) > 8,
  "Choisissez votre mot de passe Wi-Fi sur la ligne WIFI_CODE (8 caracteres au moins)");

// ---------- Les broches ----------
const int TRIG = 13, ECHO = 12;      // ECHO passe par les deux résistances
// Écran : SDA sur 14, SCL sur 15
U8G2_SSD1306_128X32_UNIVISION_F_SW_I2C ecran(U8G2_R0, 15, 14, U8X8_PIN_NONE);

volatile int distance = 0;           // en cm, 0 : rien en vue
bool cameraOk = false;

// Branchement interne de la caméra, fixé par la carte : ne rien changer ici
bool lancerCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0; c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = 5;  c.pin_d1 = 18; c.pin_d2 = 19; c.pin_d3 = 21;
  c.pin_d4 = 36; c.pin_d5 = 39; c.pin_d6 = 34; c.pin_d7 = 35;
  c.pin_xclk = 0; c.pin_pclk = 22; c.pin_vsync = 25; c.pin_href = 23;
  c.pin_sccb_sda = 26; c.pin_sccb_scl = 27; c.pin_pwdn = 32; c.pin_reset = -1;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_JPEG;
  c.jpeg_quality = 12;
  if (psramFound()) {
    c.frame_size = FRAMESIZE_VGA;  c.fb_count = 2;
    c.fb_location = CAMERA_FB_IN_PSRAM; c.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    c.frame_size = FRAMESIZE_QVGA; c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_DRAM;  c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }
  if (esp_camera_init(&c) != ESP_OK) return false;
  sensor_t *s = esp_camera_sensor_get();
  if (s && RETOURNER) { s->set_vflip(s, 1); s->set_hmirror(s, 1); }
  return true;
}

const char PAGE[] = R"HTML(<!DOCTYPE html><html lang="fr"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Caméra</title><style>
body{font:17px system-ui,sans-serif;margin:0;padding:16px;background:#171A20;color:#fff;text-align:center}
h1{font-size:22px;margin:4px 0 14px}img{width:100%;max-width:640px;border-radius:14px;background:#2C313B;min-height:180px}
b{display:block;font-size:44px;margin:12px 0 0}small{color:#A9B1BF}
</style></head><body><h1>Vision Axobotic</h1><img id="i" alt="Image de la caméra"><b id="d">--</b>
<small>Distance de l'objet devant le capteur</small><script>
document.getElementById('i').src='http://'+location.hostname+':81/video';
const d=document.getElementById('d');setInterval(async()=>{try{const n=+await(await fetch('/distance')).text();
d.textContent=n?n+' cm':'Rien en vue'}catch(e){d.textContent='--'}},500);
</script></body></html>)HTML";

esp_err_t surPage(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  return httpd_resp_send(r, PAGE, HTTPD_RESP_USE_STRLEN);
}

esp_err_t surDistance(httpd_req_t *r) {
  char t[8];
  snprintf(t, sizeof t, "%d", distance);
  httpd_resp_set_type(r, "text/plain");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, t, HTTPD_RESP_USE_STRLEN);
}

// Une vidéo simple : des photos envoyées l'une après l'autre
esp_err_t surVideo(httpd_req_t *r) {
  esp_err_t ok = httpd_resp_set_type(r, "multipart/x-mixed-replace;boundary=axo");
  while (ok == ESP_OK) {
    camera_fb_t *f = esp_camera_fb_get();
    if (!f) return ESP_FAIL;
    char t[80];
    int n = snprintf(t, sizeof t, "\r\n--axo\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", (unsigned)f->len);
    ok = httpd_resp_send_chunk(r, t, n);
    if (ok == ESP_OK) ok = httpd_resp_send_chunk(r, (const char *)f->buf, f->len);
    esp_camera_fb_return(f);
  }
  return ok;
}

void lancerServeurs() {
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t s1 = NULL, s2 = NULL;
  httpd_uri_t u = {};
  u.method = HTTP_GET;
  if (httpd_start(&s1, &c) == ESP_OK) {
    u.uri = "/";         u.handler = surPage;     httpd_register_uri_handler(s1, &u);
    u.uri = "/distance"; u.handler = surDistance; httpd_register_uri_handler(s1, &u);
  }
  // La vidéo occupe son serveur sans arrêt : elle a le sien, sur le port 81
  c.server_port = 81;
  c.ctrl_port += 1;
  if (cameraOk && httpd_start(&s2, &c) == ESP_OK) {
    u.uri = "/video"; u.handler = surVideo; httpd_register_uri_handler(s2, &u);
  }
}

int distanceCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  int cm = pulseIn(ECHO, HIGH, 20000) / 58;
  return cm < 2 || cm > 300 ? 0 : cm;
}

void afficher() {
  char t[16];
  ecran.clearBuffer();
  ecran.setFont(u8g2_font_logisoso16_tr);
  if (!cameraOk)     strcpy(t, "Camera ?");
  else if (distance) snprintf(t, sizeof t, "%d cm", distance);
  else               strcpy(t, "-- cm");
  ecran.drawStr(0, 17, t);
  ecran.setFont(u8g2_font_6x10_tf);
  ecran.drawStr(0, 31, WiFi.softAPIP().toString().c_str());
  ecran.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  cameraOk = lancerCamera();
  ecran.begin();
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NOM, WIFI_CODE, 6, 0, 2);
  lancerServeurs();
}

void loop() {
  distance = distanceCm();
  afficher();
  delay(200);
}
