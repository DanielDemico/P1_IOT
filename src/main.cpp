#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ArduinoJson.h>

// ======================== CONFIGURAÇÕES DE REDE ========================
const char* ssid = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";

// ======================== DEFINIÇÃO DE PINOS (BASEADO NO DIAGRAMA) ========================
// Sensores DHT22 (Temperatura e Umidade)
#define DHT_PIN_A 18        // Sensor DHT22 A (Primário)
#define DHT_PIN_B 19        // Sensor DHT22 B (Reserva)
#define DHTTYPE DHT22

// Sensores de Gás MQ (Leitura Analógica)
#define GAS_PIN_A 16        // Sensor de Gás A (Primário) - Pino Analógico
#define GAS_PIN_B 17        // Sensor de Gás B (Reserva) - Pino Analógico

// Sensores LDR (Luminosidade - Leitura Analógica)
#define LDR_PIN_A 34        // Sensor LDR A (Primário)
#define LDR_PIN_B 35        // Sensor LDR B (Reserva)

// Atuadores
#define RELAY_PIN 25        // Relé para acionamento (LED/Sprinkler)

// ======================== INICIALIZAÇÃO DOS SENSORES DHT ========================
DHT dhtA(DHT_PIN_A, DHTTYPE);  // Sensor DHT primário
DHT dhtB(DHT_PIN_B, DHTTYPE);  // Sensor DHT reserva

// ======================== OBJETOS DE COMUNICAÇÃO ========================
WiFiClient espClient;
PubSubClient client(espClient);

// ======================== VARIÁVEIS DE CONTROLE ========================
unsigned long lastMsg = 0;
const unsigned long INTERVALO_ENVIO = 5000;  // Intervalo de 5 segundos entre envios

// Variáveis para armazenar última leitura válida (detecção de falha)
unsigned long lastValidReadA = 0;
unsigned long lastValidReadB = 0;
const unsigned long TIMEOUT_SENSOR = 10000;  // 10 segundos sem leitura = falha

// ======================== PESOS PARA CÁLCULO DE INCÊNDIO (MÉDIA PONDERADA) ========================
const float PESO_TEMPERATURA = 0.35;    // 35% - Fator mais crítico
const float PESO_GAS = 0.30;            // 30% - Segundo fator mais crítico
const float PESO_LUMINOSIDADE = 0.20;   // 20% - Indicador de chamas
const float PESO_UMIDADE = 0.15;        // 15% - Umidade baixa facilita incêndio

// Limiares para normalização (0-100)
const float TEMP_MIN = 0.0;      // Temperatura mínima esperada
const float TEMP_MAX = 60.0;     // Temperatura máxima esperada
const float TEMP_PERIGO = 40.0;  // Acima disso começa o perigo

const float GAS_MIN = 0.0;       // Leitura mínima do sensor de gás
const float GAS_MAX = 4095.0;    // Leitura máxima (12 bits ADC ESP32)
const float GAS_PERIGO = 2000.0; // Acima disso indica presença de gás

const float LUX_MIN = 0.0;       // Luminosidade mínima
const float LUX_MAX = 4095.0;    // Luminosidade máxima
const float LUX_PERIGO = 2500.0; // Luz intensa pode indicar chamas

const float HUM_MIN = 0.0;       // Umidade mínima
const float HUM_MAX = 100.0;     // Umidade máxima
const float HUM_SEGURA = 30.0;   // Abaixo disso o ar está muito seco

const float LIMIAR_INCENDIO = 65.0;  // Score acima de 65% indica incêndio

// ======================== FUNÇÕES DE CONEXÃO ========================

/**
 * Conecta o ESP32 à rede WiFi
 */
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando ao WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.println("WiFi conectado!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

/**
 * Callback para receber mensagens MQTT (controle remoto do relé)
 */
void callback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  
  Serial.print("Mensagem recebida no tópico [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);
   
  // Controle manual do relé via MQTT (pode ser sobrescrito pela lógica automática)
  if (String(topic) == "sinalterrasystem/esp32/led") {
    if (message == "ON") {
      digitalWrite(RELAY_PIN, HIGH);
      Serial.println("Relé LIGADO via MQTT");
    } else if (message == "OFF") {
      digitalWrite(RELAY_PIN, LOW);
      Serial.println("Relé DESLIGADO via MQTT");
    }
  }
}

/**
 * Reconecta ao broker MQTT se a conexão cair
 */
void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conexão MQTT...");
    
    // Identificador único do cliente
    if (client.connect("ESP32_Sinalterra_Client")) {
      Serial.println("Conectado ao broker MQTT!");
      client.subscribe("sinalterrasystem/esp32/led");
    } else {
      Serial.print("Falha, rc=");
      Serial.print(client.state());
      Serial.println(" tentando novamente em 5 segundos");
      delay(5000);
    }
  }
}

