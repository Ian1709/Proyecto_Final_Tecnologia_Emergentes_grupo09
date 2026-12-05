#include <Arduino.h>
#include <DHTesp.h>
#include <PubSubClient.h>
#include <WiFi.h>

// Wokwi's virtual Wi-Fi network does not require a password.
constexpr char WIFI_SSID[] = "Wokwi-GUEST";
constexpr char WIFI_PASSWORD[] = "";

// Public test broker. Use only for classroom demonstrations; messages are public.
constexpr char MQTT_HOST[] = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;
constexpr char MQTT_TOPIC[] = "grupo09/estacion-temperatura-humedad";

constexpr uint8_t DHT_PIN = 15;
constexpr float LOWER_TEMP_THRESHOLD_C = 18.0;
constexpr float UPPER_TEMP_THRESHOLD_C = 30.0;
constexpr unsigned long SAMPLE_INTERVAL_MS = 5000;
constexpr unsigned long PUBLISH_INTERVAL_MS = 15000;

DHTesp dht;
WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long lastSampleAt = 0;
unsigned long lastPublishAt = 0;
float latestTemperature = NAN;
float latestHumidity = NAN;
bool hasValidReading = false;

const char *temperatureState(float temperatureC) {
  if (temperatureC < LOWER_TEMP_THRESHOLD_C || temperatureC > UPPER_TEMP_THRESHOLD_C) {
    return "ALERTA";
  }
  return "NORMAL";
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.printf("Conectando a Wi-Fi %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD, 6); // Canal 6 de la red virtual de Wokwi.
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print('.');
  }
  Serial.printf("\nWi-Fi conectado. IP: %s\n", WiFi.localIP().toString().c_str());
}

void connectMqtt() {
  while (!mqtt.connected()) {
    connectWiFi();
    Serial.printf("Conectando a MQTT %s:%u...\n", MQTT_HOST, MQTT_PORT);
    const String clientId = "grupo09-esp32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("MQTT conectado.");
    } else {
      Serial.printf("Error MQTT (estado %d). Reintento en 3 s.\n", mqtt.state());
      delay(3000);
    }
  }
}

void sampleSensor() {
  const TempAndHumidity reading = dht.getTempAndHumidity();
  if (isnan(reading.temperature) || isnan(reading.humidity)) {
    hasValidReading = false;
    Serial.printf("Error al leer DHT22: %s\n", dht.getStatusString());
    return;
  }

  latestTemperature = reading.temperature;
  latestHumidity = reading.humidity;
  hasValidReading = true;
  Serial.printf("Temperatura: %.1f C | Humedad: %.1f %% | Estado: %s\n",
                latestTemperature, latestHumidity, temperatureState(latestTemperature));
}

void publishReading() {
  if (!hasValidReading) {
    Serial.println("Publicacion omitida: no hay una lectura valida del DHT22.");
    return;
  }

  char payload[160];
  snprintf(payload, sizeof(payload),
           "{\"temperatura_c\":%.1f,\"humedad_pct\":%.1f,\"estado\":\"%s\",\"umbral_min_c\":%.1f,\"umbral_max_c\":%.1f}",
           latestTemperature, latestHumidity, temperatureState(latestTemperature),
           LOWER_TEMP_THRESHOLD_C, UPPER_TEMP_THRESHOLD_C);

  if (mqtt.publish(MQTT_TOPIC, payload)) {
    Serial.printf("MQTT enviado | topico: %s | mensaje: %s\n", MQTT_TOPIC, payload);
  } else {
    Serial.printf("No se pudo publicar en %s.\n", MQTT_TOPIC);
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\nEstacion virtual de temperatura y humedad - Grupo 9");
  Serial.printf("Rango NORMAL: %.1f a %.1f C\n", LOWER_TEMP_THRESHOLD_C, UPPER_TEMP_THRESHOLD_C);

  dht.setup(DHT_PIN, DHTesp::DHT22);
  delay(2000); // Tiempo de estabilizacion del sensor antes de la primera muestra.
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(256);
  connectWiFi();
  connectMqtt();
  lastSampleAt = millis() - SAMPLE_INTERVAL_MS;
  lastPublishAt = millis();
}

void loop() {
  if (!mqtt.connected()) connectMqtt();
  mqtt.loop();

  const unsigned long now = millis();
  if (now - lastSampleAt >= SAMPLE_INTERVAL_MS) {
    lastSampleAt = now;
    sampleSensor();
  }
  if (now - lastPublishAt >= PUBLISH_INTERVAL_MS) {
    lastPublishAt = now;
    publishReading();
  }
}
