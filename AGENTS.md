## Project behavior

- Keep the sketch focused on the Play game, with piezo and LED diagnostics available only through the `GAME_DEBUG_PIEZO` and `GAME_DEBUG_LED` build flags. Do not add a menu.
- Receive the game sequence over USB serial at 9600 baud. Initialize with `Serial.begin(9600)` and use `Serial.print` or `Serial.println` for serial output.
- Input is a non-empty array of integers from 1 to 7, for example `[3, 4, 7, 2, 3]`. The sketch accepts up to 32 values, with optional spaces or tabs. A closing `]` starts processing immediately; newline-terminated input is also accepted.
- Report malformed or oversized input over serial. Preserve the Play progress and result messages.

## Logic and hardware

- Piezo sensors use analog pins A0-A5; LEDs use digital pins 7-2, in corresponding sequence order.
- Values 1-6 select the matching sensor and LED. Value 7 aliases value 1 (A0 and the first LED).
- For each value, light its LED, wait for a piezo reading above 400, then turn the LEDs off and pause 300 ms. Poll sensors every 5 ms.
- On the expected piezo press, report `CORRECT!`. On a different piezo press, report `WRONG!` and blink all LEDs twice; continue with the next sequence value.
