#include <Arduino.h>

#if !defined(ESP8266) && !defined(ESP32)
#error                                                                         \
    "Plateforme non supportee : utilisez esp12e (ESP8266) ou esp32dev (ESP32)"
#endif

#ifdef ESP8266
#include "web_ui.h"
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>

ESP8266WebServer server(80);
const char *AP_SSID = "Ventilo-Connecté";
const char *AP_PASS = "";

const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

#elif defined(ESP32)
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;
#endif

const int V1 = 2;
const int V2 = 14;
const int V3 = 12;

const int relais[] = {V1, V2, V3};
int currentSpeed = 0;

void allRelaysOff() {
  for (int pin : relais) {
    digitalWrite(pin, RELAY_OFF);
  }
}

bool applySpeed(int speed) {
  if (speed < 0 || speed > 3) {
    return false;
  }

  allRelaysOff();

  if (speed > 0) {
    delay(30);
    const int pin = relais[speed - 1];
    digitalWrite(pin, RELAY_ON);

    Serial.printf("Vitesse %d active -> Relais V%d (GPIO %d) = ON (%s)\n",
                  speed, speed, pin, RELAY_ON == HIGH ? "HIGH" : "LOW");
  } else {
    Serial.printf("Arret (0) -> Tous les relais coupes (%s)\n",
                  RELAY_OFF == HIGH ? "HIGH" : "LOW");
  }

  currentSpeed = speed;
  return true;
}

#ifdef ESP8266
void sendSpeedJson() {
  String json = "{\"speed\":" + String(currentSpeed) + "}";
  server.send(200, "application/json", json);
}

void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void handleStatus() { sendSpeedJson(); }

void handleSetSpeed() {
  if (!server.hasArg("v")) {
    server.send(400, "application/json",
                "{\"error\":\"Parametre v manquant\"}");
    return;
  }

  String raw = server.arg("v");
  if (raw.length() != 1 || raw[0] < '0' || raw[0] > '3') {
    server.send(400, "application/json",
                "{\"error\":\"Vitesse invalide (0..3)\"}");
    return;
  }

  int speed = raw[0] - '0';
  applySpeed(speed);
  sendSpeedJson();
}
#endif

void setup() {
  allRelaysOff();
  for (int pin : relais) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, RELAY_OFF);
  }

  Serial.begin(115200);
  delay(200);

#ifdef ESP8266
  Serial.println("\n--- Demarrage Controle Ventilateur ESP8266 (SoftAP) ---");

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                    IPAddress(255, 255, 255, 0));

  bool apOk = (strlen(AP_PASS) >= 8) ? WiFi.softAP(AP_SSID, AP_PASS)
                                     : WiFi.softAP(AP_SSID);

  Serial.printf("Point d'acces %s : %s\n", AP_SSID, apOk ? "OK" : "ECHEC");
  Serial.print("Adresse IP : ");
  Serial.println(WiFi.softAPIP());
  Serial.println("Serveur HTTP pret sur http://192.168.4.1");

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/speed", HTTP_ANY, handleSetSpeed);
  server.onNotFound(handleRoot);

  server.begin();

#elif defined(ESP32)
  Serial.println("\n--- Demarrage Simulation Ventilateur ESP32 (Wokwi) ---");
  Serial.println("Commandes Serie disponibles : tapez 0, 1, 2 ou 3 pour "
                 "changer la vitesse");
#endif
}

void loop() {
#ifdef ESP8266
  server.handleClient();

#elif defined(ESP32)
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c >= '0' && c <= '3') {
      applySpeed(c - '0');
    } else if (c != '\r' && c != '\n') {
      Serial.printf("Commande Serie invalide '%c' (tapez 0..3)\n", c);
    }
  }
#endif
}
