/*
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* ssid = "Interneterus";
const char* password = "ultrabots3";
const char* mqtt_server = "192.168.100.200";

WiFiClient espClient;
PubSubClient client(espClient);

// Pinos UART2 do ESP32 para falar com o ATmega
#define RXD2 16
#define TXD2 17

// Callback: recebe novos ganhos do Node-RED e envia para o ATmega
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, msg);
  if (!error) {
    float kp = doc["kp"];
    float ki = doc["ki"];
    float kd = doc["kd"];

    // Envia comando real para o ATmega via Serial2
    Serial2.printf("SET:%.2f,%.2f,%.2f\n", kp, ki, kd);
    Serial.printf(">> Enviado para o ATmega: SET:%.2f,%.2f,%.2f\n", kp, ki, kd);
  }
}

void reconnect() {
  while (!client.connected()) {
    String clientId = "ESP32_Garconerus_" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      client.subscribe("ufes/erus_robo/pid_cmd");
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2); // Comunicação com ATmega

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // Verifica se chegou uma linha completa do ATmega
  if (Serial2.available()) {
    String linha = Serial2.readStringUntil('\n');
    linha.trim();

    float angulo, corrente, erro, p_term, i_term, d_term, kp, ki, kd;
    int sensor_digital;

    // Faz o parse da string CSV enviada pelo ATmega
    int lidos = sscanf(linha.c_str(), "%f,%f,%d,%f,%f,%f,%f,%f,%f,%f",
                       &angulo, &corrente, &sensor_digital,
                       &erro, &p_term, &i_term, &d_term,
                       &kp, &ki, &kd);

    if (lidos == 10) {
      JsonDocument doc;
      doc["angulo"] = angulo;
      doc["corrente"] = corrente;
      doc["digital"] = sensor_digital;
      doc["erro"] = erro;
      doc["P"] = p_term;
      doc["I"] = i_term;
      doc["D"] = d_term;
      doc["kp"] = kp;
      doc["ki"] = ki;
      doc["kd"] = kd;

      char buffer[300];
      serializeJson(doc, buffer);
      client.publish("ufes/erus_robo/telemetria", buffer);
    }
  }
}