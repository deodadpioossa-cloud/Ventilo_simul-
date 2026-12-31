#include <Arduino.h>

#ifdef ESP8266
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
ESP8266WebServer server(80);
#elif defined(ESP32)
#include <WebServer.h>
#include <WiFi.h>
WebServer server(80);
#else
#error                                                                         \
    "Plateforme non supportee : utilisez esp12e (ESP8266) ou esp32dev (ESP32)"
#endif

#include "web_ui.h"

const int V1 = 2;
const int V2 = 14;
const int V3 = 12;

const int relais[] = {V1, V2, V3};

#ifdef ESP8266
const char *AP_SSID = "Ventilo-Connecté";
const char *AP_PASS = "";
// Relais réel : actif à l'état BAS (LOW = ON, HIGH = OFF)
const uint8_t RELAY_ON = LOW;
const uint8_t RELAY_OFF = HIGH;
#elif defined(ESP32)
// Réseau Wi-Fi virtuel de Wokwi (nécessaire pour wokwigw / localhost:8180)
const char *SIM_SSID = "Wokwi-GUEST";
const char *SIM_PASS = "";
// Module relais Wokwi (wokwi-relay-module) : actif à l'état HAUT (HIGH = ON, LOW = OFF)
const uint8_t RELAY_ON = HIGH;
const uint8_t RELAY_OFF = LOW;
#endif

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
    delay(30); // Temps mort pour éviter le chevauchement de deux enroulements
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

void setup() {
  allRelaysOff();
  for (int pin : relais) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, RELAY_OFF); // Garantie état repos dès le boot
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

#elif defined(ESP32)
  Serial.println("\n--- Demarrage Simulation Ventilateur ESP32 (Wokwi) ---");

  WiFi.mode(WIFI_STA);
  WiFi.begin(SIM_SSID, SIM_PASS, 6);
  Serial.print("Connexion a Wokwi-GUEST");
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nConnecte !");
  Serial.print("Adresse IP simulee : ");
  Serial.println(WiFi.localIP());
  Serial.println("Interface accessible sur votre PC via http://localhost:8180");
  Serial.println("Commandes Serie disponibles : tapez 0, 1, 2 ou 3 pour changer la vitesse");
#endif

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/speed", HTTP_ANY, handleSetSpeed);
  server.onNotFound(handleRoot);

  server.begin();
}

void loop() {
#ifdef ESP32
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    if (c >= '0' && c <= '3') {
      applySpeed(c - '0');
    } else if (c != '\r' && c != '\n') {
      Serial.printf("Commande Serie invalide '%c' (tapez 0..3)\n", c);
    }
  }
#endif
  server.handleClient();
}