#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* ssid = "Interneterus";
const char* password = "ultrabots3";
const char* mqtt_server = "192.168.100.200 ";

WiFiClient espClient;
PubSubClient client(espClient);

// Variáveis que no futuro virão do ATmega via Serial2
float kp = 12.0, ki = 0.5, kd = 1.2;
float t = 0.0;
unsigned long lastMsg = 0;

// Callback: dispara quando você muda o PID lá no Node-RED
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  
  Serial.print("Recebido da nuvem [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(msg);

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, msg);
  if (!error) {
    kp = doc["kp"];
    ki = doc["ki"];
    kd = doc["kd"];
    
    // AQUI NO FUTURO: Serial2.printf("SET:%.2f,%.2f,%.2f\n", kp, ki, kd);
    Serial.printf(">> Enviaria para o ATmega: SET:%.2f,%.2f,%.2f\n", kp, ki, kd);
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Conectando ao MQTT...");
    String clientId = "ESP32_Garconerus_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println(" conectado!");
      client.subscribe("ufes/erus_robo/pid_cmd");
    } else {
      Serial.print(" falha, rc=");
      Serial.print(client.state());
      Serial.println(" tentando em 2s");
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  // Serial2.begin(115200, SERIAL_8N1, 16, 17); // RX2=16, TX2=17 (usar na integração)
  
  Serial.print("Conectando no Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");
  
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();
  if (now - lastMsg > 100) { // Envia telemetria a cada 100ms (10Hz)
    lastMsg = now;
    t += 0.1;

    // --- INÍCIO DA SIMULAÇÃO (Substituir pela leitura da Serial2 depois) ---
    float angulo = 5.0 * sin(t);          // Simula inclinação da MPU6050
    float corrente = 0.5 + 0.2 * cos(t);  // Simula sensor ACS712
    float erro = 0.0 - angulo;            // Setpoint = 0 graus
    float p_term = kp * erro;
    float i_term = ki * (erro * 0.1);
    float d_term = kd * (-5.0 * cos(t));
    // --- FIM DA SIMULAÇÃO ---

    JsonDocument doc;
    doc["angulo"] = angulo;
    doc["corrente"] = corrente;
    doc["erro"] = erro;
    doc["P"] = p_term;
    doc["I"] = i_term;
    doc["D"] = d_term;
    doc["kp"] = kp;
    doc["ki"] = ki;
    doc["kd"] = kd;

    char buffer[256];
    serializeJson(doc, buffer);
    client.publish("ufes/erus_robo/telemetria", buffer);
  }
}