# Environment Monitor (ESP32)

Simple ESP32 project for learning:
- Green LED on GPIO 23 (button-controlled toggle)
- Push button on GPIO 18 (internal pull-up)
- Mock temperature/humidity sensor (logged every second)

## Hardware (Wokwi)
- ESP32-DevKitC v4
- LED (green) + 220 Ω resistor on GPIO 23
- Push button on GPIO 18 (to GND)

## Build
```bash
idf.py set-target esp32
idf.py build
```

## Run (simulator)
Open in Wokwi; it uses `wokwi.toml` to load `build/flasher_args.json`.

## Run (real board)
```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

## Notes
- Sensor values are mock (25.0 °C / 60.0 %) for learning.
- LED toggles on each button press.
- No external components required.
```