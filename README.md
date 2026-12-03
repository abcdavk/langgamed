# Arduino Piezo Shield Firmware for Langgam

This project is firmware for an Arduino Uno piezo shield designed to work alongside the [Langgam app](https://github.com/abcdavk/langgam-app). The app sends a numeric sequence to the board, and the firmware runs the Play game using the shield's piezo sensors and LEDs.

## Langgam app compatibility

USB serial communication is supported on Android with a USB OTG cable. It requires a native Android development build; Expo Go, iOS, and web are not supported. Build the Android app with `npx expo run:android` or an EAS development build. In the app, open the **Hubungkan** tab to scan for the board and grant USB access.

## Serial protocol

- The firmware communicates over USB serial at **9600 baud** (`Serial.begin(9600)`).
- Send sequence values in quoted, comma-separated chunks of 1-32 integers from 1 to 7:

  ```text
  sequence "3,4,7,2,3"
  seqappend "1,6,2"
  seqplay
  ```

- `sequence` replaces the buffered sequence; `seqappend` adds a chunk without clearing it. The combined sequence is limited to 128 values, and an append that exceeds this limit is rejected without changing the buffer.
- `seqplay` starts the game using all buffered values. The buffer remains available afterward until replaced by another `sequence` command.
- The firmware starts processing each command when it receives a newline. Each value must be a single digit from 1 to 7; spaces inside the quoted sequence are not accepted.
- Game progress, sensor results, and invalid-input errors are reported over serial. After each game, the firmware sends `ERROR_COUNT:<number>` with the number of wrong presses for that game, including `ERROR_COUNT:0` when there were none.

## Game and hardware

- Piezo sensors are connected to analog pins A0-A5; LEDs are connected to digital pins 7-2 in corresponding order.
- Values 1-6 select the matching sensor and LED. Value 7 uses the same sensor and LED as value 1 (A0 and digital pin 7).
- For each value, the matching LED lights while the firmware waits for a piezo reading above 400. A correct press reports `CORRECT!`; a different sensor reports `WRONG!` and blinks all LEDs twice before the game continues.

## Development

Run this command so that the code editor recognizes the library.

```sh
pio run -t compiledb
```

## Build and upload

The project is configured for the Arduino Uno with PlatformIO.

```sh
pio run
pio run --target upload
```

To build or upload with sensor diagnostics enabled, use the `uno-debug` environment. Debug output includes sensor readings every 500 ms while waiting for a press (when the serial output buffer has room), plus readings that cross the piezo threshold.

```sh
pio run -e uno-debug
pio run -e uno-debug --target upload
```

Use `uno-debug-piezo` to monitor piezo vibrations. When a sensor reading crosses the threshold, its sensor number and reading are printed, and its corresponding LED stays on while the reading remains above the threshold.

```sh
pio run -e uno-debug-piezo
pio run -e uno-debug-piezo --target upload
```

Use `uno-debug-led` to cycle through the LEDs, lighting each one for 500 ms and reporting the active LED over serial.

```sh
pio run -e uno-debug-led
pio run -e uno-debug-led --target upload
```
