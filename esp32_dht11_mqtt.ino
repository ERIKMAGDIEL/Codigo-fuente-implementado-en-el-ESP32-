#include <WiFi.h>          // Librería para conexión WiFi en ESP32
#include <PubSubClient.h>  // Librería para comunicación MQTT
#include "DHT.h"           // Librería para sensor DHT

// =====================================================
// CONFIGURACIÓN DEL SENSOR DHT11
// =====================================================
#define DHTPIN 4           // Pin GPIO donde está conectado el sensor
#define DHTTYPE DHT11      // Tipo de sensor (DHT11)
DHT dht(DHTPIN, DHTTYPE);  // Inicialización del objeto DHT

// =====================================================
// CONFIGURACIÓN DE RED WIFI (ULV)
// =====================================================
const char* ssid = "ULV-ESTUDIANTES";     // Nombre de la red WiFi
const char* password = "3STUDI4NT3S";     // Contraseña de la red

// =====================================================
// CONFIGURACIÓN DEL BROKER MQTT (PÚBLICO)
// =====================================================
const char* mqtt_server = "broker.hivemq.com"; // Dirección del broker
const int mqtt_port = 1883;                   // Puerto MQTT (sin cifrado)

// =====================================================
// DEFINICIÓN DE TOPICS MQTT (ÚNICOS)
// =====================================================
const char* topic_temp   = "ulv/magdiel/dht11/temp";    // Topic para temperatura
const char* topic_status = "ulv/magdiel/dht11/status";  // Topic para estado del dispositivo

// =====================================================
// OBJETOS DE CONEXIÓN
// =====================================================
WiFiClient espClient;           // Cliente WiFi
PubSubClient client(espClient); // Cliente MQTT

// =====================================================
// VARIABLES DE CONTROL
// =====================================================
unsigned long lastMsg = 0;  // Control de tiempo para envío periódico
char tempString[16];        // Buffer para convertir temperatura a string

// =====================================================
// FUNCIÓN: CONEXIÓN A WIFI
// Se encarga de conectar el ESP32 a la red especificada
// =====================================================
void setup_wifi() {
  Serial.println();
  Serial.print("Conectando a WiFi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);            // Modo estación
  WiFi.begin(ssid, password);     // Iniciar conexión

  // Esperar hasta que se conecte
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi conectado");
  Serial.print("📡 IP ESP32: ");
  Serial.println(WiFi.localIP()); // Mostrar IP asignada
}

// =====================================================
// FUNCIÓN: RECONEXIÓN MQTT
// Mantiene la conexión activa con el broker MQTT
// =====================================================
void reconnect_mqtt() {
  while (!client.connected()) {
    Serial.print("Conectando a MQTT (");
    Serial.print(mqtt_server);
    Serial.print(") ... ");

    // Crear ID único para el cliente usando la MAC del ESP32
    String clientId = "ESP32_DHT11_";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

    // Intentar conexión
    if (client.connect(clientId.c_str())) {
      Serial.println("✅ conectado");

      // Publicar estado "online" con retención
      client.publish(topic_status, "online", true);
    } else {
      Serial.print("❌ falló, rc=");
      Serial.print(client.state());
      Serial.println(" | reintentando en 2s");
      delay(2000);
    }
  }
}

// =====================================================
// FUNCIÓN SETUP
// Se ejecuta una sola vez al iniciar el sistema
// =====================================================
void setup() {
  Serial.begin(115200); // Inicializar comunicación serial
  dht.begin();          // Inicializar sensor DHT

  setup_wifi();         // Conectar a WiFi
  client.setServer(mqtt_server, mqtt_port); // Configurar broker MQTT

  Serial.println("🚀 Sistema iniciado: ESP32 + DHT11 + MQTT (HiveMQ)");
}

// =====================================================
// FUNCIÓN LOOP
// Se ejecuta continuamente
// =====================================================
void loop() {

  // Verificar conexión MQTT
  if (!client.connected()) reconnect_mqtt();
  client.loop(); // Mantener comunicación activa

  unsigned long now = millis();

  // Enviar datos cada 5 segundos
  if (now - lastMsg >= 5000) {
    lastMsg = now;

    // Leer temperatura en grados Celsius
    float temp = dht.readTemperature();

    // Validar lectura
    if (isnan(temp)) {
      Serial.println("❌ Error leyendo DHT11");
      return;
    }

    // Convertir float a string
    dtostrf(temp, 0, 2, tempString);

    // Mostrar en consola
    Serial.print("🌡️ Temperatura: ");
    Serial.print(tempString);
    Serial.print(" °C | Publicando en ");
    Serial.print(topic_temp);
    Serial.print(" ... ");

    // Publicar en MQTT
    bool ok = client.publish(topic_temp, tempString);

    // Confirmar envío
    Serial.println(ok ? "✅ enviado" : "❌ no enviado");
  }
}
