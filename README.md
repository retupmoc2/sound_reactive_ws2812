# Sound-Reactive WS2812 Meter
This is a PlatformIO / VS Code project for driving a WS2812/WS2812B LED strip from ambient sound using an ESP32-S3 board and a MAX4466 analog microphone module. Other ESP32 variants should work, and platformio.ini includes a few alternatives.

It's a pretty simple project written by ChatGPT and me. I described what I wanted, and it generated great starting code in less than 2 minutes. I took that output, began tweaking it, and it's working pretty well in my limited testing.

## Features

- **Proportional audio level meter display** — Displays sound levels as a proportional bar graph on the LED strip:
  - Low levels light the first part of the strip green
  - Medium levels extend into the yellow region
  - High levels extend into the red region
  - The number of lit LEDs is proportional to the current normalized sound level

- **Automatic gain control (AGC)** — Adapts to room noise levels instead of requiring a fixed maximum sound value. The firmware tracks a "noise floor" (quiet-room baseline) and dynamically adjusts the sensitivity range

- **Adjustable noise gate** — Optional potentiometer-based control to filter out background noise and prevent unwanted LED activity at low volumes (can be disabled if not using a potentiometer)

- **Volume smoothing** — Configurable exponential smoothing prevents LED flicker for natural-looking transitions

- **Serial debug output** — Detailed telemetry including peak-to-peak values, noise floor estimates, signal levels, and normalized output for troubleshooting

---

## Hardware used by the current configuration

