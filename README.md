# Button-Controlled Sequential LED (Arduino Uno)

A simple Arduino project where a push button controls a row of 9 LEDs. Each press moves the light to the next LED, creating a sequential "chaser" effect. A long press switches between manual and automatic mode.

## Features

- 9 LEDs on pins D2 to D10
- Single push button with software debounce
- **Short press:** move the light to the next LED (manual mode)
- **Long press (1 second):** toggle automatic chase mode on/off
- Non-blocking timing (uses `millis()`, no `delay()` in the main loop)
- No external resistor needed for the button (uses `INPUT_PULLUP`)

## Hardware

| Part | Quantity | Notes |
|---|---|---|
| Arduino Uno (or compatible) | 1 | |
| LED (any color) | 9 | |
| 220 Ω resistor | 9 | One per LED |
| Push button | 1 | Momentary, normally open |
| Breadboard + jumper wires | 1 set | |

## Wiring

| Component | Arduino Pin |
|---|---|
| LED 1 | D2 |
| LED 2 | D3 |
| LED 3 | D4 |
| LED 4 | D5 |
| LED 5 | D6 |
| LED 6 | D7 |
| LED 7 | D8 |
| LED 8 | D9 |
| LED 9 | D10 |
| Button (one leg) | D12 |
| Button (other leg) | GND |

Each LED is wired as:

```
Arduino pin → 220 Ω resistor → LED anode (long leg, +) → LED cathode (short leg, −) → GND
```

All LED cathodes share a common GND rail. Do not connect an LED without a series resistor.

## Code

```cpp
#define FIRST_LED   2
#define LED_COUNT   9
#define BTN_PIN     12

#define DEBOUNCE_MS    40
#define LONG_PRESS_MS  1000
#define AUTO_STEP_MS   120

int pos = 0;                    // currently lit LED (0..LED_COUNT-1)
bool autoMode = false;

bool lastReading = HIGH;
bool btnState = HIGH;
unsigned long lastChange = 0;
unsigned long pressStart = 0;
bool longHandled = false;
unsigned long lastStep = 0;

void showPosition() {
  for (int i = 0; i < LED_COUNT; i++) {
    digitalWrite(FIRST_LED + i, i == pos ? HIGH : LOW);
  }
}

void nextLed() {
  pos = (pos + 1) % LED_COUNT;
  showPosition();
}

void setup() {
  for (int i = 0; i < LED_COUNT; i++) pinMode(FIRST_LED + i, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  showPosition();
}

void loop() {
  bool reading = digitalRead(BTN_PIN);

  // Debounce
  if (reading != lastReading) {
    lastChange = millis();
    lastReading = reading;
  }

  if (millis() - lastChange > DEBOUNCE_MS && reading != btnState) {
    btnState = reading;

    if (btnState == LOW) {
      // Button pressed
      pressStart = millis();
      longHandled = false;
    } else {
      // Button released: short press moves one step
      if (!longHandled) {
        autoMode = false;
        nextLed();
      }
    }
  }

  // Long press toggles auto mode
  if (btnState == LOW && !longHandled && millis() - pressStart > LONG_PRESS_MS) {
    autoMode = !autoMode;
    longHandled = true;
  }

  // Automatic chase
  if (autoMode && millis() - lastStep > AUTO_STEP_MS) {
    lastStep = millis();
    nextLed();
  }
}
```

## How to Use

1. Wire the circuit as described above.
2. Open the Arduino IDE, select **Arduino Uno** and the correct port.
3. Paste the code, upload it.
4. Press the button briefly: the light moves to the next LED.
5. Hold the button for about one second: automatic chase starts. Hold again to stop it, or press briefly to go back to manual mode.

## Configuration

| Constant | Default | Description |
|---|---|---|
| `LED_COUNT` | 9 | Number of LEDs |
| `FIRST_LED` | 2 | First LED pin (LEDs use consecutive pins) |
| `BTN_PIN` | 12 | Button pin |
| `DEBOUNCE_MS` | 40 | Debounce time |
| `LONG_PRESS_MS` | 1000 | Time to hold for long press |
| `AUTO_STEP_MS` | 120 | Delay between steps in auto mode (lower is faster) |

## Troubleshooting

| Problem | Solution |
|---|---|
| No LED lights up | Check LED polarity (long leg is +), resistor and GND connection |
| Light skips LEDs on one press | Increase `DEBOUNCE_MS`, check button wiring |
| Button seems always pressed | Make sure the other leg goes to GND, not 5V |
| One LED never lights | Check that LED and its resistor, or replace the LED |
| Auto mode starts by accident | Increase `LONG_PRESS_MS` |

## Ideas for Extension

- Bounce effect (light goes back and forth)
- Speed control with a second button or potentiometer
- Direction toggle
- Use a shift register (74HC595) to drive more LEDs with fewer pins
- Sound or light sensor to trigger steps

## License

Free to use, modify and share for learning and personal projects.
