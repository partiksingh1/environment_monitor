# Environment Monitor — Complete Project Guide

> A beginner-friendly, end-to-end explanation of everything in this repository.
> Written so you can understand it, and rebuild it yourself next time.

---

## 1. What This Project Is

This is a small **embedded firmware** project for an **ESP32** microcontroller.
Right now it does one simple thing:

- A **green LED** (on GPIO 23) turns **ON** while a **push button** (on GPIO 18) is being pressed, and turns **OFF** when released.

In other words: **button-controlled LED**. The project name "environment_monitor" suggests this is a starter scaffold you'll later grow into a real environment monitor (temperature/humidity/etc.), but the current code is the foundation: GPIO input + GPIO output + a clean driver structure.

**Hardware (simulated in Wokwi):**
- Board: ESP32-DevKitC v4
- LED (green) on GPIO 23, with a 220 Ω resistor in series
- Push button on GPIO 18, wired to GND (uses the ESP32's internal pull-up resistor)

**Software stack:**
- Framework: **ESP-IDF** (Espressif IoT Development Framework) v6.1.1
- Target chip: **ESP32** (Xtensa architecture)
- Language: **C**
- Build system: **CMake** (driven by ESP-IDF's `idf.py`)
- RTOS: **FreeRTOS** (bundled with ESP-IDF)
- Simulator: **Wokwi**
- Dev environment: **VS Code** + ESP-IDF extension, optionally a **devcontainer**

---

## 2. The Big Picture (How Everything Connects)

```
┌─────────────────────────────────────────────────────────────┐
│  Your code (C)                                              │
│  ┌──────────┐  ┌──────────────┐  ┌──────────────────────┐   │
│  │ main.c   │─▶│ led_driver   │  │ button_driver        │   │
│  │ (app     │  │ .c / .h     │  │ .c / .h             │   │
│  │  logic)  │─▶│             │  │                      │   │
│  └──────────┘  └──────┬───────┘  └──────────┬───────────┘   │
│                       │                      │              │
│  ┌────────────────────┴──────────────────────┴───────────┐  │
│  │  ESP-IDF APIs: driver/gpio.h, esp_err.h, esp_log.h   │  │
│  │  FreeRTOS: task.h (vTaskDelay)                        │  │
│  └────────────────────┬──────────────────────────────────┘  │
│                       │                                     │
│  ┌────────────────────┴──────────────────────────────────┐  │
│  │  ESP-IDF framework (compiled into firmware)           │  │
│  └────────────────────┬──────────────────────────────────┘  │
│                       │                                     │
│  ┌────────────────────┴──────────────────────────────────┐  │
│  │  Toolchain (xtensa-esp32-elf-gcc) + CMake + idf.py    │  │
│  └────────────────────┬──────────────────────────────────┘  │
│                       │                                     │
│  ┌────────────────────┴──────────────────────────────────┐  │
│  │  Output: build/environment_monitor.elf + .bin          │  │
│  └────────────────────┬──────────────────────────────────┘  │
│                       │                                     │
│  ┌────────────────────┴──────────────────────────────────┐  │
│  │  Flash to ESP32  OR  run in Wokwi simulator           │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

**Data flow at runtime:**
1. `app_main()` (entry point) creates two structs: one LED, one button.
2. It initializes both drivers (configures GPIO pins).
3. It enters an infinite loop:
   - Read button state → `button_pressed` (true/false)
   - If pressed → turn LED ON, else → turn LED OFF
   - Sleep 20 ms (`vTaskDelay`) so the CPU isn't 100% busy.

---

## 3. Repository File Tree

```
environment_monitor/
├── CMakeLists.txt                 # Top-level project CMake file (boilerplate)
├── main/                          # The "main" component (your app code)
│   ├── CMakeLists.txt             # Registers source files of this component
│   ├── main.c                     # Application entry point (app_main)
│   ├── led_driver.h               # LED driver public interface (struct + prototypes)
│   ├── led_driver.c               # LED driver implementation
│   ├── button_driver.h            # Button driver public interface
│   └── button_driver.c            # Button driver implementation
├── diagram.json                   # Wokwi wiring diagram (virtual hardware)
├── wokwi.toml                     # Tells Wokwi where the firmware is
├── sdkconfig                      # Generated ESP-IDF configuration (menuconfig output)
├── sdkconfig.old                  # Backup of previous sdkconfig
├── .clangd                        # clangd (language server) compile-flag tweaks
├── .gitignore                     # Ignores build/, sdkconfig, etc.
├── .devcontainer/                 # Docker dev environment
│   ├── Dockerfile
│   └── devcontainer.json
├── .vscode/                       # VS Code settings
│   ├── settings.json
│   ├── c_cpp_properties.json
│   └── launch.json
└── build/                         # Generated build artifacts (gitignored)
```

---

## 4. File-by-File Explanation

### 4.1 `CMakeLists.txt` (root)

```cmake
cmake_minimum_required(VERSION 3.22)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(environment_monitor)
```

- `cmake_minimum_required` — CMake version requirement.
- `include(...project.cmake)` — pulls in ESP-IDF's project machinery. This line is **mandatory and must be in this exact order**.
- `project(environment_monitor)` — declares the project name. This name becomes the output binary name (`environment_monitor.elf`, `environment_monitor.bin`).

This file is almost identical in every ESP-IDF project. You rarely edit it.

### 4.2 `main/CMakeLists.txt`

```cmake
idf_component_register(
    SRCS
        "main.c"
        "led_driver.c"
        "button_driver.c"
    INCLUDE_DIRS
        "."
)
```

- `idf_component_register` — tells ESP-IDF which source files belong to the "main" component and where its headers live.
- `SRCS` — list of `.c` files to compile. **If you add a new `.c` file, you must add it here**, otherwise it won't be compiled.
- `INCLUDE_DIRS "."` — the `main/` folder itself is on the include path, so `#include "led_driver.h"` resolves.

**Beginner tip:** Forgetting to register a new `.c` file here is the #1 reason "undefined reference" errors happen.

### 4.3 `main/main.c` — Application Entry Point

```c
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "led_driver.h"
#include "button_driver.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    led_driver_t status_led = { .pin = GPIO_NUM_23, .initialized = false };
    button_driver_t user_button = { .pin = GPIO_NUM_18, .initialized = false };

    ESP_ERROR_CHECK(led_driver_init(&status_led));
    ESP_ERROR_CHECK(button_driver_init(&user_button));

    bool button_pressed = false;
    ESP_LOGI(TAG, "Button-controlled LED started");

    while (1)
    {
        ESP_ERROR_CHECK(button_driver_is_pressed(&user_button, &button_pressed));
        if (button_pressed)
            ESP_ERROR_CHECK(led_driver_turn_on(&status_led));
        else
            ESP_ERROR_CHECK(led_driver_turn_off(&status_led));
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
```

Key concepts:
- **`app_main`** is the ESP-IDF entry point (like `main()` in normal C). It runs as a FreeRTOS task.
- **Structs with designated initializers** (`.pin = ...`) create driver objects. Each driver holds its own state (pin + initialized flag).
- **`ESP_ERROR_CHECK(...)`** — macro that checks an `esp_err_t` return code; if it's not `ESP_OK`, it logs and aborts. Use it for init calls you can't recover from.
- **`ESP_LOGI(TAG, ...)`** — prints an info-level log line over serial (UART0 @ 115200 baud). `TAG` labels the line.
- **`while(1)`** — infinite loop, standard in embedded (no OS to return to).
- **`vTaskDelay(pdMS_TO_TICKS(20))`** — FreeRTOS delay of 20 ms. `pdMS_TO_TICKS` converts milliseconds to RTOS ticks (100 Hz → 1 tick = 10 ms, so 20 ms ≈ 2 ticks). This yields the CPU and keeps the loop from spinning.

### 4.4 `main/led_driver.h` — LED Driver Interface

```c
#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include "driver/gpio.h"
#include "esp_err.h"
#include <stdbool.h>

typedef struct { gpio_num_t pin; bool initialized; } led_driver_t;

esp_err_t led_driver_init(led_driver_t *led);
esp_err_t led_driver_turn_on(led_driver_t *led);
esp_err_t led_driver_turn_off(led_driver_t *led);

#endif
```

- **Include guard** (`#ifndef ... #define ... #endif`) prevents double-inclusion.
- **`led_driver_t`** struct encapsulates everything about one LED: which GPIO pin, and whether it's initialized.
- **Function prototypes** declare the public API. The `.c` file implements them.
- Design pattern: **opaque-ish driver object** — you pass a pointer to the struct; the driver mutates it. This keeps `main.c` clean and makes the driver reusable for multiple LEDs.

### 4.5 `main/led_driver.c` — LED Driver Implementation

```c
esp_err_t led_driver_init(led_driver_t *led) {
    if (led == NULL) return ESP_ERR_INVALID_ARG;

    gpio_config_t config = {0};
    config.pin_bit_mask = (1ULL << led->pin);   // select this GPIO
    config.mode = GPIO_MODE_OUTPUT;              // output
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;        // no interrupts

    esp_err_t result = gpio_config(&config);
    if (result != ESP_OK) return result;

    led->initialized = true;
    return gpio_set_level(led->pin, 0);          // start OFF
}
```

- **`gpio_config_t`** is ESP-IDF's struct for configuring a GPIO (or group of GPIOs via bitmask).
- **`1ULL << led->pin`** — builds a 64-bit bitmask with the bit for this pin set. `ULL` = unsigned long long, needed because GPIO numbers can be > 31.
- **`GPIO_MODE_OUTPUT`** — pin drives voltage (for the LED).
- Pull-ups/downs disabled — output pins don't need them.
- After config, `initialized = true` flips the state flag so later calls know init happened.
- **`gpio_set_level(pin, 0)`** drives the pin LOW → LED off initially (active-high wiring: LED anode → resistor → GPIO, cathode → GND).

`turn_on`/`turn_off`:
```c
esp_err_t led_driver_turn_on(led_driver_t *led) {
    if (led == NULL || !led->initialized) return ESP_ERR_INVALID_STATE;
    return gpio_set_level(led->pin, 1);   // HIGH → LED on
}
```
- Guard: if not initialized, return `ESP_ERR_INVALID_STATE` instead of touching hardware. Defensive programming.

### 4.6 `main/button_driver.h` / `button_driver.c` — Button Driver

Header mirrors the LED driver shape. Implementation:

```c
esp_err_t button_driver_init(button_driver_t *button) {
    if (button == NULL) return ESP_ERR_INVALID_ARG;

    gpio_config_t config = {0};
    config.pin_bit_mask = (1ULL << button->pin);
    config.mode = GPIO_MODE_INPUT;        // read voltage
    config.pull_up_en = GPIO_PULLUP_ENABLE;   // internal pull-up
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    esp_err_t result = gpio_config(&config);
    if (result != ESP_OK) return result;
    button->initialized = true;
    return ESP_OK;
}
```

- **`GPIO_MODE_INPUT`** — pin reads voltage.
- **`GPIO_PULLUP_ENABLE`** — enables the ESP32's internal ~45 kΩ pull-up resistor between the pin and 3.3 V. This means when the button is **not** pressed, the pin reads HIGH (1). When pressed (button connects pin to GND), it reads LOW (0).

`button_driver_is_pressed`:
```c
int level = gpio_get_level(button->pin);
*pressed = (level == 0);   // active-low: LOW means pressed
```

- **Active-low logic**: because of the pull-up, "pressed" = pin LOW. The driver hides this detail from `main.c`, which just gets a clean `bool pressed`.

### 4.7 `diagram.json` — Wokwi Wiring

This is the virtual hardware layout for the Wokwi simulator. It declares parts (ESP32 board, green LED, 220 Ω resistor, blue pushbutton) and connections:

- `esp:23 → r1:1 → led1:A` (GPIO 23 through resistor to LED anode)
- `led1:C → esp:GND.1` (LED cathode to ground)
- `button1:1.l → esp:18` (button to GPIO 18)
- `button1:2.l → esp:GND.1` (other button leg to ground)

So the LED is wired active-high (GPIO HIGH → LED on) and the button is wired active-low (pressed → pin pulled to GND), matching the code's assumptions.

### 4.8 `wokwi.toml`

```toml
[wokwi]
version = 1
firmware = 'build/flasher_args.json'
elf = 'build/environment_monitor.elf'
```

Tells Wokwi where to find the compiled firmware. `flasher_args.json` is generated by the build and lists the binaries + flash offsets.

### 4.9 `sdkconfig` / `sdkconfig.old`

Generated by ESP-IDF's `menuconfig` (or defaults). Contains ~thousands of `CONFIG_*` macros controlling the framework (target chip, console UART, FreeRTOS tick rate, log levels, etc.). Key ones for this project:
- `CONFIG_IDF_TARGET="esp32"`
- `CONFIG_ESP_CONSOLE_UART_NUM=0` (logs on UART0)
- `CONFIG_ESP_CONSOLE_UART_BAUDRATE=115200`
- `CONFIG_FREERTOS_HZ=100` (100 ticks/sec → 10 ms/tick)

`sdkconfig.old` is the previous version (backup). Both are gitignored (regenerated).

### 4.10 `.clangd`

```yaml
CompileFlags:
    Remove: [-f*, -m*]
```

clangd (the C language server) chokes on ESP-IDF's GCC-specific flags (`-f...`, `-m...`). This tells clangd to drop them so IntelliSense works. Without it, VS Code shows false errors.

### 4.11 `.devcontainer/`

- `Dockerfile`: based on `espressif/idf:latest`, installs `udev`, sources the IDF export script in `.bashrc`.
- `devcontainer.json`: VS Code devcontainer config — uses the Dockerfile, runs privileged (needed for USB device access), installs ESP-IDF extensions.

Purpose: lets you build/flash on any machine with Docker, no local ESP-IDF install.

### 4.12 `.vscode/`

- `settings.json`: ESP-IDF extension config — activation mode, build path (`build/`), target `esp32`, clangd path/args pointing at `build/compile_commands.json`.
- `c_cpp_properties.json`: IntelliSense config using the build's `compile_commands.json`.
- `launch.json`: debug attach config (Eclipse CDT GDB adapter).

### 4.13 `.gitignore`

Standard ESP-IDF gitignore: ignores `build/`, `sdkconfig`, `sdkconfig.old`, `managed_components/`, `compile_commands.json`, OS files, etc. Keeps the repo clean of generated artifacts.

### 4.14 `build/` (generated, gitignored)

Contains: compiled objects, `environment_monitor.elf`, `.bin`, `flasher_args.json`, `compile_commands.json`, CMake cache, etc. This is what gets flashed / run in Wokwi. Regenerated by `idf.py build`.

---

## 5. How the Build Works (Step by Step)

1. `idf.py set-target esp32` (once) — sets target, generates sdkconfig.
2. `idf.py build`:
   - CMake configures using root `CMakeLists.txt` + ESP-IDF project cmake.
   - `main/CMakeLists.txt` registers `main.c`, `led_driver.c`, `button_driver.c`.
   - Compiler: `xtensa-esp32-elf-gcc` compiles each `.c` to `.o`.
   - Linker produces `build/environment_monitor.elf`.
   - `esptool.py`/idf tools create `environment_monitor.bin` and `flasher_args.json`.
   - `compile_commands.json` written for clangd/IntelliSense.
3. Flash: `idf.py -p /dev/ttyUSB0 flash` (real hardware) — writes bootloader + partition table + app.
4. Monitor: `idf.py monitor` — opens serial console @ 115200.
5. Wokwi: reads `wokwi.toml` → loads `build/flasher_args.json` + `.elf` → simulates.

---

## 6. Key Embedded Concepts Used

| Concept | Where | Explanation |
|---|---|---|
| GPIO output | `led_driver.c` | Pin drives voltage to light LED |
| GPIO input | `button_driver.c` | Pin reads voltage from button |
| Internal pull-up | `button_driver_init` | Keeps pin HIGH when button open; pressed → LOW |
| Active-low button | `button_driver_is_pressed` | Pressed = level 0 |
| Active-high LED | `led_driver_turn_on` | On = level 1 |
| `esp_err_t` | everywhere | ESP-IDF error code type; `ESP_OK` = success |
| `ESP_ERROR_CHECK` | `main.c` | Abort on error |
| `ESP_LOGI` | `main.c` | Serial logging |
| FreeRTOS task | `app_main` runs as one | `vTaskDelay` yields CPU |
| `pdMS_TO_TICKS` | `main.c` loop | ms → RTOS ticks |
| Struct driver pattern | both drivers | Encapsulates pin + state; reusable |
| Include guards | `.h` files | Prevent double include |
| Bitmask GPIO config | drivers | `1ULL << pin` selects pin(s) |

---

## 7. How to Rebuild This Yourself (From Scratch)

1. **Install ESP-IDF** (v5.x+). Set `IDF_PATH`. Source `export.sh`.
2. **Create project folder** with root `CMakeLists.txt` (the 5 boilerplate lines + `project(name)`).
3. **Create `main/` folder** with `main/CMakeLists.txt` registering your sources.
4. **Write drivers**: for each peripheral (LED, button, sensor...):
   - A `.h` with an include guard, a struct, and prototypes.
   - A `.c` implementing init + operations, with NULL/initialized guards, returning `esp_err_t`.
5. **Write `main.c`**: include drivers, define `TAG`, implement `app_main`, init, loop with `vTaskDelay`.
6. **Configure pins** to match your wiring (here: LED GPIO 23, button GPIO 18).
7. **Build**: `idf.py set-target esp32 && idf.py build`.
8. **Simulate** (Wokwi): create `diagram.json` matching your wiring + `wokwi.toml` pointing at build artifacts. Or **flash** to real board.
9. **Iterate**: add sensors → new driver files → register in `main/CMakeLists.txt` → use in `main.c`.

---

## 8. Common Pitfalls (Beginner Notes)

- **Forgot to register a `.c` file** in `main/CMakeLists.txt` → "undefined reference" at link time.
- **Wrong pin numbers** between code and wiring → nothing happens.
- **Button logic inverted**: with a pull-up, pressed = LOW. If you wire the button to 3.3 V instead of GND, logic flips.
- **Missing `vTaskDelay`** → watchdog timer resets the chip (task never yields).
- **LED won't light**: check resistor orientation? Resistor has no polarity; LED does (anode longer leg → GPIO side).
- **`ESP_ERROR_CHECK` on a failing init** aborts boot — check serial log.
- **IntelliSense errors in VS Code**: ensure `build/compile_commands.json` exists (build once) and clangd path is set.

---

## 9. Suggested Next Steps (to grow into "environment monitor")

- Add a DHT22/BME280 sensor driver (new `sensor_driver.h/.c`, register in CMake).
- Read temperature periodically in the main loop; log via `ESP_LOGI`.
- Replace the LED with status patterns (blink on error).
- Add Wi-Fi + send readings to a server (ESP-IDF `esp_wifi`, `esp_http_client`).
- Use FreeRTOS tasks: one task for sampling, one for networking, with a queue between them.

---

## 10. Quick Reference: Commands

```bash
# one-time
idf.py set-target esp32

# build
idf.py build

# clean rebuild
idf.py fullclean && idf.py build

# flash + monitor (real board)
idf.py -p /dev/ttyUSB0 flash monitor

# monitor only
idf.py monitor

# configure (interactive)
idf.py menuconfig
```

---

*This guide was generated from the repository contents. Every claim maps to a file shown above.*