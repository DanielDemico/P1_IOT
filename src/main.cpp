#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// --- Declaração de Variáveis Globais ---
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";

WiFiClient espClient;
PubSubClient client(espClient);

const int ledPin = 4;

// --- Protótipos de Função (Exigência do C++) ---
void setup_wifi();
void callback(char* topic, byte* payload, unsigned int length);
void reconnect();

// --- Implementação das Funções ---
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando na rede: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  // Escutando no tópico exclusivo
  Serial.println("Mensagem recebida no tópico: " + String(topic) + " -> " + message);
  if (String(topic) == "p1/esp32/led") {
    if (message == "ON") digitalWrite(ledPin, HIGH);
    else if (message == "OFF") digitalWrite(ledPin, LOW);
  }
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("ESP32_Wokwi_Client_9988")) {
      client.subscribe("p1/esp32/led");
    } else {
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200); 
  Serial.println("\n--- Iniciando ESP32 ---");
  
  pinMode(ledPin, OUTPUT);
  setup_wifi();
  
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  
  Serial.println("Setup concluido. Iniciando MQTT...");
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();
}