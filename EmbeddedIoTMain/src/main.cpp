#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --- Configuration ---
const char* ssid = "Kuria";
const char* password = "wanyenji1990";

// --- MQTT Broker Settings (Using HiveMQ Public Broker) ---
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;
const char* telemetry_topic = "farmguard/team03/telemetry";
const char* command_topic = "farmguard/team03/command/pump";

// --- Device Identity ---
const String DEVICE_ID = "FG-AIOT-TEAM03";
const String FIRMWARE_VERSION = "1.0.0";
const String LOCATION = "JKUAT-demo-farm";

// --- Global Objects ---
WiFiClient espClient;
PubSubClient client(espClient);

// --- Non-Blocking Timing Variables ---
unsigned long previousWiFiMillis = 0;
const long wifiCheckInterval = 10000;

unsigned long previousTelemetryMillis = 0;
const long telemetryInterval = 10000; // Publish every 10 seconds

unsigned long previousSensorMillis = 0;
const long sensorInterval = 2000; // Update sensors every 2 seconds

unsigned long pumpTurnedOnAt = 0;
int pumpDuration = 5; // Default to 5 seconds

// --- Simulated Sensor Variables ---
float simTemperature = 25.0;
float simHumidity = 60.0;
int simSoilMoisture = 50;
bool pumpStatus = false;

// --- Edge Intelligence State ---
String currentEdgeState = "NORMAL";

// Function Declarations
void connectToWiFi();
void reconnectMQTT();
void simulateSensorData();
void publishTelemetry();
void printBootLog();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void runEdgeIntelligence();

void setup() {
  Serial.begin(115200);
  
  // Give Windows/Mac 5 full seconds to recognize the USB port after reboot
  delay(5000); 
  
  printBootLog();
  connectToWiFi();
  
  // Setup MQTT
  client.setBufferSize(512);
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(mqttCallback);
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Maintain WiFi Connection
  if ((WiFi.status() != WL_CONNECTED) && (currentMillis - previousWiFiMillis >= wifiCheckInterval)) {
    Serial.println("[NETWORK] WiFi dropped. Reconnecting...");
    WiFi.disconnect();
    WiFi.reconnect();
    previousWiFiMillis = currentMillis;
  }

  // 2. Maintain MQTT Connection
  if (WiFi.status() == WL_CONNECTED && !client.connected()) {
    reconnectMQTT();
  }
  client.loop(); // Crucial: Keeps MQTT connection alive and checks for messages

  // 3. Simulate Sensors Locally
  if (currentMillis - previousSensorMillis >= sensorInterval) {
    previousSensorMillis = currentMillis;
    simulateSensorData();
    runEdgeIntelligence(); // Update edge state based on new sensor data
  }

  // 4. Publish Telemetry Every 10 Seconds
  if (currentMillis - previousTelemetryMillis >= telemetryInterval) {
    previousTelemetryMillis = currentMillis;
    if (client.connected()) {
      publishTelemetry();
    }
  }

  // 5. Actuator Safety Timeout
  if (pumpStatus && (currentMillis - pumpTurnedOnAt >= (pumpDuration * 1000))) {
    pumpStatus = false;
    Serial.println("\n[ACTUATOR] *** SAFETY TIMEOUT REACHED. PUMP TURNED OFF. ***\n");
  }
}

// --- Network & MQTT Functions ---

void connectToWiFi() {
  Serial.print("[NETWORK] Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[NETWORK] Connected successfully!");
  }
}

