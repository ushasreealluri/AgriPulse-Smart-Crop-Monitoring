
# AgriPulse - Smart Crop Monitoring System

AgriPulse is an IoT-based Smart Agriculture system designed to monitor field conditions in real time using the ESP8266 NodeMCU and different sensors.

The system collects temperature, humidity, soil moisture, and rain sensor data and displays the readings on an LCD and a live web dashboard.

## Features

- Real-time temperature monitoring
- Air humidity monitoring
- Soil moisture monitoring
- Rain detection
- 16x2 I2C LCD display
- Live web dashboard
- Automatic sensor data refresh every 2.5 seconds
- Wi-Fi connectivity using ESP8266

## Hardware Components

| Component | Purpose |
|---|---|
| NodeMCU ESP8266 | Main microcontroller |
| DHT11 | Temperature and humidity |
| Soil Moisture Sensor | Soil moisture measurement |
| Rain Sensor | Rain detection |
| 16x2 I2C LCD | Display sensor readings |
| Jumper Wires | Connections |

## Pin Connections

| Sensor | NodeMCU Pin |
|---|---|
| DHT11 Data | D4 |
| Soil Sensor AO | A0 |
| Rain Sensor DO | D5 |
| LCD SDA | D2 |
| LCD SCL | D1 |
| VCC | 3.3V (as supported by module) |
| GND | GND |

## Software Requirements

- Arduino IDE
- ESP8266 Board Package
- ESP8266WiFi Library
- ESP8266WebServer Library
- DHT Sensor Library
- Adafruit Unified Sensor Library
- LiquidCrystal_I2C Library

## Working Principle

1. Sensors collect environmental and soil data.
2. ESP8266 processes the sensor readings.
3. The LCD displays the current sensor values.
4. ESP8266 connects to Wi-Fi.
5. A web server provides sensor data through the `/data` endpoint.
6. The AgriPulse dashboard displays live readings and field condition alerts.

## Web Dashboard

The dashboard displays:

- Temperature
- Air Humidity
- Soil Moisture Percentage
- Rain Status
- Sensor Diagnostics
- Crop Condition Alerts

Sensor readings are automatically refreshed every 2.5 seconds.

## Future Improvements

- Cloud-based data storage
- Mobile application integration
- Automatic irrigation system
- Historical sensor data analysis
- Crop-specific monitoring recommendations

## Project Status

Hardware integration and live web dashboard implementation completed. Rain sensor calibration and testing are in progress.

## Developed Using

Arduino IDE | Embedded C++ | ESP8266 | IoT | HTML | CSS | JavaScript
