# ESP32-Based IoT Telemetry Gateway

An embedded IoT telemetry system built with **ESP32, C, ESP-IDF, and FreeRTOS**. The project collects sensor data, processes it using concurrent FreeRTOS tasks, and transmits telemetry through MQTT to a Mosquitto broker for remote monitoring via an Android dashboard.

The ESP32 firmware is developed and tested in the **Wokwi simulation environment**.

## 1. Project Overview

The main objective of this project is to design and implement an IoT telemetry gateway capable of collecting, processing, and transmitting sensor data in real time.

A potentiometer is used to simulate an analog sensor. Its ADC readings are converted into percentage values, processed through a FreeRTOS-based task architecture, and published to an MQTT broker.

The telemetry data can be monitored remotely using an Android MQTT dashboard.

### Key Features

- Analog sensor data acquisition using ESP32 ADC.
- Concurrent data processing with FreeRTOS tasks.
- Inter-task communication using FreeRTOS queues.
- Wi-Fi connectivity using ESP-IDF.
- MQTT-based telemetry transmission.
- Mosquitto MQTT broker integration.
- Remote monitoring through an Android dashboard.
- ESP32 firmware simulation using Wokwi.

## 2. Hardware and Software Architecture

### Hardware Architecture

The project uses the following simulated hardware:

| Component | Purpose |
|---|---|
| ESP32 DevKit | Main microcontroller |
| Potentiometer | Simulated analog sensor |
| GPIO34 (ADC1_CH6) | Analog input |
| Wi-Fi | Wireless network connectivity |

The ESP32 is simulated using the Wokwi online simulator. No physical ESP32 development board is required to run the current implementation.

### Software Architecture

| Technology | Purpose |
|---|---|
| C | Firmware development |
| ESP-IDF | ESP32 development framework |
| FreeRTOS | Task scheduling and concurrency |
| ADC Driver | Analog sensor data acquisition |
| Wi-Fi Driver | Wireless connectivity |
| ESP-MQTT | MQTT client implementation |
| Mosquitto | MQTT message broker |
| Wokwi | ESP32 simulation |
| Android MQTT Client | Remote telemetry monitoring |

## 3. FreeRTOS Task Architecture

The firmware uses a producer-consumer architecture with separate tasks responsible for sensor acquisition, data processing, and MQTT communication.

### Task Structure

| Task | Responsibility | Priority |
|---|---|---|
| `sensor_task` | Reads analog values from the ADC and sends them to the sensor queue. | 3 |
| `processing_task` | Receives raw sensor data, calculates percentages, and forwards processed data to the MQTT queue. | 3 |
| `mqtt_test_task` | Receives processed data and publishes MQTT messages. | 3 |

### Inter-Task Communication

FreeRTOS queues are used to exchange data safely between tasks.

**Sensor Queue**
- Stores raw ADC readings.
- Queue length: 5 elements.
- Data type: `int`.

**MQTT Queue**
- Stores processed sensor data.
- Queue length: 5 elements.
- Data type: `sensor_data_t`.

The `sensor_data_t` structure contains:

```c
typedef struct {
    int raw_value;
    int percentage;
} sensor_data_t;
```

### Data Processing Flow

```text
        sensor_task
             |
             v
       sensor_queue
             |
             v
      processing_task
             |
             v
        mqtt_queue
             |
             v
       mqtt_test_task
             |
             v
       MQTT Broker
```

This architecture separates sensor acquisition, processing, and communication, improving modularity and maintainability.

## 4. MQTT Communication Architecture

MQTT is used as the lightweight messaging protocol for transmitting telemetry data.

### Communication Flow

```text
+----------------------+
|     ESP32 (Wokwi)    |
|                      |
|  Sensor Acquisition  |
|          |           |
|  Data Processing     |
|          |           |
|    MQTT Client       |
+----------+-----------+
           |
           | MQTT Publish
           | Topic: iot/telemetry
           v
+----------------------+
|   Wokwi IoT Gateway  |
+----------+-----------+
           |
           v
+----------------------+
|   Mosquitto Broker   |
|   Windows Host       |
+----------+-----------+
           |
           | MQTT Subscribe
           v
+----------------------+
|   Android Device     |
|   MQTT Dashboard     |
+----------------------+
```

### MQTT Configuration

| Parameter | Value |
|---|---|
| Protocol | MQTT |
| Broker | Mosquitto |
| Port | 1883 |
| Topic | `iot/telemetry` |
| QoS | 1 |
| Payload Format | JSON |

