# Sourdough32

This project aims to create a dough proofer using an ESP32 microcontroller, with a corresponding Android app for control via Bluetooth Low Energy (BLE).

The ESP32 is programmed using the Arduino IDE.

## ESP32

### Software
You will need the Arduino IDE to flash the software onto the ESP32. Simply flash the `espresso32.ino` file to the device.

After flashing, you can install the Android app or use a generic BLE tool to communicate with the dough proofer.

### PID Tuning
Depending on your dough proofer's design, you may need to tune the PID parameters for optimal performance.

### Hardware Setup
The following hardware setup is a simple example and comes with no warranty.

#### List of Components
Here is a list of components used in this example:

- ESP32 (with a built-in MOSFET, or a separate MOSFET board)
- 12V Fan
- 12V Power Supply
- Heating Element
- Heatsink (with a thermal pad)
- DS18B20 Temperature Sensor
- 0.96" I2C SSD1306 OLED Screen
- Container of your choice
- 3D-printed housing (**[STL files are located here](stl)**)
- (Optional, depending on the board) UART adapter
- Other small parts like wires, etc.

This is just one example setup; other configurations are certainly possible.

#### Schematic

**Note:** The following schematic is a simple example using an ESP32 board with a MOSFET onboard. If you use a different board, the wiring will differ.

![Schematic](images/schematic.jpg)

## Android
To use the Android application, you'll need a smartphone that supports **Bluetooth Low Energy**.

You can build the application from the source code located in the **[android](android)** folder.

## Bluetooth

### Service
The service UUID for the dough proofer is **`69154554-5d6f-4576-a443-5f9e99bf6df6`**.

### Characteristics
| Name                   | UUID                                 | Read/Write | Description         | Value                            |
| ---------------------- | ------------------------------------ | ---------- | ------------------- | -------------------------------- |
| Actual temperature     | `5e4324d2-d4fc-4f58-aae2-2e58125257c2` | R          | Actual temperature  | Temperature in °C                |
| Target temperature     | `056fd2d6-4aaa-4dfd-906f-c2b346e46bef` | R/W        | Target temperature  | Temperature in °C                |
| Historical temperature | `775b30d1-c9c3-4a56-9ae6-25b6e52b345c` | R          | Temperature history | List of temperature values in °C |


## License

Copyright 2025 Christian Eppler

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

[Long License text](LICENSE)
