
💍 Wireless Bluetooth Air Mouse Ring (ESP32-C3 + MPU6050)

Turn your finger into a wireless computer mouse! 🤯 This DIY wearable electronics project transforms hand and finger motions into smooth cursor movements over Bluetooth Low Energy (BLE) using an ESP32-C3 Super Mini and an MPU6050 6-axis accelerometer and gyroscope (0:07).
📺 Watch the full build tutorial on YouTube (Pro6IoT): Turn Your Finger Into a Wireless Mouse! 🤯

✨ Features
<img width="1344" height="756" alt="image" src="https://github.com/user-attachments/assets/033cfa14-2a77-43d9-b423-e99cfd206792" />



• Wireless BLE HID Control: Connects directly to your PC, laptop, or tablet via Bluetooth with zero external receivers required.
• Motion-Based Cursor Tracking: Translates wrist and finger tilts into real-time X/Y mouse movement.
• Built-in Drift Correction & Calibration: Includes startup calibration to keep the cursor steady and centered (1:31).
• Click Gestures: Supports single-click for Left Click and double-click for Right Click (2:09).
• Battery Level Reporting: Displays live battery percentage on your connected device over Bluetooth (1:38).
• Ultra-Compact Wearable Form Factor: Built onto a lightweight ring base (such as a repurposed plastic solder spool) for comfortable finger wear (1:12).

🛠️ Hardware Components

• Microcontroller: ESP32-C3 Super Mini (0:07)
• Motion Sensor: MPU6050 (3-Axis Gyroscope + 3-Axis Accelerometer) (0:07)
• Charging Module: TP4056 Li-Ion Battery Charger (0:42)
• Battery: 3.7V Lithium-Ion / LiPo Battery (0:42)
• Enclosure / Ring Base: Plastic spool/bobbin or 3D-printed ring mount (1:12)
• Misc: Thin enameled/jumper wires, heat shrink/insulation tape, and hot glue (0:53)

🔌 Wiring Diagram & Pinout

💡 Build Tip: Solder wires directly to the boards without header pins to keep the ring compact, and insulate all exposed joints with hot glue or tape to prevent shorts (0:25).

MPU6050 Pin	ESP32-C3 Super Mini Pin	Notes
VCC	3.3V (0:42)	Power supply
GND	GND (0:42)	Common ground
SDA	GPIO 4 (0:33)	I2C Data
SCL	GPIO 5 (0:33)	I2C Clock

• Power: Connect the 3.7V battery to the TP4056 module (B+ / B-), and route regulated power to the ESP32-C3 (0:42).

🚀 Setup & Usage

1. Flash the Firmware: Open the .ino sketch in the Arduino IDE, select ESP32C3 Dev Module, and upload the code.
2. Pair via Bluetooth: Power on the ring and connect to the Bluetooth mouse device from your computer's Bluetooth settings (1:38).
3. Calibrate (Important): Keep the ring completely still on a flat surface for a few seconds right after powering on so the gyroscope can complete its zero-drift calibration (1:31).
4. Controls:
	• Move Finger/Hand: Move cursor
	• Single Click: Left Mouse Click (2:09)
	• Double Click: Right Mouse Click (2:09)
	• (Optional) Adjust pointer speed in your OS mouse settings to fine-tune sensitivity (2:39).

🤝 Connect & Support

If you found this project helpful, don't forget to ⭐ Star this repository and subscribe to Pro6IoT on YouTube for more ESP32, IoT, and DIY electronics builds!
If you share the exact libraries used in your sketch (like ESP32-BLE-Mouse or Adafruit_MPU6050) and the GPIO pin used for the click button, I can add exact installation steps and complete the pinout table for your repository.
Try without personalization
