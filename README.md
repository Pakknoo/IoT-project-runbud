# RunBud: The Smart IoT Running Bag 🏃‍♂️🎒

RunBud is an IoT-enabled smart bag designed to eliminate running distractions. Users set a distance goal via a web interface, place their phone inside the bag, and a servo-driven mechanism locks it securely. The bag continuously tracks real-world movement using a GPS module and only unlocks once the user has completed their target distance!

![Image](https://github.com/user-attachments/assets/751282d5-b10e-476a-b442-a26ca668589a)

## ✨ Features
* **Real-Time GPS Tracking:** Uses a Neo-6M (or similar) GPS module to track user movement.
* **Anti-Drift Algorithm:** Custom software logic that filters out GPS "white noise" and multipath errors to ensure only genuine running distance is counted.
* **Smart Locking Mechanism:** A servo motor physical latch that automatically secures the bag.
* **Live LCD Feedback:** A 16x2 I2C LCD screen that displays connection status, countdown timers, and live running distance.
* **Web Interface:** A PHP-based web server that handles user goals and communicates status to the ESP32 via JSON.
* **Emergency Stop / Override:** A physical collision sensor button that allows the user to instantly override the lock and retrieve their phone in case of an emergency.

## 🛠️ Hardware Requirements
* **Microcontroller:** ESP32 Development Board
* **GPS:** Neo-6M GPS Module (with ceramic antenna)
* **Lock:** Standard Servo Motor (e.g., SG90 or MG996R)
* **Display:** 16x2 LCD Display with I2C Backpack
* **Override Switch:** Collision Sensor Module v2.0 (or standard push button)
* **Power:** 5V USB Power Bank (Powers the ESP32, which distributes power to components)
* **Misc:** Breadboard, Jumper Wires, 3D Printed Enclosure.

## 🔌 Circuit Wiring / Pinout

| Component | Component Pin | ESP32 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Power Bank** | USB | Micro-USB / USB-C | Main power supply |
| **Servo Motor** | Red (VCC) | `VIN` / `5V` | Needs 5V for motor torque |
| | Brown/Black (GND) | `GND` | |
| | Orange/Yellow (SIG) | `Pin 18` | PWM Signal |
| **I2C LCD** | VCC | `VIN` / `5V` | Needs 5V for backlight |
| | GND | `GND` | |
| | SDA | `Pin 21` | |
| | SCL | `Pin 22` | |
| **GPS Module** | VCC | `3.3V` | |
| | GND | `GND` | |
| | TX | `Pin 16` | Connects to ESP RX |
| | RX | `Pin 17` | Connects to ESP TX |
| **Emerg. Button** | VCC | `3.3V` | |
| | GND | `GND` | |
| | IN / OUT | `Pin 4` | Active LOW (`INPUT_PULLUP`) |

![Image](https://github.com/user-attachments/assets/f030aa11-3df8-48aa-8206-25da32f5adc1)

## 💻 Software & Libraries
This project is programmed using the **Arduino IDE**. You will need to install the following libraries via the Library Manager:
* `TinyGPSPlus` (by Mikal Hart) - For parsing GPS NMEA data.
* `ESP32Servo` (by Kevin Harrington) - Hardware PWM servo control for ESP32.
* `LiquidCrystal I2C` (by Frank de Brabander) - For the LCD display.
* `Arduino_JSON` (by Arduino) - For parsing server responses.

*(Note: `WiFi.h`, `HTTPClient.h`, and `Wire.h` are built into the ESP32 board package).*

## 🚀 How to Use
1. **Host the Web App:** Place the PHP files (`running_bag.php` and `bag_data.json`) on your local XAMPP server or a live web host.
2. **Configure the ESP32:** * Update the `ssid` and `password` variables to match your mobile hotspot.
   * Update the `serverUrl` variable to point to your PHP server's IP/Domain.
3. **Power Up:** Plug the ESP32 into the power bank. The LCD will boot up and connect to WiFi.
4. **Set Goal:** Open the web app on your phone and set your target distance.
5. **Lock & Run:** Place the phone in the bag. The LCD will count down 15 seconds, the servo will lock, and the run begins!
6. **Unlock:** The bag will automatically unlock when the target distance is reached, or if the physical emergency stop button is pressed.

![Image](https://github.com/user-attachments/assets/13c24172-ddcf-497e-8590-8919139ba18f)

## 🧠 Lessons Learned
* **GPS Drift:** GPS modules can "drift" significantly when stationary or indoors. We solved this by implementing a 30-meter movement threshold and a 30-second time interval before calculating distance changes.
* **ESP32 Power Management:** Servos draw high current. Wiring the servo to the 3.3V pin causes the ESP32 to crash (brownout). It must be wired to the `VIN` (5V bypass) pin when powered by a USB bank.
* **Hardware Troubleshooting:** Testing individual components (like running a standalone LCD script) is critical before integrating them into the master code.

![Image](https://github.com/user-attachments/assets/61b92c15-904b-4947-a9fc-dfc4f046e9c5)

---
*Created for the IoT / Prototyping Course 2026*
