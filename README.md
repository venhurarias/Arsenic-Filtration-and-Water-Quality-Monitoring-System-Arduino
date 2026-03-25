# Arsenic Filtration and Water Quality Monitoring System

This project is an Arduino-based automated water filtration and monitoring system designed to ensure safe water quality. It measures key parameters such as **pH level**, **Total Dissolved Solids (TDS)**, and **water level**, and automatically controls pumps and valves to maintain safe conditions.

The system also integrates a **GSM module** for remote monitoring and alert notifications via SMS.

---

## Project Overview

The system continuously monitors water quality and automatically performs filtration based on sensor readings. It is designed for applications such as:

- drinking water purification systems  
- arsenic filtration setups  
- small-scale water treatment systems  
- remote water quality monitoring  

It ensures that water remains within safe thresholds and alerts users when conditions become unsafe.

---

## Features

### 💧 Water Quality Monitoring
- Measures **pH level** using analog sensor
- Measures **TDS (Total Dissolved Solids)**
- Monitors **water level** using ultrasonic sensor

---

### ⚙️ Automated Filtration Control
- Controls:
  - Solenoid valve
  - Pump 1
  - Pump 2
- Automatically activates filtration when water is within safe range
- Stops system when unsafe conditions are detected

---

### 📱 GSM-Based Alerts
- Uses SIM800 (or similar) GSM module
- Sends SMS notifications when:
  - pH or TDS is too HIGH
  - pH or TDS is too LOW
- Supports phone number registration via SMS

Example command: *REGISTER#

---

### 🖥️ LCD Display Interface
- 20x4 I2C LCD for real-time display
- Displays:
  - Water Level (%)
  - pH Status (NORMAL / NOT SAFE)
  - TDS Status (NORMAL / NOT SAFE)

---

### 🔘 Manual Control
- Button toggle to turn system ON/OFF
- Debounced input using Bounce2 library

---

## System Operation

### 1. Initialization
- GSM module initializes and checks SIM status
- Retrieves registered phone number
- Displays system status on LCD

---

### 2. Monitoring Mode

When system is ON:
- Continuously reads:
  - Water level
  - pH value (averaged over multiple readings)
  - TDS value

---

### 3. Decision Logic

#### ✅ Normal Condition:
- pH within range (6.5 – 8.5)
- TDS within range (0 – 1000)

→ System actions:
- Valve ON
- Pumps ON
- Green LED ON

---

#### ⚠️ Unsafe Condition (High):
- pH > 8.5 OR TDS > 1000

→ System actions:
- Pumps OFF
- Valve OFF
- Red LED ON
- SMS alert sent

---

#### ⚠️ Unsafe Condition (Low):
- pH < 6.5 OR TDS < minimum

→ System actions:
- System stops
- SMS alert sent

---

#### 🚫 Low Water Level:
- If water level < 10%:
  - Pumps OFF
  - Valve OFF

---

#### 🔴 Tank Full:
- If water level > 90%:
  - System stops
  - SMS alert triggered

---

## Pin Configuration

| Component             | Arduino Pin |
|----------------------|------------|
| Relay Extra 1        | 3          |
| Red LED              | 4          |
| Green LED            | 5          |
| Relay Extra 2        | 6          |
| GSM TX               | 7          |
| GSM RX               | 8          |
| Solenoid Valve       | 9          |
| Pump 1               | 10         |
| Pump 2               | 11         |
| Button               | 12         |
| pH Sensor            | A2         |
| TDS Sensor           | A3         |
| Ultrasonic Echo      | A0         |
| Ultrasonic Trigger   | A1         |

---

## Hardware Components

- Arduino Uno  
- pH Sensor Module  
- TDS Sensor (Gravity TDS)  
- Ultrasonic Sensor (HC-SR04)  
- SIM800 GSM Module  
- 20x4 LCD with I2C  
- 2x Water Pumps (12V)  
- Solenoid Valve (12V)  
- Solid State Relays (SSR)  
- 4-Channel Relay Module  
- Power Supply (5V and 9V)  

---

## Circuit Diagram

The circuit includes:

- Arduino Uno as the main controller  
- GSM module connected via SoftwareSerial  
- pH and TDS sensors connected to analog inputs  
- Ultrasonic sensor for water level detection  
- SSR modules controlling:
  - Pump 1
  - Pump 2
  - Solenoid valve  
- LCD connected via I2C (SDA, SCL)  
- External power supply for pumps and valves  

📄 See full wiring diagram:  
:contentReference[oaicite:0]{index=0}  

---

## Libraries Used

- `GravityTDS`  
- `LiquidCrystal_I2C`  
- `SoftwareSerial`  
- `Chrono`  
- `Bounce2`  
- `Streaming`  

---

## Notes

- pH readings are averaged over multiple samples for stability  
- TDS readings include temperature compensation  
- Watchdog timer is enabled for system reliability  
- SMS alerts are sent only once per condition to avoid spam  

---

## Limitations

- No internet or cloud monitoring (SMS only)  
- pH sensor requires calibration for accuracy  
- TDS values depend on proper probe maintenance  
- System assumes fixed safe thresholds  

---

## Summary

This project demonstrates a complete embedded system for:

- real-time water quality monitoring  
- automated filtration control  
- remote alerting using GSM  

It is suitable for **arsenic filtration systems**, **water purification setups**, and **environmental monitoring applications**.

## Wiring Diagram
![Wiring Diagram](images/wiring_diagram.jpg)

## Prototype Pictures
![Prototype Pic 1](images/prototype1.jpg)
![Prototype Pic 1](images/prototype2.jpg)
