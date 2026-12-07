#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESP_I2S.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <WiFiManager.h>

#define I2S_SCK  4
#define I2S_WS   5
#define I2S_SD   6
#define RGB_PIN  21
#define BOOT_BTN 0   // Botón BOOT integrado en la ESP32-S3-Zero

I2SClass i2s;
WiFiUDP udp;
Preferences prefs;

int32_t audio_buffer[512];
char pc_ip[40]   = "192.168.1.10";
char pc_port[10] = "5000";
int  puerto_udp  = 5000;
bool actualizando_ota = false;

// Callback que guarda la IP y puerto nuevos cuando se presiona "Save" en el portal web
void guardarConfigCallback() {
  prefs.begin("mic-cfg", false);
  prefs.putString("pc_ip", pc_ip);
  prefs.putString("pc_port", pc_port);
  prefs.end();
}

void abrirPortalConfiguracion() {
  rgbLedWrite(RGB_PIN, 30, 40, 0); // Amarillo: modo configuración activo
  i2s.end();

  WiFiManager wm;
  wm.setSaveConfigCallback(guardarConfigCallback);

  // Campos personalizados en el formulario web
  WiFiManagerParameter custom_ip("server", "IP de la PC (ffmpeg)", pc_ip, 40);
  WiFiManagerParameter custom_port("port", "Puerto UDP", pc_port, 10);
  wm.addParameter(&custom_ip);
  wm.addParameter(&custom_port);

  // Inicia el punto de acceso "ESP32-Mic-Setup" (sin contraseña)
  wm.startConfigPortal("ESP32-Mic-Setup");

  // Actualizar variables en memoria tras guardar
  strcpy(pc_ip, custom_ip.getValue());
  strcpy(pc_port, custom_port.getValue());
  guardarConfigCallback();
  ESP.restart();
}

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN, INPUT_PULLUP);
  rgbLedWrite(RGB_PIN, 0, 40, 0); // Rojo: iniciando / conectando Wi-Fi

  // 1. Leer IP y puerto guardados en memoria permanente
  prefs.begin("mic-cfg", true);
  String saved_ip   = prefs.getString("pc_ip", "192.168.1.10");
  String saved_port = prefs.getString("pc_port", "5000");
  prefs.end();

  saved_ip.toCharArray(pc_ip, sizeof(pc_ip));
  saved_port.toCharArray(pc_port, sizeof(pc_port));
  puerto_udp = atoi(pc_port);

  // 2. Intentar conectar al último Wi-Fi guardado; si falla en 15s, abre portal solo
  WiFiManager wm;
  wm.setConnectTimeout(15);
  wm.setSaveConfigCallback(guardarConfigCallback);

  WiFiManagerParameter custom_ip("server", "IP de la PC (ffmpeg)", pc_ip, 40);
  WiFiManagerParameter custom_port("port", "Puerto UDP", pc_port, 10);
  wm.addParameter(&custom_ip);
  wm.addParameter(&custom_port);

  if (!wm.autoConnect("ESP32-Mic-Setup")) {
    ESP.restart();
  }

  // Si se configuró por primera vez en el autoConnect, guardar parámetros
  if (strcmp(pc_ip, custom_ip.getValue()) != 0 || strcmp(pc_port, custom_port.getValue()) != 0) {
    strcpy(pc_ip, custom_ip.getValue());
    strcpy(pc_port, custom_port.getValue());
    puerto_udp = atoi(pc_port);
    guardarConfigCallback();
  }

  WiFi.setSleep(false);
  WiFi.setTxPower(WIFI_POWER_15dBm);

  // 3. Configurar ArduinoOTA
  ArduinoOTA.setHostname("esp32s3-mic");
  ArduinoOTA.onStart([]() {
    actualizando_ota = true;
    i2s.end();
    rgbLedWrite(RGB_PIN, 0, 0, 40); // Azul: actualizando firmware
  });
  ArduinoOTA.begin();

  // 4. Iniciar micrófono INMP441
  i2s.setPins(I2S_SCK, I2S_WS, -1, I2S_SD);
  if (!i2s.begin(I2S_MODE_STD, 44100, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    while (1);
  }

  rgbLedWrite(RGB_PIN, 40, 0, 0); // Verde: conectado y transmitiendo audio
}

void loop() {
  ArduinoOTA.handle();

  // Si mantienes presionado el botón BOOT 3 segundos, abre el portal para cambiar Wi-Fi o IP
  if (digitalRead(BOOT_BTN) == LOW) {
    delay(3000);
    if (digitalRead(BOOT_BTN) == LOW) {
      abrirPortalConfiguracion();
    }
  }

  if (!actualizando_ota) {
    size_t bytes_read = i2s.readBytes((char*)audio_buffer, sizeof(audio_buffer));
    if (bytes_read > 0) {
      udp.beginPacket(pc_ip, puerto_udp);
      udp.write((uint8_t*)audio_buffer, bytes_read);
      udp.endPacket();
    }
  }
}
