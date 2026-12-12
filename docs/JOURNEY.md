# ESP32 WiFi Car: the journey

A phone-controlled 4-wheel car: ESP32 board + L298N motor driver + battery. The phone opens a web page served by the ESP32 and drives the car over WiFi. This is what we built, what went wrong, and how each problem was fixed.

## Final result

- Forward, backward, left and right all work from a phone page on the same WiFi.
- The page fits on one screen. There is no stop button: letting go of a button stops the car.
- Battery-only power: the L298N 5V output powers the ESP32.
- Code: `esp32_wifi_car/esp32_wifi_car.ino` (plain web requests) and `esp32_wifi_car_ws/esp32_wifi_car_ws.ino` (WebSockets, lowest latency; needs the "WebSockets" library by Markus Sattler).

## Final wiring

ESP32 expansion board to L298N (use the **S** pin of each GPIO):

| Wire color | ESP32 GPIO | L298N |
|---|---|---|
| Gray | 21 | ENA |
| Green | 19 | IN1 |
| Yellow | 18 | IN2 |
| Orange | 17 | IN3 |
| Red | 16 (RX2) | IN4 |
| Orange | 4 | ENB |

Power and ground:
- L298N **5V** to ESP32 **5V**.
- L298N **GND** to ESP32 **GND**, in the same screw terminal as the battery ground (shared ground is required).
- Battery + to the L298N 12V terminal.

Motors: the two **left** motors share one L298N motor block and the two **right** motors share the other, so each block drives one side of the car. Two motors had to move between blocks, with extension wires, because the wires were too short.

## Code settings that matter

- `INVERT_A = false`, `INVERT_B = true`. Channel A drives the left wheels (IN1 forward, IN2 back). Channel B drives the right wheels, which are wired the opposite way (IN3 back, IN4 forward). If a side spins the wrong way, flip its switch instead of swapping wires.
- `WiFi.setSleep(false)`: keeps the WiFi radio awake to cut delay.
- Failsafe: the car stops if the phone stops sending commands.

## Timeline of problems and fixes

1. **Wrong power wiring.** The car first ran with the ESP32 on USB and the L298N on the battery, with no shared ground. It seemed to work but was unreliable. Fix: connect L298N GND to ESP32 GND. Two wires in one screw terminal is fine if both are firmly gripped.
2. **Battery-only power.** With USB unplugged the ESP32 stayed off. Fix: L298N 5V to ESP32 5V. Do not use the V pins in the S/V/G rows for this. While USB is plugged in for programming, unplug the 5V wire so the two supplies are not connected.
3. **Page would not load.** The IP can change after a restart. Fix: read the IP in Serial Monitor at 115200 baud, and make sure the phone is on the same 2.4 GHz WiFi.
4. **Latency of about 6 seconds.** Causes: the web server kept connections open, and the page sent a new command every 150 ms, so they piled up. Fixes: `Connection: close` on responses, the page waits for an answer before sending the next command, and WiFi sleep is off.
5. **Wheels in the wrong directions.** One channel's motors are wired the opposite way from the other. Fix: `INVERT_B = true` in code.
6. **Car could not turn.** One L298N channel drove the front pair and the other the back pair. A car needs one channel per side. Fix: move two motors between blocks so the left motors share one block and the right motors share the other. Code cannot fix this.
7. **One side kept running by itself.** An orange wire was in GPIO 16 where it did not belong, so IN3 and IN4 were mixed up. Fix: re-check every wire against its pin. A one-pin-at-a-time test sketch (IN1 to IN4, 3 seconds each) confirmed that all four inputs worked: IN1 left forward, IN2 left back, IN3 right back, IN4 right forward.
8. **Buttons still wrong.** The board was running older code. Fix: re-upload the latest sketch.
9. **"Backward does nothing."** It was a page problem, not wiring. The square button was stop and the backward arrow was below the screen, so it needed a scroll. Fix: a new layout that fits one screen with no stop button.
10. **Lower latency.** The WebSocket version keeps one connection open, so button presses arrive almost immediately. Diego's verdict after switching: "the difference is massive, it feels like controlling an actual car."

## Takeaway

This was a first project. No perfboard or extra soldering was needed: an expansion board, jumper wires, an L298N and a battery were enough.

## Lessons

- Always share a ground between the motor driver and the ESP32.
- Test each wire alone before debugging the code. The one-pin test found the real problem.
- Wheel direction is easier to fix in code (the `INVERT` switches) than with wires. Which motors share a block can only be fixed with wires.
- Serial Monitor prints (like `cmd a=0 b=0`) show quickly whether the problem is the phone page or the car.

## Possible next steps

- LM2596 step-down module for a steadier 5V for the ESP32 when the motors load the battery.
- PWM speed control on ENA and ENB (currently full speed).
- A proper PCB for the car.
