#include <Servo.h>
#include <LiquidCrystal.h>
#include <IRremote.hpp>

// ---------- Pins ----------
const int IR_PIN = 2, TILT_PIN = 3, TRIG_PIN = 4, ECHO_PIN = 5;
const int BUZZER_PIN = 6, SERVO_PIN = 9, LDR_PIN = A0;
const int GREEN_LED = A1, RED_LED = A2;   // optional, not wired = harmless

// ---------- Settings (later changed from the dashboard) ----------
int lightThreshold = 300;        // above this while locked = lid opened
String secretCode = "1234";
const int MAX_FAILS = 3;
const unsigned long LOCKOUT_MS = 10000;
const int TILT_TRIGGERED = 1;    // swap to 0 if your switch is the other way round

// ---------- State ----------
enum State { LOCKED, UNLOCKED, LOCKOUT };
State state = LOCKED;
String entered = "";
int fails = 0;
unsigned long lockoutStart = 0, buzzerUntil = 0, lastSend = 0;
int lightRaw = 0, tilt = 0;
float distanceCm = 0;
bool alarmOn = false;

Servo lockServo;
LiquidCrystal lcd(7, 8, 10, 11, 12, 13);

// ---------- Setup ----------
void setup() {
  Serial.begin(9600);
  pinMode(TILT_PIN, INPUT_PULLUP);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  lockServo.attach(SERVO_PIN);
  lcd.begin(16, 2);
  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);  // pin 13 is used by the LCD
  setLock(true);
}

// ---------- Main loop (no delay, only millis) ----------
void loop() {
  handleIR();
  readSerialCommand();
  updateState();
  updateAlarm();
  if (millis() - lastSend >= 200) {   // every 200 ms
    lastSend = millis();
    readSensors();
    sendData();
    updateLCD();
  }
}

// ---------- Sensors ----------
void readSensors() {
  lightRaw = analogRead(LDR_PIN);
  tilt = digitalRead(TILT_PIN);
  distanceCm = readDistance();
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  return duration * 0.0343 / 2;   // 0 = no echo
}

// ---------- IR code entry ----------
int keyToDigit(uint8_t cmd) {
  switch (cmd) {
    case 0x16: return 0;  case 0x0C: return 1;  case 0x18: return 2;
    case 0x5E: return 3;  case 0x08: return 4;  case 0x1C: return 5;
    case 0x5A: return 6;  case 0x42: return 7;  case 0x52: return 8;
    case 0x4A: return 9;  default:   return -1;
  }
}

void handleIR() {
  if (!IrReceiver.decode()) return;
  bool isRepeat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
  bool isValid = IrReceiver.decodedIRData.protocol == NEC;
  if (isValid && !isRepeat && state == LOCKED) {
    int d = keyToDigit(IrReceiver.decodedIRData.command);
    if (d >= 0) addDigit(d);
  }
  IrReceiver.resume();
}

void addDigit(int d) {
  entered += String(d);
  beep(50);
  if (entered.length() >= secretCode.length()) {
    if (entered == secretCode) { setLock(false); fails = 0; }
    else                       { fails++; beep(400); }
    entered = "";
    if (fails >= MAX_FAILS) { state = LOCKOUT; lockoutStart = millis(); }
  }
}

// ---------- Lock, alarm, state ----------
void setLock(bool locked) {
  lockServo.write(locked ? 0 : 90);
  state = locked ? LOCKED : UNLOCKED;
  digitalWrite(GREEN_LED, !locked);
  digitalWrite(RED_LED, locked);
}

void updateState() {
  if (state == LOCKOUT && millis() - lockoutStart >= LOCKOUT_MS) {
    fails = 0;
    setLock(true);
  }
}

void beep(unsigned long ms) { buzzerUntil = millis() + ms; }

void updateAlarm() {
  alarmOn = (state != UNLOCKED) && (lightRaw > lightThreshold || tilt == TILT_TRIGGERED);
  bool on = alarmOn || millis() < buzzerUntil;
  digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
}

// ---------- Serial out / in ----------
void sendData() {
  // Format: D:34;L:512;T:0;S:LOCKED;F:2;A:0
  Serial.print("D:"); Serial.print((int)distanceCm);
  Serial.print(";L:"); Serial.print(lightRaw);
  Serial.print(";T:"); Serial.print(tilt);
  Serial.print(";S:");
  Serial.print(state == LOCKED ? "LOCKED" : state == UNLOCKED ? "OPEN" : "LOCKOUT");
  Serial.print(";F:"); Serial.print(fails);
  Serial.print(";A:"); Serial.println(alarmOn ? 1 : 0);
}

void readSerialCommand() {
  static String line = "";
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') { runCommand(line); line = ""; }
    else if (c != '\r') line += c;
  }
}

void runCommand(String cmd) {
  if (cmd == "CMD:LOCK") setLock(true);
  else if (cmd == "CMD:UNLOCK") setLock(false);
  else if (cmd.startsWith("CMD:THR:")) lightThreshold = cmd.substring(8).toInt();
  else if (cmd.startsWith("CMD:CODE:")) secretCode = cmd.substring(9);
}

// ---------- LCD ----------
void updateLCD() {
  String line1 = state == LOCKED ? "LOCKED" : state == UNLOCKED ? "UNLOCKED" : "LOCKOUT";
  String line2 = alarmOn ? String("ALARM!") : String("Code: ") + entered;
  while (line1.length() < 16) line1 += ' ';   // pad so old text is overwritten
  while (line2.length() < 16) line2 += ' ';
  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}
