
// ============================================================================
// Проект: «Дом по цене смартфона» (Open-hemp-house / hemp-bio-dropstitch)
// Файл: window_climate.ino
// Назначение:
//   1. Климат-контроль зимнего пневмоокна (крутилка 0..5 + защита манжеты «пшшш»)
//   2. Автозакрытие входной двери по таймеру 5 секунд после нажатия кнопки «Выход»
// Платформа: Arduino Nano / ESP8266 / ESP32 (питание 12 В через DC-DC 5 В)
// ============================================================================

// --- Пины управления окном ---
const int PIN_KNOB          = A0; // Крутилка (потенциометр 10 кОм или галетник 0..5)
const int PIN_WIN_VALVE_IN  = 4;  // Клапан накачки манжеты окна («пшшш» - зажать стекло)
const int PIN_WIN_VALVE_OUT = 5;  // Клапан сброса манжеты окна («пшшш» - отпустить стекло)
const int PIN_ACT_OPEN      = 6;  // Актуаторы окна: выдвижение (увеличить щель)
const int PIN_ACT_CLOSE     = 7;  // Актуаторы окна: втягивание (уменьшить щель)

// --- Пины управления выходом двери ---
const int PIN_DOOR_EXIT_BTN = 2;  // Внутренняя кнопка «Выход» (замыкание на GND)
const int PIN_DOOR_VALVE_IN = 8;  // Клапан накачки дверной манжеты от ресивера
const int PIN_DOOR_VALVE_OUT= 9;  // Клапан сброса дверной манжеты («пшшш» - открыть)

// --- Временные настройки (в миллисекундах) ---
const unsigned long FULL_STROKE_MS   = 8000; // Полный ход актуаторов окна от 0 до 100%
const unsigned long WIN_DEFLATE_MS   = 1500; // Время стравливания манжеты окна перед ходом
const unsigned long WIN_INFLATE_MS   = 1500; // Время поджима манжеты окна после остановки
const unsigned long DOOR_DEFLATE_MS  = 2000; // Время сброса давления двери при выходе
const unsigned long DOOR_EXIT_DELAY  = 5000; // Таймер 5 секунд на выход из дома
const unsigned long DOOR_INFLATE_MS  = 2500; // Время накачки дверной манжеты при запирании

int currentPosPercent = 0; // Текущий угол открытия окна (0..100%)

void setup() {
  pinMode(PIN_WIN_VALVE_IN, OUTPUT);
  pinMode(PIN_WIN_VALVE_OUT, OUTPUT);
  pinMode(PIN_ACT_OPEN, OUTPUT);
  pinMode(PIN_ACT_CLOSE, OUTPUT);

  pinMode(PIN_DOOR_EXIT_BTN, INPUT_PULLUP);
  pinMode(PIN_DOOR_VALVE_IN, OUTPUT);
  pinMode(PIN_DOOR_VALVE_OUT, OUTPUT);

  stopActuators();
  clampWindowSeal(); // При включении питания наглухо зажимаем окно
  lockDoorSeal();    // и наглухо запираем дверь
}

void loop() {
  // 1. Проверяем кнопку «Выход» на двери
  if (digitalRead(PIN_DOOR_EXIT_BTN) == LOW) {
    processDoorExit();
  }

  // 2. Читаем положение крутилки окна (0..1023 -> 0..100% щели)
  // Для 5-ступенчатого галетного переключателя позиции лягут шагами 0, 20, 40, 60, 80, 100%
  int rawKnob = analogRead(PIN_KNOB);
  int targetPercent = map(rawKnob, 0, 1023, 0, 100);

  // Реагируем на поворот крутилки больше 3% (защита от дребезга контактов)
  if (abs(targetPercent - currentPosPercent) >= 3) {
    moveWindowTo(targetPercent);
  }

  delay(100);
}

// --- Логика плавного или ступенчатого поворота стеклопакета ---
void moveWindowTo(int targetPercent) {
  // Шаг 1: Сначала стравливаем давление в манжете («пшшш»), чтобы не клинить приводы
  digitalWrite(PIN_WIN_VALVE_IN, LOW);
  digitalWrite(PIN_WIN_VALVE_OUT, HIGH);
  delay(WIN_DEFLATE_MS);
  digitalWrite(PIN_WIN_VALVE_OUT, LOW);

  // Шаг 2: Двигаем линейные актуаторы на присосках на нужный угол щели
  int delta = targetPercent - currentPosPercent;
  unsigned long moveTime = (abs(delta) * FULL_STROKE_MS) / 100;

  if (delta > 0) {
    digitalWrite(PIN_ACT_OPEN, HIGH);
    digitalWrite(PIN_ACT_CLOSE, LOW);
  } else {
    digitalWrite(PIN_ACT_OPEN, LOW);
    digitalWrite(PIN_ACT_CLOSE, HIGH);
  }
  delay(moveTime);
  stopActuators();
  currentPosPercent = targetPercent;

  // Шаг 3: Если окно не открыто настежь (< 95%), поджимаем стекло манжетой («пшшш»)
  if (currentPosPercent < 95) {
    clampWindowSeal();
  }
}

void clampWindowSeal() {
  digitalWrite(PIN_WIN_VALVE_OUT, LOW);
  digitalWrite(PIN_WIN_VALVE_IN, HIGH);
  delay(WIN_INFLATE_MS);
  digitalWrite(PIN_WIN_VALVE_IN, LOW);
}

void stopActuators() {
  digitalWrite(PIN_ACT_OPEN, LOW);
  digitalWrite(PIN_ACT_CLOSE, LOW);
}

// --- Логика выхода из дома (сброс -> 5 секунд -> автозапирание) ---
void processDoorExit() {
  // Стравливаем дверную манжету («пшшш»)
  digitalWrite(PIN_DOOR_VALVE_IN, LOW);
  digitalWrite(PIN_DOOR_VALVE_OUT, HIGH);
  delay(DOOR_DEFLATE_MS);
  digitalWrite(PIN_DOOR_VALVE_OUT, LOW);

  // Даём 5 секунд на выход из дома
  delay(DOOR_EXIT_DELAY);

  // Автоматически подаём воздух от ресивера и запираем дверь наглухо
  lockDoorSeal();
}

void lockDoorSeal() {
  digitalWrite(PIN_DOOR_VALVE_OUT, LOW);
  digitalWrite(PIN_DOOR_VALVE_IN, HIGH);
  delay(DOOR_INFLATE_MS);
  digitalWrite(PIN_DOOR_VALVE_IN, LOW);
}
