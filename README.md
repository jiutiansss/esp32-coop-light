# 鸡舍灯 · ESP32 Coop Light Timer

An original ESP32 project: a light timer for a chicken coop, with a light sensor so the lamp only runs when it is actually dark.

## What it does

- NTP time (Asia/Shanghai), lights on 17:30–21:00 by default.
- A photoresistor (LDR) checks darkness: if it is already bright, the lamp stays off even inside the time window.
- A manual button toggles the lamp for 30 minutes, overriding the schedule.
- A red LED shows the lamp state. Serial logs every on/off change with a reason.
- If Wi-Fi fails, it falls back to a built-in schedule based on uptime, and keeps working.

## Hardware

ESP32 dev board, relay module (5 V, active LOW), 12 V lamp or bulb, LDR + 10k resistor (voltage divider to GPIO 34), push button to GPIO 0, red LED to GPIO 2.

## Build

Arduino IDE 2.x, `esp32` board package. No extra libraries — only WiFi and time. Open `src/coop-light.ino`, set Wi-Fi, upload at 115200.

## Files

- `src/coop-light.ino` — whole firmware, commented in Chinese.
- `docs/wiring.md` — wiring and safety notes (mains is dangerous: keep the relay wiring in a closed box, do not touch live wires).

## License

MIT.
