#include <StreamDebugger.h>
#include "A76XX.h"
#include <HardwareSerial.h>

#define DEBUG_AT false

#if DEBUG_AT
    StreamDebugger SerialAT(Serial1, Serial);
#else
    #define SerialAT Serial1
#endif

#define PIN_TX  13
#define PIN_RX  12
#define PWRKEY  14

const char* APN           = "internet.ideasclaro";
const char* MQTT_HOST     = "148.113.225.209";
const int   MQTT_PORT     = 8883;
const char* MQTT_USER     = "gprs-devices";
const char* MQTT_PASS     = "Cengicana2024Gprs!";
const char* CLIENT_ID     = "cengicana-nivel-01";
const char* MQTT_TOPIC    = "gprs/device/cengicana-nivel-01/event/up";
const char* CA_CERTNAME   = "cengicana.pem";

#define INTERVALO_MS      900000UL
#define KEEPALIVE_MS       60000UL

HardwareSerial RS485(2);
byte query[] = {0x01, 0x03, 0x00, 0x04, 0x00, 0x01, 0xC5, 0xCB};

A76XX modem(SerialAT);
A76XXMQTTClient mqtt(modem, CLIENT_ID, true);

unsigned long ultimaLectura = 0;
unsigned long ultimoKeepalive = 0;

float leerNivel() {
  while (RS485.available()) RS485.read();
  RS485.write(query, sizeof(query));
  RS485.flush();
  unsigned long t = millis();
  while (RS485.available() < 7 && millis() - t < 500);
  if (RS485.available() >= 7) {
    byte resp[7];
    RS485.readBytes(resp, 7);
    if (resp[0] == 0x01 && resp[1] == 0x03 && resp[2] == 0x02) {
      int16_t raw = (resp[3] << 8) | resp[4];
      return raw / 10.0;
    }
  }
  return -1.0;
}

void encenderModem() {
  Serial.println("Encendiendo A7672G...");
  pinMode(PWRKEY, OUTPUT);
  digitalWrite(PWRKEY, HIGH);
  delay(100);
  digitalWrite(PWRKEY, LOW);
  delay(1500);
  digitalWrite(PWRKEY, HIGH);
  Serial.println("Esperando arranque (30s)...");
  delay(30000);
}

bool conectarRed() {
  Serial.print("Iniciando modem... ");
  if (modem.init() == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Esperando red... ");
  if (modem.waitForRegistration(120000L) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Conectando GPRS... ");
  if (modem.GPRSConnect(APN) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");
  delay(3000);
  return true;
}

bool conectarMQTT() {
  Serial.print("Configurando certificado... ");
  if (mqtt.setCaCert(CA_CERTNAME) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Iniciando cliente MQTT... ");
  if (mqtt.begin() == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");

  Serial.print("Conectando al broker... ");
  if (mqtt.connect(MQTT_HOST, MQTT_PORT, true, 60,
                   MQTT_USER, MQTT_PASS, NULL, NULL, 0) == false) {
    Serial.println("ERROR");
    return false;
  }
  Serial.println("OK");
  return true;
}

bool publicarNivel(float nivel) {
  String payload = "{\"device_id\":\"" + String(CLIENT_ID) +
                   "\",\"nivel_cm\":" + String(nivel, 1) + "}";

  if (mqtt.publish(MQTT_TOPIC, payload.c_str(), 0, 60) == false) {
    Serial.println("Error publicando");
    return false;
  }
  Serial.printf("Publicado: %s\n", payload.c_str());
  return true;
}

void setup() {
  Serial.begin(115200);
  RS485.begin(9600, SERIAL_8N1, 16, 17);
  Serial1.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);
  delay(1000);

  encenderModem();

  if (!conectarRed()) {
    Serial.println("Error de red — reiniciando en 30s");
    delay(30000);
    ESP.restart();
  }

  if (!conectarMQTT()) {
    Serial.println("Error MQTT — reiniciando en 30s");
    delay(30000);
    ESP.restart();
  }

  Serial.println("=== Sistema listo ===");
  ultimaLectura = millis() - INTERVALO_MS;
}

void loop() {
  unsigned long ahora = millis();

  // ── Verificar conexión MQTT cada minuto ──
  if (ahora - ultimoKeepalive >= KEEPALIVE_MS) {
    ultimoKeepalive = ahora;

    if (!mqtt.isConnected()) {
      Serial.println("MQTT desconectado — reconectando...");

      if (!conectarMQTT()) {
        Serial.println("Reconectando red completa...");
        delay(2000);
        if (!conectarRed() || !conectarMQTT()) {
          Serial.println("Error total — reiniciando...");
          delay(5000);
          ESP.restart();
        }
      }
      Serial.println("Reconectado OK");
    }
  }

  // ── Lectura y publicación cada 15 minutos ──
  if (ahora - ultimaLectura >= INTERVALO_MS) {
    ultimaLectura = ahora;

    Serial.println("\n--- Ciclo de lectura ---");
    float nivel = leerNivel();

    if (nivel >= 0) {
      Serial.printf("Nivel: %.1f cm\n", nivel);
      publicarNivel(nivel);
    } else {
      Serial.println("Error leyendo sensor");
    }
  }

  delay(1000);
}