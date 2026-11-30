# Arduino Piezo Shield Firmware for Langgam

This project is firmware for an Arduino Uno piezo shield designed to work alongside the [Langgam app](https://github.com/abcdavk/langgam-app). The app sends a numeric sequence to the board, and the firmware runs the Play game using the shield's piezo sensors and LEDs.

## Langgam app compatibility

USB serial communication is supported on Android with a USB OTG cable. It requires a native Android development build; Expo Go, iOS, and web are not supported. Build the Android app with `npx expo run:android` or an EAS development build. In the app, open the **Hubungkan** tab to scan for the board and grant USB access.

## Serial protocol

- The firmware communicates over USB serial at **9600 baud** (`Serial.begin(9600)`).
- Send a non-empty array of integers from 1 to 7, for example:

  ```text
  [3, 4, 7, 2, 3]
  ```

- The firmware accepts up to 32 values and optional spaces or tabs. It starts processing when it receives `]` or a newline.
- The array is the only data the firmware processes. Metadata such as `id`, `title`, `createdAt`, and `lyrics`, as well as `chords.position`, is ignored.
- Game progress, sensor results, and invalid-input errors are reported over serial.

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
