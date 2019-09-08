# Meteorological Station Network

Solar-powered weather station that reads temperature, humidity, pressure, and UV levels, transmitting data wirelessly to ThingSpeak and a custom web dashboard. The system averages 1024 sensor samples per reading cycle and uploads every minute. Designed to be low-cost (~500 MXN) compared to commercial stations (~$20,000 USD), with an estimated 2-day battery life on solar power alone.

## Context
- **Date:** September 2019
- **Institution:** Universidad Politecnica de Yucatan (UPY)
- **Course/Event:** Computer Network (Professor Angel Pech)
- **Type:** University Project
- **Team:** Freddy Barredo, Jorge Blancas, Josmar Villanueva

## What It Does
A PIC18F4550 microcontroller reads 4 sensors every minute:
- **DS18B20** — digital temperature (1-Wire protocol)
- **DHT11** — temperature and humidity
- **BMP180** — temperature and atmospheric pressure
- **Grove UV sensor** — ultraviolet radiation level

Each reading averages 1024 samples for accuracy. Since 3 sensors measure temperature (DS18B20, DHT11, BMP180), their readings are also averaged together for a combined temperature value. Data is sent via an **ESP8266 WiFi module** to two servers simultaneously:
- **ThingSpeak** — real-time charts and historical data
- **Custom web server** (000webhost) — dashboard showing current conditions at UPY

The system is powered by **2 solar panels** charging a lithium battery via a **TP4056** charger, with a **DC-DC step-up converter** to 5V. A **radiation shield** (hermetic case with ventilation fins) protects the sensors from direct sunlight and rain.

## Hardware Components

| Component | Purpose |
|-----------|---------|
| PIC18F4550 (PDIP) | Central microcontroller (CCS C compiler) |
| ESP8266-01 | WiFi module for data transmission |
| DS18B20 | Digital temperature sensor (1-Wire, 9-12 bit resolution) |
| DHT11 | Digital temperature + humidity sensor |
| BMP180 | Digital pressure + temperature sensor (I2C) |
| Grove UV sensor | Ultraviolet radiation level (analog) |
| AMS1117 3.3V | Voltage regulator for ESP8266 |
| TP4056 | Li-ion battery charger with protection |
| DC-DC step-up 5V USB | Boosts battery voltage to 5V for circuit |
| 2x solar panels | Power source for battery charging |
| Temperature/radiation shield | Hermetic case protecting sensors from sun and rain |
| Custom PCB (10x10cm + 5x5cm) | Main board + sensor breakout board |

## Tech Stack
- CCS C compiler (ccsinfo.com)
- PIC18F4550 (8MHz internal oscillator, 10-bit ADC)
- ESP8266 AT commands via UART (9600 baud)
- ThingSpeak API (HTTP GET)
- Custom PHP web server (000webhost)
- Eagle CAD (PCB design)

## How to Run
Compile `weather-station.c` with CCS C compiler. Requires sensor libraries: `DHT11.c`, `ds18b20.c`, `bmp180.c`, `esp8266.c`. Load `.hex` to PIC18F4550 via PICkit 3. Configure WiFi credentials and ThingSpeak API key in the source code.

## Files

| Path | Description |
|------|-------------|
| `weather-station.c` | Main firmware. Reads 4 sensors, averages 1024 samples, sends to ThingSpeak + web server via ESP8266 |
| `pcb/weather-station-main.sch` | Eagle schematic: main board with PIC18F4550, ESP8266, power management |
| `pcb/weather-station-main.brd` | Eagle board layout |
| `pcb/weather-station-sensors.sch` | Eagle schematic: sensor breakout board |
| `pcb/weather-station-sensors.brd` | Eagle board layout |
| `docs/paper.pdf` | Original project paper (English) |

## Images

### System Architecture
| |
|---|
| ![Network topology](images/network-topology.png) |
| Sensor topology: DS18B20 + DHT11 + BMP180 + UV sensor connected to PIC18F4550 via flat cable, ESP8266 WiFi to cloud servers |

### ThingSpeak Data
| | |
|---|---|
| ![Temperature charts](images/thingspeak-temperature-charts.png) | ![Pressure and humidity](images/thingspeak-pressure-humidity.png) |
| Temperature readings from BMP180 and DHT11 | Atmospheric pressure (BMP180) and humidity (DHT11) |

### Web Dashboard
| |
|---|
| ![Web dashboard](images/web-dashboard.png) |
| Custom web dashboard at weathermerida.000webhost showing current conditions at Universidad Politecnica de Yucatan |

### Hardware
| | |
|---|---|
| ![PCB connected to shield](images/pcb-connected-to-shield.jpg) | ![PCB with sensors](images/pcb-with-sensors.png) |
| PCB with PIC18F4550, ESP8266, and TP4056 connected to AcuRite radiation shield via flat cable | PCB closeup with sensor connectors |

| | |
|---|---|
| ![PCB inside case](images/pcb-inside-case.png) | ![Radiation shield](images/hermetic-radiation-shield.png) |
| PCB mounted inside the radiation shield | Hermetic radiation shield protecting sensors from sun and rain |
