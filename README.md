# FarmGuard-AIoT

**A Secure, Cyber-Physical Agricultural Microclimate Monitoring & Intelligent Actuation System.**

FarmGuard-AIoT is an edge-intelligent IoT architecture designed to bridge the visibility gap in agricultural microclimates and irrigation management. By leveraging a simulated ESP32 running a highly deterministic, cooperative non-blocking scheduler, the system maintains continuous environmental monitoring, local anomaly detection, and hardware-level safety constraints to ensure operational resilience even during network volatility.

---

## Key Features

* **Edge Intelligence:** Evaluates raw telemetry locally (e.g., `HEAT_STRESS_RISK`, `DROUGHT_RISK`) without relying on cloud computation, enabling autonomous edge decision-making.
* **Fault Tolerance & Safe Fallback:** Internal fault injection monitoring catches impossible sensor readings (e.g., `-999`) and immediately triggers a `SENSOR_FAULT` state, automatically disabling physical actuators to prevent catastrophic over-irrigation.
* **Hardware Safety Overrides:** Remote actuation (Pump ON) is strictly bound by a local 5-second firmware timeout. Even in the event of total network failure, the edge device safely halts actuation.
* **Non-Blocking Architecture:** Built on a cooperative `millis()` scheduler, completely decoupling sensor reads, intelligence evaluation, and network (MQTT) polling to prevent system blocking.
* **Real-time Telemetry:** Broadcasts structured JSON payloads to an MQTT Broker (HiveMQ) for downstream consumption by Telegraf, InfluxDB, and Grafana.

---

## System Architecture

### 1. Edge Node (Firmware)
* **Microcontroller:** Seeed Studio XIAO ESP32S3
* **Framework:** C++ / PlatformIO
* **Sensors (Simulated):** DHT22 (Temp/Humidity), Analog Soil Moisture, HC-SR04 (Water Level), LDR (Light Intensity)
* **Actuators:** 5V Relay Module (Water Pump)

### 2. Cloud & Visualization Pipeline
* **Broker:** HiveMQ Public Broker (`broker.hivemq.com:1883`)
* **Middleware:** Telegraf
* **Time-Series Database:** InfluxDB v2
* **Dashboard:** Grafana

---

## Repository Structure

```text
FarmGuard-AIoT/
├── EmbeddedIoTMain/          # Core ESP32-S3 Firmware (PlatformIO Project)
│   ├── src/
│   │   └── main.cpp          # Main application logic, sensor simulation, and edge AI
│   ├── include/
│   │   ├── secrets_template.h # Template for WiFi and MQTT credentials
│   │   └── README.md
│   └── platformio.ini        # PlatformIO configuration and library dependencies
├── docs/                     # Technical documentation, threat models, and schemas
└── dashboard/                # Grafana JSON dashboard exports and Telegraf configs
