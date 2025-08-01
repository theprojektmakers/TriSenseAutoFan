## 🧠 TL;DR: What This Project Actually Does

You’ve built a **smart fan system** that:

* Detects human presence using **3 ultrasonic sensors**
* Adjusts fan **direction using a servo motor**
* Controls fan **speed using an ESC**
* Monitors **temperature using a DHT11 sensor**
* Has both **auto mode** (based on temp & presence) and **manual mode** (buttons or serial commands)
* Uses **LEDs to indicate speed** and system mode

---

## 🧰 Components You Should Know About

| Component                             | Purpose                                                            |
| ------------------------------------- | ------------------------------------------------------------------ |
| **Ultrasonic sensors (x3)**           | Detect where people are: Left, Center, or Right                    |
| **DHT11**                             | Reads ambient temperature                                          |
| **Servo motor**                       | Rotates the fan to face where people are                           |
| **ESC (Electronic Speed Controller)** | Controls speed of a brushless fan motor                            |
| **LEDs (5 + 1)**                      | Show fan speed (5) and mode (Green for auto/manual)                |
| **Buttons (x2)**                      | Switch between auto/manual mode and change speed in manual         |
| **Serial Input**                      | Can send commands like `manual`, `auto`, `test` via Serial Monitor |

---

## 🚦Modes

### 1. **Auto Mode**

* Fan speed is based on temperature.
* Fan rotates automatically toward the person (based on distance sensors).
* LED shows auto mode via green light.

### 2. **Manual Mode**

* User can toggle speed manually with a button.
* Direction still auto-targets people using sensors.
* Can be toggled using a button or serial command (`manual` or `auto`).

---

## 💡 How It Works (Behind the Scenes)

### Presence Detection Logic:

* If all distances are far: fan sweeps full range (0°–180°).
* If someone’s closest to the left, center, or right: fan sweeps within a small angle range facing that zone.

### Temperature-Based Speed Control:

* `temperatureToThrottle()` maps temp (20°C–35°C) to ESC throttle.
* Speed gets smoother with `smoothThrottle()` so the fan doesn’t jump to full speed instantly.

### Manual Speed Control:

* 5 levels of speed (20% to 100%) toggled by a button.
* Speed shown using 5 LEDs.

---

## 🔧 Cool Features

* **Self-Test at Startup**: Flashes LEDs and sweeps servo for a visual system check.
* **Serial Commands**:

  * `manual` → Enables manual mode
  * `auto` → Enables auto mode
  * `test` → Enters diagnostic/test loop
* **Failsafes**: If no valid temp is read, system falls back to lowest throttle.

---

## 📚 Things You Should Know How to Explain

Here’s what each team member should be able to say confidently:

1. **What is the system doing right now?**
2. **How does it know where to point the fan?**
3. **How does it decide how fast to spin?**
4. **What happens in manual vs auto mode?**
5. **What happens during test mode or at startup?**
6. **Which parts they worked on** (even if it’s just wiring, debugging, or helping write the code).

---

## 🤓 Want Extra Nerd Cred?

If anyone wants to go deeper:

* Learn how ultrasonic sensors measure distance using time-of-flight.
* Read up on how ESCs and PWM signals work.
* Know how `pulseIn()` and `map()` functions help convert sensor data to meaningful actions.

------------****--------------
