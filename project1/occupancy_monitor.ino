/*
  Smart Occupancy Monitor
  Author: Wisdom Okechukwu

  What it does:
  Counts people entering and leaving a room. The entry button adds one person,
  the exit button removes one. The room holds at most MAX_CAPACITY people.
  A green LED means there is space, a red LED means the room is full.
  A 16x2 LCD shows the count, and the Serial Monitor shows every event.

  Wiring:
  LCD 16x2 (I2C): SDA to A4, SCL to A5, VCC to 5V, GND to GND
  Entry button: pin 8 to GND (INPUT_PULLUP, pressed = LOW)
  Exit button:  pin 9 to GND (INPUT_PULLUP, pressed = LOW)
  Green LED: pin 6 through a 220 ohm resistor to GND
  Red LED:   pin 7 through a 220 ohm resistor to GND
*/

#include <Adafruit_LiquidCrystal.h>

#define MAX_CAPACITY 5

const int ENTRY_BUTTON_PIN = 8;
const int EXIT_BUTTON_PIN = 9;
const int GREEN_LED_PIN = 6;
const int RED_LED_PIN = 7;

const unsigned long DEBOUNCE_MS = 50;
const unsigned long LCD_REFRESH_MS = 500;
const unsigned long STATS_MS = 10000;

// Everything we know about the room.
struct Occupancy {
  int count;
  int capacity;
  unsigned long totalEntries;
  unsigned long totalExits;
  unsigned long rejectedEntries;
  unsigned long rejectedExits;
};

// The state needed to debounce one button.
struct Button {
  int pin;
  int lastReading;
  int stableState;
  unsigned long lastChange;
};

// Function prototypes
void setupPins();
void initOccupancy(struct Occupancy *o, int capacity);
void initButton(struct Button *b, int pin);
int buttonPressed(struct Button *b);
void handleEntry(struct Occupancy *o);
void handleExit(struct Occupancy *o);
void updateLeds(struct Occupancy *o);
void updateLcd(struct Occupancy *o);
void printStats(struct Occupancy *o);
void releaseOccupancy();

Adafruit_LiquidCrystal lcd(0);

struct Occupancy *occupancy = NULL;
struct Button entryButton;
struct Button exitButton;

unsigned long lastLcdTime = 0;
unsigned long lastStatsTime = 0;

void setup() {
  setupPins();
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.setBacklight(1);

  occupancy = (struct Occupancy *)malloc(sizeof(struct Occupancy));
  if (occupancy == NULL) {
    // Not enough memory: report it, turn the red LED on and do nothing else.
    Serial.println("ERROR: memory allocation failed");
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, HIGH);
    return;
  }

  initOccupancy(occupancy, MAX_CAPACITY);
  initButton(&entryButton, ENTRY_BUTTON_PIN);
  initButton(&exitButton, EXIT_BUTTON_PIN);

  Serial.print("Smart Occupancy Monitor started. Capacity: ");
  Serial.println(occupancy->capacity);

  updateLeds(occupancy);
  updateLcd(occupancy);
  lastLcdTime = millis();
  lastStatsTime = millis();
}

void loop() {
  // If malloc failed in setup, there is nothing to run.
  if (occupancy == NULL) {
    return;
  }

  if (buttonPressed(&entryButton)) {
    handleEntry(occupancy);
  }
  if (buttonPressed(&exitButton)) {
    handleExit(occupancy);
  }

  unsigned long now = millis();

  if (now - lastLcdTime >= LCD_REFRESH_MS) {
    updateLcd(occupancy);
    lastLcdTime = now;
  }

  if (now - lastStatsTime >= STATS_MS) {
    printStats(occupancy);
    lastStatsTime = now;
  }
}

// Sets the pin modes: buttons use the internal pull-up, LEDs are outputs.
void setupPins() {
  pinMode(ENTRY_BUTTON_PIN, INPUT_PULLUP);
  pinMode(EXIT_BUTTON_PIN, INPUT_PULLUP);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
}