### Example MQTT Payload

```json
{
    "raw_value": 2048,
    "percentage": 50
}
```

The Android MQTT client subscribes to `iot/telemetry` and displays the received sensor values.

## 5. Project Structure

```text
iot-telemetry-gateway/
│
├── main/
│   ├── main.c
│   ├── CMakeLists.txt
│   └── idf_component.yml
│
├── components/
│   ├── sensors/
│   │   ├── include/
│   │   │   ├── sensors.h
│   │   │   ├── sensor_data.h
│   │   │   └── queue_handles.h
│   │   ├── src/
│   │   │   └── sensors.c
│   │   └── CMakeLists.txt
│   │
│   ├── connectivity/
│   │   ├── include/
│   │   │   └── connectivity.h
│   │   ├── src/
│   │   │   └── connectivity.c
│   │   └── CMakeLists.txt
│   │
│   └── mqtt_client/
│       ├── include/
│       │   └── mqtt_task.h
│       ├── src/
│       │   └── mqtt_client.c
│       └── CMakeLists.txt
│
├── CMakeLists.txt
├── sdkconfig
└── wokwi.toml
```

## 6. How to Run the Project

### Prerequisites

Install the following tools:

- [Visual Studio Code](https://code.visualstudio.com/)
- [ESP-IDF Extension for VS Code](https://github.com/espressif/vscode-esp-idf-extension)
- [Wokwi for VS Code](https://docs.wokwi.com/vscode/getting-started)
- [Mosquitto MQTT Broker](https://mosquitto.org/download/)
- An Android MQTT client application (for example, IoT MQTT Panel).

### Step 1: Clone the Repository

```bash
git clone <YOUR_REPOSITORY_URL>
cd iot-telemetry-gateway
```

### Step 2: Configure ESP-IDF

Open the project in Visual Studio Code with the ESP-IDF extension installed.

Select the ESP32 target and build the firmware:

```bash
idf.py set-target esp32
idf.py build
```

### Step 3: Configure Wokwi

Ensure that the `wokwi.toml` configuration contains the appropriate firmware and Gateway settings.

Example:

```toml
[wokwi]
version = 1
firmware = 'build/flasher_args.json'
elf = 'build/<project>.elf'

[net]
gateway = "ws://localhost:9011"
```

Start the Wokwi simulation using the VS Code extension.

### Step 4: Configure Mosquitto

Install Mosquitto on the host computer and configure the MQTT listener.

Example configuration:

```conf
listener 1883 0.0.0.0
allow_anonymous true
```

**Security note:** Anonymous access is intended only for controlled local testing. For deployment, configure MQTT authentication, restrict network access, and use TLS where appropriate.

Restart the Mosquitto service after changing its configuration.

### Step 5: Connect the Android MQTT Client

Configure the Android MQTT application with:

| Parameter | Value |
|---|---|
| Broker Address | Host computer's local IPv4 address |
| Port | `1883` |
| Protocol | MQTT over TCP |
| Username | Empty (local test configuration) |
| Password | Empty (local test configuration) |
| Subscription Topic | `iot/telemetry` |

Ensure that the Android device and host computer are connected to the same Wi-Fi network and that Windows Firewall permits the connection.

### Step 6: Monitor Sensor Data

Start the Wokwi simulation and adjust the potentiometer.

The Android dashboard should receive and display updated telemetry values through MQTT.

## 7. Learning Outcomes

This project demonstrates practical experience with:

- Embedded C development.
- ESP32 and ESP-IDF.
- Real-time operating systems (FreeRTOS).
- Task creation, scheduling, and inter-task communication.
- Producer-consumer architecture.
- ADC peripheral configuration.
- Wi-Fi connectivity.
- MQTT protocol and broker integration.
- Modular firmware architecture.
- IoT system simulation and remote monitoring.

## 8. Future Improvements

Potential extensions include:

- Adding physical sensors and testing on an ESP32 development board.
- Implementing MQTT authentication and TLS encryption.
- Adding connection recovery and error-handling mechanisms.
- Implementing sensor data filtering.
- Adding historical telemetry storage and visualization.
- Introducing additional sensors and telemetry channels.

---

**Technologies:** C · ESP32 · ESP-IDF · FreeRTOS · MQTT · Mosquitto · Wi-Fi · Wokwi
