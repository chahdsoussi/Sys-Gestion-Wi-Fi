#include <WiFi.h>
#include <PubSubClient.h>
#include <WebServer.h>
#include "FS.h"
#include "SPIFFS.h"
#include "interface.h" // Web interface

// Default MQTT settings
const char* mqtt_server = "172.20.10.2";
const int mqtt_port = 1883;
const char* mqtt_topic = "esp32/message";

WiFiClient espClient;
PubSubClient mqttClient(espClient);
WebServer server(80);

// Mode switch pin
#define MODE_PIN 4  
bool isAPMode = false;

// Cette fonction écrit une chaîne de caractères (data) dans un fichier situé à l’emplacement path 
//dans le système de fichiers SPIFFS (Stockage persistant sur ESP32).
void writeFile(const char* path, const String& data) {
  File file = SPIFFS.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  file.print(data);
  file.close();
}

// Cette fonction lit et retourne le contenu d’un fichier situé à path dans SPIFFS
String readFile(const char* path) {
  File file = SPIFFS.open(path, FILE_READ);
  if (!file) {
    Serial.println("Failed to open file for reading");
    return "";
  }
  String data = file.readString();
  data.trim(); // Remove any accidental spaces
  file.close();
  return data;
}

// Function to start Access Point mode
void startAccessPoint() {
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  WiFi.softAP("ESP32_AP", "12345678");

  Serial.println("Access Point mode activated");
  Serial.print("AP IP Address: ");
  Serial.println(WiFi.softAPIP());

  isAPMode = true;
}

// Function to connect to Wi-Fi
void setupWiFi(const String& ssid, const String& password) {
  Serial.print("Connecting to Wi-Fi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  unsigned long startAttemptTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect to Wi-Fi. Switching to Access Point mode...");
    startAccessPoint();
  }
}

//Gère les requêtes HTTP sur la racine ("/") en envoyant l’interface web définie dans interface.h
void handleRoot() {
  server.send(200, "text/html", webpage);//pour envoyer une réponse HTTP avec le contenu HTML stocké dans webpage.

}

// Permet à un client HTTP d'envoyer un message via MQTT en accédant à "/send" via une requête POST.
void handleSendMessage() {
  if (server.hasArg("message")) {
    String message = server.arg("message");
    if (mqttClient.connected()) {
      mqttClient.publish(mqtt_topic, message.c_str());
      Serial.println("MQTT message sent: " + message);
      server.send(200, "text/plain", "Message sent: " + message);
    } else {
      Serial.println("MQTT not connected");
      server.send(500, "text/plain", "MQTT error");//Si MQTT n’est pas connecté, renvoie une erreur HTTP 500.
    }
  } else {
    server.send(400, "text/plain", "Message required");//Si aucun message n'est fourni, renvoie une erreur HTTP 400.
  }
}

// Met à jour les identifiants Wi-Fi via une requête HTTP POST à "/updateWiFi".
void handleUpdateWiFi() {
  if (server.hasArg("ssid") && server.hasArg("password")) {
    String ssid = server.arg("ssid");
    String password = server.arg("password");

    Serial.println("New Wi-Fi credentials received: " + ssid);

    writeFile("/ssid.txt", ssid);
    writeFile("/password.txt", password);

    Serial.println("Wi-Fi credentials saved. Restarting...");
    delay(2000);
    ESP.restart();
  } else {
    server.send(400, "text/plain", "SSID and password required");
  }
}
//Initialise l’ESP32, configure le Wi-Fi et démarre le serveur web.
void setup() {
  Serial.begin(115200);//Démarre la communication série
  pinMode(MODE_PIN, INPUT_PULLDOWN);//Configure le bouton mode.

  if (!SPIFFS.begin(true)) {
    Serial.println("Failed to mount SPIFFS");
    ESP.restart();
  }

  delay(100); // Small delay to ensure proper pin read
  int modeState = digitalRead(MODE_PIN);
  
  if (modeState == HIGH) { 
    // If Pin 4 is connected to 3.3V, start in Access Point mode permanently
    Serial.println("Pin 4 HIGH detected. Enabling Access Point mode...");
    startAccessPoint();
  } else { 
    // If Pin 4 is connected to GND, connect to the last stored Wi-Fi
    Serial.println("Pin 4 LOW detected. Trying to connect to stored Wi-Fi...");
    String storedSSID = readFile("/ssid.txt");
    String storedPassword = readFile("/password.txt");

    Serial.println("Stored SSID: " + storedSSID);
    Serial.println("Stored Password: " + storedPassword);

    if (storedSSID.length() > 0 && storedPassword.length() > 0) {
      Serial.println("Connecting to stored Wi-Fi credentials...");
      setupWiFi(storedSSID, storedPassword);
    } else {
      Serial.println("No stored credentials found. Starting AP mode...");
      startAccessPoint();
    }
  }

  server.on("/", handleRoot);
  server.on("/send", HTTP_POST, handleSendMessage);
  server.on("/updateWiFi", HTTP_POST, handleUpdateWiFi);
  server.begin();

  mqttClient.setServer(mqtt_server, mqtt_port);

  Serial.println("Setup complete");
}
//Gère les événements du serveur web et du client MQTT.
void loop() {
  if (!isAPMode) { 
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("Wi-Fi lost! Switching to AP mode...");
      startAccessPoint();
    }

    if (!mqttClient.connected()) {
      mqttClient.connect("ESP32Client");
    }
    
    mqttClient.loop();//our traiter les messages MQTT.
  }

  server.handleClient();//pour traiter les requêtes HTTP.
}