void reconnectMQTT() {
  // Attempt to connect
  Serial.print("[MQTT] Attempting MQTT connection...");
  // Create a random client ID
  String clientId = "FG-AIOTClient-";
  clientId += String(random(0xffff), HEX);
  
  if (client.connect(clientId.c_str())) {
    Serial.println("connected");
    // Once connected, publish an announcement and subscribe to commands
    client.subscribe(command_topic);
  } else {
    Serial.print("failed, rc=");
    Serial.print(client.state());
    Serial.println(" try again in next loop");
  }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  Serial.print("[MQTT] Message arrived on topic: ");
  Serial.println(topic);

  // Convert payload to String
  String message;
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  // Handle Pump Command
  if (String(topic) == command_topic) {
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, message);
    
    if (!error && doc["command"] == "PUMP_ON") {
      pumpStatus = true;
      
      // Use the duration from the JSON, or default to 5
      if (doc.containsKey("duration_seconds")) {
        pumpDuration = doc["duration_seconds"];
      }
      
      pumpTurnedOnAt = millis();
      Serial.println("\n[ACTUATOR] *** PUMP TURNED ON REMOTELY ***");
      Serial.print("[ACTUATOR] Will run for ");
      Serial.print(pumpDuration);
      Serial.println(" seconds.\n");
    }
  }
}

// --- Data Functions ---

void simulateSensorData() {
  simTemperature += random(-10, 11) / 10.0; 
  simHumidity += random(-20, 21) / 10.0;    
  simSoilMoisture += random(-3, 4);         
  
  simTemperature = constrain(simTemperature, 15.0, 40.0);
  simHumidity = constrain(simHumidity, 30.0, 90.0);
  simSoilMoisture = constrain(simSoilMoisture, 0, 100);
}

void publishTelemetry() {
  // Create JSON document matching Appendix A Schema
  StaticJsonDocument<512> doc;
  
  doc["device_id"] = DEVICE_ID;
  doc["schema_version"] = "1.0";
  doc["temperature_c"] = serialized(String(simTemperature, 1)); // 1 decimal place
  doc["humidity_percent"] = serialized(String(simHumidity, 1));
  doc["soil_moisture_percent"] = simSoilMoisture;
  doc["light_lux"] = random(300, 800); // Mocking light
  doc["water_level_percent"] = 75;     // Mocking water level
  doc["pump_status"] = pumpStatus ? "ON" : "OFF";
  doc["edge_state"] = currentEdgeState;
  doc["firmware_version"] = FIRMWARE_VERSION;
  doc["battery_voltage"] = 4.1;

  // Serialize JSON to a string
  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer);

  // Publish to topic
  Serial.print("[TELEMETRY] Publishing to ");
  Serial.println(telemetry_topic);
  Serial.println(jsonBuffer);
  
  client.publish(telemetry_topic, jsonBuffer);
  if (client.publish(telemetry_topic, jsonBuffer)) {
    Serial.print("[TELEMETRY] Successfully published to ");
    Serial.println(telemetry_topic);
    Serial.println(jsonBuffer);
  } else {
    Serial.println("[ERROR] Failed to publish! Check MQTT connection.");
    Serial.print("MQTT State: ");
    Serial.println(client.state()); 
  }
}

void printBootLog() {
  Serial.println("\n====================================");
  Serial.println("   FarmGuard-AIoT Boot Sequence     ");
  Serial.println("====================================");
}

void runEdgeIntelligence() {
  // Rule 1: Heat Stress (High Temp + Low Humidity)
  if (simTemperature > 32.0 && simHumidity < 40.0) {
    currentEdgeState = "HEAT_STRESS_RISK";
  } 
  // Rule 2: Drought Risk (Critically low soil moisture)
  else if (simSoilMoisture < 30) {
    currentEdgeState = "DROUGHT_RISK";
  } 
  // Rule 3: Waterlogging / Flood Risk (Too much soil moisture)
  else if (simSoilMoisture > 85) {
    currentEdgeState = "FLOOD_RISK";
  } 
  // Default: Everything is fine
  else {
    currentEdgeState = "NORMAL";
  }

  // Print state changes to the serial monitor for debugging
  static String previousState = "";
  if (currentEdgeState != previousState) {
    Serial.print("\n[EDGE AI] State Transition: ");
    Serial.print(previousState);
    Serial.print(" -> ");
    Serial.println(currentEdgeState);
    Serial.println();
    previousState = currentEdgeState;
  }
}