// ======================== FUNÇÕES DE NORMALIZAÇÃO E CÁLCULO ========================

/**
 * Normaliza um valor entre 0 e 100 baseado em min e max
 * @param valor Valor bruto a ser normalizado
 * @param minVal Valor mínimo esperado
 * @param maxVal Valor máximo esperado
 * @param inverso Se true, valores altos são "bons" (ex: umidade)
 * @return Valor normalizado entre 0-100
 */
float normalizar(float valor, float minVal, float maxVal, bool inverso = false) {
  float normalizado = ((valor - minVal) / (maxVal - minVal)) * 100.0;
  normalizado = constrain(normalizado, 0.0, 100.0);
  
  if (inverso) {
    normalizado = 100.0 - normalizado;  // Inverte a escala
  }
  
  return normalizado;
}

/**
 * Calcula o risco de incêndio usando média ponderada
 * @param temp Temperatura em Celsius
 * @param gas Valor analógico do sensor de gás (0-4095)
 * @param lux Valor analógico de luminosidade (0-4095)
 * @param hum Umidade relativa em porcentagem
 * @return Score de risco de 0-100 (acima de LIMIAR_INCENDIO indica incêndio)
 */
float calcularRiscoIncendio(float temp, float gas, float lux, float hum) {
  // Normaliza cada sensor para escala 0-100
  // Temperatura: quanto maior, mais perigoso
  float scoreTemp = normalizar(temp, TEMP_MIN, TEMP_MAX, false);
  
  // Gás: quanto maior, mais perigoso
  float scoreGas = normalizar(gas, GAS_MIN, GAS_MAX, false);
  
  // Luminosidade: quanto maior, mais perigoso (chamas)
  float scoreLux = normalizar(lux, LUX_MIN, LUX_MAX, false);
  
  // Umidade: quanto menor, mais perigoso (inverso)
  float scoreHum = normalizar(hum, HUM_MIN, HUM_MAX, true);
  
  // Calcula média ponderada
  float risco = (scoreTemp * PESO_TEMPERATURA) + 
                (scoreGas * PESO_GAS) + 
                (scoreLux * PESO_LUMINOSIDADE) + 
                (scoreHum * PESO_UMIDADE);
  
  return risco;
}

/**
 * Verifica se um sensor está funcionando corretamente
 * @param valor Valor lido do sensor
 * @param lastValid Timestamp da última leitura válida
 * @return true se o sensor está OK, false se está com falha
 */
bool sensorValido(float valor, unsigned long lastValid) {
  // Verifica se a leitura é válida (não é NaN)
  if (isnan(valor)) return false;
  
  // Verifica se não houve timeout
  if (millis() - lastValid > TIMEOUT_SENSOR) return false;
  
  return true;
}

// ======================== SETUP ========================
void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("=== Sistema de Detecção de Incêndio Sinalterra ===");
  Serial.println("Inicializando sistema...");
  
  // Configura pinos
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GAS_PIN_A, INPUT);
  pinMode(GAS_PIN_B, INPUT);
  pinMode(LDR_PIN_A, INPUT);
  pinMode(LDR_PIN_B, INPUT);
  
  digitalWrite(RELAY_PIN, LOW);  // Relé desligado inicialmente
  
  // Inicializa sensores DHT
  dhtA.begin();
  dhtB.begin();
  Serial.println("Sensores DHT22 inicializados");
  
  // Conecta ao WiFi
  setup_wifi();
  
  // Configura MQTT
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
  
  Serial.println("Sistema pronto!");
  Serial.println();
}

