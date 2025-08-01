# TriSense AutoFan

### **The Team**

**Members:** ********************

## Project Overview

The Smart Fan Controller is an automated fan system that:

*   Detects human presence using three ultrasonic sensors
*   Adjusts fan direction with a servo motor
*   Controls fan speed via an Electronic Speed Controller (ESC)
*   Monitors room temperature using a DHT11 sensor
*   Operates in both automatic and manual modes
*   Displays fan speed and mode using LEDs

## Components

| Component | Description |
| --- | --- |
| Ultrasonic Sensors | Detect presence: left, center, right |
| DHT11 Sensor | Measures temperature |
| Servo Motor | Rotates fan to face the user |
| ESC + Fan | Controls fan speed |
| LEDs (x5) | Indicate fan speed level |
| Green LED | Indicates mode: Auto (ON), Manual (OFF) |
| Buttons | Toggle mode, change speed |
| Serial Monitor | Accepts commands: auto, manual, test |

## Modes of Operation

**Automatic Mode:** Adjusts speed based on temperature and targets person.  
**Manual Mode:** User controls speed; direction still automatic.

## How It Works

**Presence Detection:** Based on ultrasonic distances, fan sweeps full or specific zones.

**Speed Control:** Maps 20°C–35°C to throttle values (1100–2000 µs). Gradual changes using `smoothThrottle()`.

**Manual Control:** 5 speed levels toggled with button, shown via LEDs.

## Serial Commands

*   `manual` – Switch to manual mode
*   `auto` – Switch to automatic mode
*   `test` – Toggle test mode (only in manual)

## Self-Test and Diagnostics

At startup, LEDs blink and servo sweeps. Test mode cycles through speeds and angles.

- - -

**

### Thank You



**
