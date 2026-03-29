# Aero Carrier:  Ball Handling Robot

## Project Overview
This project is developed for the *Practice of Mechanical Engineering* course. The **Aero Carrier** is a remote-controlled robotic vehicle designed for precise material handling and automated ball-retrieval tasks.

## Hardware Architecture
* **Microcontroller**: ESP32 
* **Motor Driver**: L9110S 
* **Actuators, or Retrieval Mechanism**: 
  * MG-996R Servo for Arm elevation control
  * MG-90S Servo for Claw gripping control
* **Power System**: 18650 Lithium Battery with LM2596+LM2577 Buck-Boost Converter tuned to 5.0V output
## Software & Control Logic
* **Control Interface**: PS5 DualSense Controller via Bluetooth via `ps5Controller` library.
* **Drive Logic**: Arcade Drive mixed-logic mapping, I chose left Stick for translation and rotation.
* **Arm Control**: Right Stick for smooth arm elevation, L1/R1 buttons for claw operation.
* **Safety & Reliability**: 
  * Wi-Fi explicitly disabled to prevent 2.4GHz interference during the mid-term floor test.
  * Fail-safe mechanism triggers `stopMotors()` instantly upon Bluetooth disconnection.