# Aero Carrier: Ball Handling Robot

## Project Overview

This project is developed for the *Practice of Mechanical Engineering* course at National Taiwan University. It's called Aero Carrier because the original goal of the course was to teach us how to build a drone that can carry objects. But through voting in our group, we decided to build a vehicle. Although I didn't like the final decision, but a vote is a vote. And I'm not good at generating names, so I just kept the "Aero Carrier" althought there's no aerodynamics or propeller in our project. Anyway, it is a remote-controlled robotic vehicle designed for precise material handling and automated ball-retrieval tasks. 

Recently, the system underwent a major hardware overhaul to resolve power instability and mechanical limitations, upgrading to a dual-rail power architecture and high-torque DC gear motors.

##  Hardware Architecture

### Core & Communication
* **Microcontroller:** ESP32 
* **Control Interface:** PlayStation 5 DualSense Controller via `Bluepad32` library (Upgraded from standard `ps5Controller` to resolve MAC spoofing limitations).

### Actuators & Drive System
* **Base Drive:** 2x TT DC Motors driven by **L9110S**
* **Horizontal Slide:** HN-35GBE DC Gear Motor (60RPM) driven by **L298N**
* **Scissor Lift (Elevation):** HN-35GBJ-1251T DC Gear Motor (15RPM) driven by **L298N**
* **Claw Gripper:** SG92R Servo Motor driven by ESP32 PWM

### Power Strategy: Dual-Rail Isolation
To eliminate ESP32 voltage drops and Bluetooth disconnections during high-load motor startups, the power system is strictly separated:
* **Master Power:** 7.4V 18650 Dual-cell Lithium Battery
* **Logic/Brain Rail (5.0V):** LM2596 Buck Converter powers the ESP32 independently.
* **Servo Rail (6.0V):** XL4015 Buck Converter (5A) powers the SG92R claw.
* **High-Current Rail (7.4V):** L298N and L9110S motor drivers are powered directly from the battery via a heavy-duty 20AWG wiring hub.

##  Software & Control Logic

### Key Mapping (PS5 Controller)
* **Left Stick (Y-axis):** Base forward/backward translation.
* **Right Stick (Y-axis):** Horizontal slide extension/retraction.
* **D-pad (Up/Down):** Scissor lift elevation.
* **X / O Buttons:** Claw gripping (close) and releasing (open).

### Safety & Reliability Mechanisms
* **Electronic Braking:** The scissor lift's HN-35GBJ motor lacks mechanical self-locking. The code triggers a short-circuit brake (`HIGH, HIGH` on L298N) upon releasing the D-pad to counteract gravity and prevent the platform from slipping down.
* **Fail-Safe Disconnect:** The system instantly halts all motor outputs (`LOW, LOW`) if the Bluepad32 Bluetooth connection drops.
* **Interference Prevention:** Wi-Fi module is explicitly disabled during initialization to prevent 2.4GHz interference with the Bluetooth signal during the mid-term floor test.

##  Major Upgrades & Troubleshooting

* **Resolved ESP32 Brownouts:** The original design used servos powered by a single LM2596, causing the ESP32 to reboot (and drop PS5 connection) under load. Migrating to DC motors and implementing the **Dual-Rail Power System** completely resolved the brownout issues.
* **Wiring Upgrade:** Replaced standard 28AWG DuPont jumper wires with soldered 20AWG multi-core silicone wires in the power distribution network, safely supporting the >2A stall currents of the new 35-series DC gear motors.