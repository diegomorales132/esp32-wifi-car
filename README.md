# ESP32 WiFi Car

A 4-wheel car I drive from my phone. An ESP32 hosts a small web page over WiFi, the phone sends button presses over a WebSocket, and an L298N motor driver runs four 6 V DC motors from a Li-ion battery pack.

**Status:** built and working (December 2026). This was my first finished embedded project.

## What it does

- Forward, backward, left and right from a phone browser on the same WiFi network. No app to install.
- Hold-to-drive: letting go of a button stops the car.
- Failsafe: the car stops by itself if the phone stops sending commands or disconnects.
- Runs on battery alone. The L298N's onboard 5 V regulator powers the ESP32.
- Near real-time control after moving from plain HTTP requests to WebSockets.

## Hardware

| Part | Notes |
|---|---|
| ESP32 dev board (ESP32-S, 30-pin) on an expansion board | Expansion board gives an S/V/G header per GPIO |
| L298N dual H-bridge module | Drives the left pair and right pair of motors |
| 4x 6 V brushed DC gear motors | Two in parallel per L298N channel |
| 2x 18650 Li-ion cells in a holder with a switch (2S, about 7.4 V) | Feeds the L298N 12 V terminal |
| Jumper wires | No perfboard or soldering on the logic side |

## Wiring

Use the **S** (signal) pin of each GPIO on the expansion board.

| ESP32 GPIO | L298N | Role |
|---|---|---|
| 19 | IN1 | Left side forward |
| 18 | IN2 | Left side backward |
| 17 | IN3 | Right side (wired reversed, see `INVERT_B`) |
| 16 (RX2) | IN4 | Right side (wired reversed) |
| 21 | ENA | Enable channel A (held HIGH) |
| 4 | ENB | Enable channel B (held HIGH) |

Power and ground:

- Battery + to the L298N **12V** terminal, battery − to L298N **GND**.
- L298N **5V** to the ESP32 **5V** pin (keep the 5V-EN jumper on).
- L298N **GND** to an ESP32 **GND** pin. The shared ground is required.
- Unplug the L298N 5V wire whenever the ESP32 is on USB, so the two supplies never meet.

Motors: the two **left** motors share one L298N output block and the two **right** motors share the other, so each channel drives one side of the car.

## Firmware

Two Arduino sketches are in [`firmware/`](firmware):

| Sketch | Transport | Notes |
|---|---|---|
| [`esp32_wifi_car_ws`](firmware/esp32_wifi_car_ws/esp32_wifi_car_ws.ino) | WebSocket (port 81) | **Recommended.** Lowest latency. Needs the *WebSockets* library by Markus Sattler. |
| [`esp32_wifi_car`](firmware/esp32_wifi_car/esp32_wifi_car.ino) | Plain HTTP requests | No extra library. Useful for comparing latency. |

Settings at the top of each sketch:

- `INVERT_A` / `INVERT_B`: flip a side's direction in code instead of swapping motor wires.
- `WiFi.setSleep(false)`: keeps the radio awake to cut delay.

## How to build and run

1. Install the Arduino IDE 2.x and the **esp32 by Espressif Systems** board package (Boards Manager URL: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`).
2. For the WebSocket sketch, install **WebSockets** by Markus Sattler from the Library Manager.
3. Open the sketch and replace `YOUR_WIFI_NAME` and `YOUR_WIFI_PASSWORD` with your **2.4 GHz** network. Don't commit your real credentials.
4. Select **ESP32 Dev Module** and the board's COM port, then upload. Hold **BOOT** if it hangs at "Connecting...".
5. Open Serial Monitor at **115200** baud, press **EN**, and note the IP address.
6. Open that IP on a phone on the same network. Test with the wheels off the ground first.

## Debugging story (short version)

The full write-up, with all ten problems and their fixes, is in [`docs/JOURNEY.md`](docs/JOURNEY.md) ([PDF](docs/JOURNEY.pdf)). The main ones:

1. **No shared ground.** The car behaved randomly until the L298N and ESP32 grounds were tied together.
2. **The car couldn't turn.** One L298N channel drove the front pair and the other the back pair. I moved two motors between output blocks, with extension wires, so each channel drives one side. No amount of code could fix that.
3. **One side spinning backwards.** I fixed this in code with the `INVERT_B` switch.
4. **A miswired pin.** A test sketch that turned on IN1 to IN4 one at a time for 3 seconds each found it faster than reading code.
5. **About 6 seconds of lag.** HTTP connections stayed open and commands piled up. Closing connections and sending one command at a time helped, and switching to WebSockets fixed it.
6. **"Backward does nothing."** The backward button was below the fold on the phone, and the square I was pressing was stop. I redesigned the page to fit on one screen.

## Lessons learned

- Always share a ground between the motor driver and the microcontroller.
- Test each wire on its own before you debug the code.
- Some faults are wiring (which motors share a channel) and some are code (which way a side spins). Know which is which before changing anything.
- Serial prints such as `cmd a=0 b=0` show quickly whether the problem is the phone page or the car.
- Latency has causes you can find and remove, one at a time.

## Next steps

- PWM speed control on ENA and ENB.
- An LM2596 buck converter for a steadier 5 V under motor load.
- A PCB version (see [esp32-cam-car-pcb](https://github.com/diegomorales132/esp32-cam-car-pcb)) and an ESP-IDF rewrite (see [esp32-idf-wifi-car](https://github.com/diegomorales132/esp32-idf-wifi-car)).

## License

[MIT](LICENSE)
