/*
  ESP32 DHT22 MQTT Publisher
  
  This sketch reads temperature and humidity data from a DHT22 sensor,
  connects to a Wi-Fi network, and publishes the data to an MQTT broker.

  Required Libraries:
  - DHT sensor library by Adafruit
  - Adafruit Unified Sensor
  - PubSubClient by Nick O'Leary
*/

// --- Include necessary libraries ---
#include <WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>

// --- Wi-Fi Configuration ---
// Replace with your network credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- MQTT Broker Configuration ---
// Replace with your MQTT broker's IP address or domain name
const char* mqtt_server = "YOUR_MQTT_BROKER_IP"; 
const int mqtt_port = 1883;
// Topic to publish the telemetry data to
const char* mqtt_topic = "home/living_room/telemetry";
// Unique client ID for this device
const char* mqtt_client_id = "esp32-livingroom-sensor"; 

// --- Sensor Configuration ---
#define DHTPIN 4       // The GPIO pin connected to the DHT22 data pin
#define DHTTYPE DHT22  // Define the sensor type as DHT22

// --- Global Objects ---
WiFiClient espClient;
PubSubClient client(espClient);
DHT dht(DHTPIN, DHTTYPE);

// --- Function to connect to Wi-Fi ---
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// --- Function to reconnect to MQTT broker ---
void reconnect_mqtt() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect(mqtt_client_id)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}

// --- Setup function (runs once at startup) ---
void setup() {
  Serial.begin(115200); // Start serial communication for debugging
  
  dht.begin(); // Initialize the DHT sensor
  
  setup_wifi(); // Connect to the Wi-Fi network
  
  client.setServer(mqtt_server, mqtt_port); // Configure the MQTT client
}

// --- Main loop function (runs repeatedly) ---
void loop() {
  // Ensure the client is connected to the MQTT broker
  if (!client.connected()) {
    reconnect_mqtt();
  }
  client.loop(); // Required for the MQTT client to process messages

  // Wait 30 seconds before the next reading
  delay(30000); 

  // Read humidity and temperature from the sensor
  float humidity = dht.readHumidity();
  // Read temperature as Celsius (the default)
  float temperature = dht.readTemperature();

  // Check if any reads failed and exit early (to try again).
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
  
  // Create a JSON payload
  char json_buffer[100];
  snprintf(json_buffer, sizeof(json_buffer), "{\"temperature\":%.1f, \"humidity\":%.1f}", temperature, humidity);

  // Print the data to the Serial Monitor for debugging
  Serial.print("Publishing message: ");
  Serial.println(json_buffer);

  // Publish the JSON payload to the MQTT topic
  client.publish(mqtt_topic, json_buffer);
}
