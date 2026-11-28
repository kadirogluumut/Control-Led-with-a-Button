#define SOUND_AO A0
#define SOUND_DO 11
#define BTN_PIN  12
#define FIRST_LED 2
#define LED_COUNT 9
#define MODE_COUNT 5

// Ayarlar
#define NOISE_FLOOR 5
#define MAX_LEVEL   60

int mode = 0;
int shownLevel = 0;
unsigned long lastDecay = 0;

bool allOn = false;
int pos = 0;

bool blinkState = false;
unsigned long lastBlink = 0;

unsigned long lastClap = 0;
unsigned long lastBtn = 0;
bool lastBtnState = HIGH;

void allLeds(bool on) {
  for (int i = 0; i < LED_COUNT; i++) digitalWrite(FIRST_LED + i, on);
}

// Alkış algıla (DO HIGH olursa). Modülün DO'su LOW veriyorsa LOW yap.
bool clapDetected() {
  if (digitalRead(SOUND_DO) == HIGH && millis() - lastClap > 300) {
    lastClap = millis();
    return true;
  }
  return false;
}

// Ses şiddetini ölç (50 ms)
int readPeak() {
  unsigned long start = millis();
  int sMax = 0, sMin = 1023;
  while (millis() - start < 50) {
    int v = analogRead(SOUND_AO);
    if (v > sMax) sMax = v;
    if (v < sMin) sMin = v;
  }
  return sMax - sMin;
}

void nextMode() {
  mode = (mode + 1) % MODE_COUNT;
  allLeds(false);
  shownLevel = 0;
  allOn = false;
  pos = 0;
  // Mod numarasını kısa göster: mod+1 kadar LED yanıp söner
  for (int i = 0; i <= mode; i++) {
    digitalWrite(FIRST_LED + i, HIGH);
  }
  delay(400);
  allLeds(false);
}

void setup() {
  Serial.begin(9600);
  pinMode(SOUND_DO, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  for (int i = 0; i < LED_COUNT; i++) pinMode(FIRST_LED + i, OUTPUT);
}

void loop() {
  // Buton: mod değiştir
  bool btn = digitalRead(BTN_PIN);
  if (btn == LOW && lastBtnState == HIGH && millis() - lastBtn > 250) {
    lastBtn = millis();
    nextMode();
  }
  lastBtnState = btn;

  switch (mode) {

    // 0: Alkışla aç/kapat
    case 0:
      if (clapDetected()) {
        allOn = !allOn;
        allLeds(allOn);
      }
      break;

    // 1: Seviye göstergesi
    case 1: {
      int peak = readPeak();
      Serial.println(peak);
      int level = constrain(map(peak, NOISE_FLOOR, MAX_LEVEL, 0, LED_COUNT), 0, LED_COUNT);

      if (level >= shownLevel) {
        shownLevel = level;
        lastDecay = millis();
      } else if (millis() - lastDecay > 80 && shownLevel > 0) {
        shownLevel--;
        lastDecay = millis();
      }
      for (int i = 0; i < LED_COUNT; i++)
        digitalWrite(FIRST_LED + i, i < shownLevel ? HIGH : LOW);
      break;
    }

    // 2: Ortadan yayılma
    case 2: {
      int peak = readPeak();
      int level = constrain(map(peak, NOISE_FLOOR, MAX_LEVEL, 0, LED_COUNT), 0, LED_COUNT);

      if (level >= shownLevel) {
        shownLevel = level;
        lastDecay = millis();
      } else if (millis() - lastDecay > 80 && shownLevel > 0) {
        shownLevel--;
        lastDecay = millis();
      }
      int center = 4;
      int spread = shownLevel / 2;
      for (int i = 0; i < LED_COUNT; i++)
        digitalWrite(FIRST_LED + i, (shownLevel > 0 && abs(i - center) <= spread) ? HIGH : LOW);
      break;
    }

    // 3: Alkışla kovalamaca
    case 3:
      if (clapDetected()) {
        digitalWrite(FIRST_LED + pos, LOW);
        pos = (pos + 1) % LED_COUNT;
        digitalWrite(FIRST_LED + pos, HIGH);
      }
      break;

    // 4: Ses şiddetine göre yanıp sönme hızı
    case 4: {
      int peak = readPeak();
      int interval = constrain(map(peak, NOISE_FLOOR, MAX_LEVEL, 400, 40), 40, 400);
      if (peak <= NOISE_FLOOR) {
        allLeds(false);
      } else if (millis() - lastBlink > (unsigned long)interval) {
        blinkState = !blinkState;
        allLeds(blinkState);
        lastBlink = millis();
      }
      break;
    }
  }
}