// ======================== LOOP PRINCIPAL ========================
void loop() {
  // Mantém conexão MQTT ativa
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
  
  unsigned long now = millis();
  
  // Envia dados a cada intervalo definido
  if (now - lastMsg > INTERVALO_ENVIO) {
    lastMsg = now;
    
    // ======================== LEITURA SENSOR A (PRIMÁRIO) ========================
    float tempA = dhtA.readTemperature();
    float humA = dhtA.readHumidity();
    float gasA = analogRead(GAS_PIN_A);  // Valor de 0 a 4095
    float luxA = analogRead(LDR_PIN_A);   // Valor de 0 a 4095
    
    // ======================== LEITURA SENSOR B (RESERVA) ========================
    float tempB = dhtB.readTemperature();
    float humB = dhtB.readHumidity();
    float gasB = analogRead(GAS_PIN_B);  // Valor de 0 a 4095
    float luxB = analogRead(LDR_PIN_B);   // Valor de 0 a 4095
    
    // ======================== VALIDAÇÃO DOS SENSORES ========================
    bool sensorAValido = !isnan(tempA) && !isnan(humA);
    bool sensorBValido = !isnan(tempB) && !isnan(humB);
    
    // Atualiza timestamps de última leitura válida
    if (sensorAValido) lastValidReadA = now;
    if (sensorBValido) lastValidReadB = now;
    
    // ======================== SELEÇÃO DE SENSOR (FAILOVER) ========================
    float tempAtual, humAtual, gasAtual, luxAtual;
    String sensorAtivo;
    
    // Verifica timeout e validade
    bool sensorAOK = sensorAValido && (now - lastValidReadA < TIMEOUT_SENSOR);
    bool sensorBOK = sensorBValido && (now - lastValidReadB < TIMEOUT_SENSOR);
    
    if (sensorAOK) {
      // Usa Sensor A (Primário)
      tempAtual = tempA;
      humAtual = humA;
      gasAtual = gasA;
      luxAtual = luxA;
      sensorAtivo = "SENSOR_A";
    } else if (sensorBOK) {
      // Failover para Sensor B (Reserva)
      tempAtual = tempB;
      humAtual = humB;
      gasAtual = gasB;
      luxAtual = luxB;
      sensorAtivo = "SENSOR_B";
      Serial.println("⚠️  ALERTA: Sensor A falhou! Usando Sensor B (Reserva)");
    } else {
      // Ambos falharam - ERRO CRÍTICO
      Serial.println("❌ ERRO CRÍTICO: Ambos os sensores falharam!");
      return;  // Não envia dados ruins
    }
    
    // ======================== CÁLCULO DE RISCO DE INCÊNDIO ========================
    float riscoIncendio = calcularRiscoIncendio(tempAtual, gasAtual, luxAtual, humAtual);
    bool hasFire = (riscoIncendio >= LIMIAR_INCENDIO);
    
    // ======================== ACIONAMENTO DO RELÉ ========================
    if (hasFire) {
      digitalWrite(RELAY_PIN, HIGH);  // Aciona relé (LED/Sprinkler)
      Serial.println("🔥 INCÊNDIO DETECTADO! Relé ACIONADO");
    } else {
      digitalWrite(RELAY_PIN, LOW);   // Desliga relé
    }
    
    // ======================== MONTAGEM DO JSON ========================
    StaticJsonDocument<512> doc;
    
    // Arrays com dados de ambos os sensores [Sensor A, Sensor B]
    JsonArray temperature = doc.createNestedArray("temperature");
    temperature.add(tempA);
    temperature.add(tempB);
    
    JsonArray humidity = doc.createNestedArray("humidity");
    humidity.add(humA);
    humidity.add(humB);
    
    JsonArray gas = doc.createNestedArray("gas");
    gas.add(gasA);
    gas.add(gasB);
    
    JsonArray luminosity = doc.createNestedArray("luminosity");
    luminosity.add(luxA);
    luminosity.add(luxB);
    
    // Informações de status
    doc["has_fire"] = hasFire;
    // doc["fire_risk_score"] = riscoIncendio;  // Score de 0-100
    // doc["active_sensor"] = sensorAtivo;       // Qual sensor está sendo usado
    
    // ======================== SERIALIZAÇÃO E ENVIO ========================
    char buffer[512];
    serializeJson(doc, buffer);
    
    // Exibe no Serial Monitor
    Serial.println("========================================");
    Serial.print("Sensor Ativo: ");
    Serial.println(sensorAtivo);
    Serial.printf("Temperatura: %.1f°C | Umidade: %.1f%%\n", tempAtual, humAtual);
    Serial.printf("Gás: %.0f | Luminosidade: %.0f\n", gasAtual, luxAtual);
    Serial.printf("Score de Risco: %.1f%% %s\n", riscoIncendio, hasFire ? "🔥 INCÊNDIO!" : "✅ Normal");
    Serial.print("JSON: ");
    Serial.println(buffer);
    Serial.println("========================================");
    Serial.println();
    
    // Publica no MQTT
    bool publicado = client.publish("p1/ESP32/sensores", buffer);
    if (!publicado) {
      Serial.println("⚠️  Falha ao publicar no MQTT");
    }
  }
}