// Starts the room empty and stores the capacity, through the pointer.
void initOccupancy(struct Occupancy *o, int capacity) {
  o->count = 0;
  o->capacity = capacity;
  o->totalEntries = 0;
  o->totalExits = 0;
  o->rejectedEntries = 0;
  o->rejectedExits = 0;
}

// Prepares a button: not pressed yet (HIGH means released with a pull-up).
void initButton(struct Button *b, int pin) {
  b->pin = pin;
  b->lastReading = HIGH;
  b->stableState = HIGH;
  b->lastChange = millis();
}

// Returns 1 once when the button goes from released to pressed.
// A new reading must stay the same for 50 ms before it is accepted.
int buttonPressed(struct Button *b) {
  int reading = digitalRead(b->pin);
  unsigned long now = millis();

  if (reading != b->lastReading) {
    b->lastReading = reading;
    b->lastChange = now;
  }

  if (now - b->lastChange >= DEBOUNCE_MS && reading != b->stableState) {
    b->stableState = reading;
    if (reading == LOW) {
      return 1;
    }
  }
  return 0;
}

// Adds one person if there is space, otherwise counts a rejected entry.
void handleEntry(struct Occupancy *o) {
  if (o->count < o->capacity) {
    o->count = o->count + 1;
    o->totalEntries = o->totalEntries + 1;
    Serial.print("ENTRY: occupancy ");
    Serial.print(o->count);
    Serial.print("/");
    Serial.print(o->capacity);
    Serial.print(", free ");
    Serial.println(o->capacity - o->count);
  } else {
    o->rejectedEntries = o->rejectedEntries + 1;
    Serial.print("ERROR: entry rejected, facility FULL (");
    Serial.print(o->count);
    Serial.print("/");
    Serial.print(o->capacity);
    Serial.println(")");
  }
  updateLeds(o);
  updateLcd(o);
  lastLcdTime = millis();
}

// Removes one person if someone is inside, otherwise counts a rejected exit.
void handleExit(struct Occupancy *o) {
  if (o->count > 0) {
    o->count = o->count - 1;
    o->totalExits = o->totalExits + 1;
    Serial.print("EXIT: occupancy ");
    Serial.print(o->count);
    Serial.print("/");
    Serial.print(o->capacity);
    Serial.print(", free ");
    Serial.println(o->capacity - o->count);
  } else {
    o->rejectedExits = o->rejectedExits + 1;
    Serial.println("ERROR: exit rejected, occupancy already 0");
  }
  updateLeds(o);
  updateLcd(o);
  lastLcdTime = millis();
}

// Green LED on while there is space, red LED on when the room is full.
void updateLeds(struct Occupancy *o) {
  if (o->count < o->capacity) {
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(RED_LED_PIN, LOW);
  } else {
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, HIGH);
  }
}

// Writes both LCD rows. Spaces at the end of each row erase old characters.
void updateLcd(struct Occupancy *o) {
  lcd.setCursor(0, 0);
  lcd.print("Inside: ");
  lcd.print(o->count);
  lcd.print("/");
  lcd.print(o->capacity);
  lcd.print("        ");

  lcd.setCursor(0, 1);
  if (o->count >= o->capacity) {
    lcd.print("FULL - WAIT     ");
  } else {
    lcd.print("Free: ");
    lcd.print(o->capacity - o->count);
    lcd.print("          ");
  }
}

// Prints one summary line with all the counters (called every 10 seconds).
void printStats(struct Occupancy *o) {
  Serial.print("STATS: inside ");
  Serial.print(o->count);
  Serial.print("/");
  Serial.print(o->capacity);
  Serial.print(", free ");
  Serial.print(o->capacity - o->count);
  Serial.print(", entries ");
  Serial.print(o->totalEntries);
  Serial.print(", exits ");
  Serial.print(o->totalExits);
  Serial.print(", rejected entries ");
  Serial.print(o->rejectedEntries);
  Serial.print(", rejected exits ");
  Serial.println(o->rejectedExits);
}

// Gives the memory back with free(). An Arduino loop() never ends, so this is
// the release path: it would be called if the program ever stopped.
void releaseOccupancy() {
  if (occupancy != NULL) {
    free(occupancy);
    occupancy = NULL;
  }
}