- Waveshare ESP32-S3 Zero / ESP32-S3 N4R2 style board
- WS2812 / WS2812B LED strip
- MAX4466 electret microphone amplifier module like [this](https://www.amazon.com/Electret-Microphone-Amplifier-Adjustable-Breakout/dp/B08N4FNFTR/ref=dp_prsubs_d_sccl_1/147-8424871-1161968?pd_rd_w=1rWdm&content-id=amzn1.sym.3a248209-0a95-45f5-9012-fc980e70d248&pf_rd_p=3a248209-0a95-45f5-9012-fc980e70d248&pf_rd_r=1WK9ASABKYDYR8WSF179&pd_rd_wg=skYRg&pd_rd_r=fec5d035-9bca-4168-9117-071880573137&pd_rd_i=B08N4FNFTR&psc=1)
- External 5V supply for the LED strip, if powering more than a few LEDs
- Common ground between the ESP32 board, LED strip supply, and microphone module

Recommended LED strip protection:

- 330–470 ohm resistor in series with the WS2812 data line
- 1000 uF electrolytic capacitor across LED strip +5V and GND near the strip input
- A 74AHCT125 or 74HCT245 level shifter if the strip is unreliable from a 3.3V ESP32 data signal

I haven't had a need for a level shifter with any of the strips I've ever used, but your mileage may vary. I have used BTR LEDs almost exclusively.

---

## Default wiring

The current pin definitions are in [include/AppConfig.h](include/AppConfig.h).

| ESP32-S3 pin | Connection | Notes |
|---|---|---|
| GPIO5 | WS2812 DIN | Preferably through a 330–470 ohm resistor |
| GPIO13 | MAX4466 OUT | Microphone audio signal (ADC-capable) |
| GPIO12 | Potentiometer output | For adjustable noise gate (optional) |
| 3.3V | MAX4466 VCC | Microphone power |
| GND | MAX4466 GND | Microphone ground |
| 5V external supply + | WS2812 +5V | LED strip power |
| External supply GND | WS2812 GND and ESP32 GND | Shared ground |

Important wiring notes:

- DO NOT power an LED strip with more than a few LEDs from the ESP32 board's 5V pin — use an external 5V supply with adequate current capacity. Adafruit has an excellent guide [here](https://cdn-learn.adafruit.com/downloads/pdf/adafruit-neopixel-uberguide.pdf). 
- The MAX4466 OUT signal should connect only to the ADC input pin (GPIO13).
- The WS2812 DIN signal should connect only to the LED data pin (GPIO5).
- The ESP32, microphone module, and LED strip power supply must share ground.
- If using an adjustable noise gate, connect a potentiometer to GPIO12 (0–3.3V range).

---

## LED behavior

The strip is treated as a fixed-color proportional bar graph.

The color zones are based on LED position:

- First third: green
- Middle third: yellow
- Last third: red

The number of lit LEDs is based on the current normalized sound level.

For example, with 60 LEDs and if the ambient sound level reaches a calculated value of 80%:

```text
48 LEDs lit total (80% * 60)
20 green
20 yellow
8 red
12 off
```

For a 10 LED test strip, full scale (100% sound level) should display approximately:

```text
LEDs 1-4   green
LEDs 5-7   yellow
LEDs 8-10  red
```

---

## Automatic Gain Control (AGC)

The firmware samples the microphone output for a short window (default 20 ms) and calculates a peak-to-peak value. It then tracks two moving values that adapt during runtime:

1. **Noise floor** — the quiet-room baseline peak-to-peak value, which learns how quiet the environment is
2. **Signal max** — the current loud reference above the noise floor, which learns how loud typical sounds are

### AGC Algorithm

The normalized LED level is calculated conceptually like this:

```
signal = max(0, peakToPeak - noiseFloor - noiseGate)
normalizedLevel = signal / signalMax
```

### Tuning AGC Behavior

All AGC parameters are configurable in [include/AppConfig.h](include/AppConfig.h):

- **NOISE_FLOOR_DECAY_WHEN_QUIETER** — How quickly the noise floor estimate drops when the room gets quieter (default: 0.02). Larger values track quieter rooms faster.
- **NOISE_FLOOR_RISE_WHEN_LOUDER** — How slowly the noise floor estimate rises when the room gets louder (default: 0.0008). Smaller values prevent loud sounds from being mistaken for silence.
- **AGC_ATTACK** — How quickly the signal max rises for louder sounds (default: 0.25). Larger values make the display more responsive to peaks.
- **AGC_RELEASE** — How slowly the signal max falls (default: 0.004). Smaller values keep the display useful as the room quiets.
- **AGC_MIN_SIGNAL_MAX** — Minimum signal span above noise floor (default: 120.0). Prevents tiny movements from expanding to full scale.
- **VOLUME_SMOOTHING** — Exponential smoothing factor (default: 0.30). Larger values are more responsive; smaller values create smoother transitions.

---

## Noise Gate Threshold

The firmware includes an optional adjustable noise gate to filter out background noise and control when LEDs begin to light.

### Configuration

In [include/AppConfig.h](include/AppConfig.h):

- **ADJUSTABLE_NOISE_GATE** — Set to `true` to enable potentiometer-based control; `false` to use a fixed threshold
- **NOISE_GATE_ABOVE_FLOOR_DEFAULT** — Fixed noise gate threshold when not using a potentiometer (default: 100.0)
- **NOISE_GATE_ABOVE_FLOOR_MIN** — Minimum noise gate value when potentiometer is used (default: 0.0)
- **NOISE_GATE_ABOVE_FLOOR_MAX** — Maximum noise gate value when potentiometer is used (default: 200.0)
- **NOISE_GATE_ADJUSTMENT_FREQUENCY_MS** — How often to read the potentiometer (default: 500 ms)

### How It Works

When `ADJUSTABLE_NOISE_GATE = true`, the firmware periodically reads an analog potentiometer on GPIO12 and maps its 0–3.3V range to the minimum and maximum thresholds. This allows real-time adjustment of sensitivity without recompiling.

### Using a Potentiometer

To enable adjustable noise gate:

1. Connect a 10k potentiometer to GPIO12 (wiper), 3.3V, and GND
2. Set `ADJUSTABLE_NOISE_GATE = true` in [include/AppConfig.h](include/AppConfig.h)
3. Adjust the potentiometer to control the noise gate threshold in real time
4. Check the Serial Monitor to see the current threshold value (printed every 500 ms)

---

## Timing note

The main loop currently includes a short `delay(1)` after each LED update. Without it, the LEDs are much less stable resulting in flicker and incorrect colors due to the speed at which the loop() function runs. 

You might have to tweak the delay ms for your setup since arbitrary timing adjustments can be hardware-dependent. 

---

## Configuration

All tuning parameters are in [include/AppConfig.h](include/AppConfig.h).

### Hardware Settings

```cpp
static constexpr uint8_t LED_DATA_PIN = 5;
static constexpr uint8_t MIC_ADC_PIN = 13;
static constexpr uint8_t NOISE_GATE_ABOVE_FLOOR_PIN = 12;
static constexpr uint16_t LED_COUNT = 10;
static constexpr uint8_t LED_BRIGHTNESS = 80;
static constexpr uint16_t SAMPLE_WINDOW_MS = 20;
```

### AGC and Sensitivity Settings

```cpp
static constexpr float AGC_INITIAL_NOISE_FLOOR = 25.0f;
static constexpr float AGC_INITIAL_SIGNAL_MAX = 300.0f;
static constexpr float AGC_MIN_SIGNAL_MAX = 120.0f;
static constexpr float NOISE_FLOOR_DECAY_WHEN_QUIETER = 0.02f;
static constexpr float NOISE_FLOOR_RISE_WHEN_LOUDER = 0.0008f;
static constexpr float AGC_ATTACK = 0.25f;
static constexpr float AGC_RELEASE = 0.004f;
static constexpr float VOLUME_SMOOTHING = 0.30f;
```

### Noise Gate Settings

```cpp
static constexpr float NOISE_GATE_ABOVE_FLOOR_DEFAULT = 100.0f;
static constexpr float NOISE_GATE_ABOVE_FLOOR_MIN = 0.0f;
static constexpr float NOISE_GATE_ABOVE_FLOOR_MAX = 200.0f;
static constexpr bool ADJUSTABLE_NOISE_GATE = false;
static constexpr time_t NOISE_GATE_ADJUSTMENT_FREQUENCY_MS = 500;
```

### Tuning Tips

- **LEDs twitch in quiet room** — Increase `NOISE_GATE_ABOVE_FLOOR_DEFAULT` to filter more background noise
- **Meter jumps to full scale too easily** — Increase `AGC_MIN_SIGNAL_MAX` to require a larger signal span
- **Display reacts too slowly to loud sounds** — Increase `AGC_ATTACK` or decrease `AGC_RELEASE`
- **Display stays compressed after a loud sound** — Increase `AGC_RELEASE`
- **Too much LED flicker** — Increase `VOLUME_SMOOTHING` or `SAMPLE_WINDOW_MS`
- **Strip too bright during testing** — Reduce `LED_BRIGHTNESS`

---

## Serial Debug Output

Open the PlatformIO Serial Monitor at 115200 baud. Debug output looks like this:

```text
peakToPeak=184 floor=31.2 signal=144.8 agcMax=421.6 level=0.344 lit=21/60
```

### Field Descriptions

- `peakToPeak` — raw microphone waveform peak-to-peak value for the sample window
- `floor` — learned quiet-room baseline
- `signal` — sound level above the learned noise floor and noise gate threshold
- `agcMax` — learned full-scale reference (signal max)
- `level` — normalized 0.0 to 1.0 LED level
- `lit` — number of LEDs currently lit out of total

### Adjustable Noise Gate Output

When using an adjustable potentiometer for the noise gate, you'll see additional output:

```text
Raw noise gate potentiometer reading: 2048.0
Adjusted noise gate threshold: 125.4
```

This output appears periodically (every 500 ms by default) and helps you verify the potentiometer is working correctly.

### Enabling Debug Output

Debug output is currently generated by `printDebug()` but not called by default. To enable it, uncomment this line in `loop()` in [src/main.cpp](src/main.cpp):

```cpp
printDebug(peakToPeak, noiseFloor, signalMax, normalizedLevel);
```

Adjust `DEBUG_PRINT_MS` in [include/AppConfig.h](include/AppConfig.h) (default: 250 ms) to change how frequently debug info is printed.

---

## Build and upload

1. Open the project folder in VS Code.
2. Install or open the PlatformIO extension.
3. Connect the ESP32-S3 board.
4. Select the `waveshare_esp32_s3_zero` environment.
5. Build.
6. Upload.
7. Open Serial Monitor at 115200 baud if debugging.

The current `platformio.ini` includes multiple environments. The default is:

```ini
[platformio]
default_envs = waveshare_esp32_s3_zero
```

If your board appears on a different serial port, update or remove this line from the selected environment:

```ini
upload_port = COM7
```

---

## Project notes

The source code is intentionally small:

```text
include/AppConfig.h          Hardware and tuning constants
include/SoundLevelMeter.h    Sound meter class declaration
src/SoundLevelMeter.cpp      ADC sampling and AGC logic
src/main.cpp                 FastLED setup, LED bar drawing, main loop
```
