#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN 12
#define DHTTYPE DHT22
#define SERVO_PIN 14
#define RELAY_PIN 25
#define GREEN_LED_PIN 26
#define RED_LED_PIN 27

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);
Servo fanServo;

// จับเวลาอ่านค่าทุก 5 วินาที 
unsigned long previousMillis = 0;
const long interval = 5000;

// ตัวแปรสถานะการทำงาน
bool isHot = false;
float temperature = 0.0;
float humidity = 0.0;

void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(2000);
}

void displayLCD(int col, int row, String msg, bool clear = true) {
  if (clear) lcd.clear();
  lcd.setCursor(col, row);
  lcd.print(msg);
}

// จำลองการหมุนของพัดลม
void fanSpinning() {
  for (int pos = 0; pos <= 180; pos += 5) {
    fanServo.write(pos);
    delay(15);
  }
  for (int pos = 180; pos >= 0; pos -= 5) {
    fanServo.write(pos);
    delay(15);
  }
}

void readAndUpdateSystem() {
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    displayLCD(0, 0, "Failed to read!", true);
    return;
  }

  displayLCD(0, 0, "Temp: " + String(temperature, 1) + " C", true);
  displayLCD(0, 1, "Hum:  " + String(humidity, 1) + " %", false);

  // เงื่อนไขอุณหภูมิ
  if (temperature >= 33.0) {
    // สภาวะร้อนกว่าปกติ (>= 33°C)
    isHot = true;
    digitalWrite(RELAY_PIN, HIGH);     // Relay ทำงาน
    digitalWrite(RED_LED_PIN, HIGH);   // ไฟแดงติด
    digitalWrite(GREEN_LED_PIN, LOW);  // ไฟเขียวดับ
  } else {
    // สภาวะปกติ (< 33°C)
    isHot = false;
    digitalWrite(RELAY_PIN, LOW);      // Relay หยุดทำงาน
    digitalWrite(GREEN_LED_PIN, HIGH); // ไฟเขียวติด
    digitalWrite(RED_LED_PIN, LOW);    // ไฟแดงดับ
  }
}

void setup() {
  Serial.begin(115200);
  
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);

  // สถานะเริ่มต้น
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);

  fanServo.attach(SERVO_PIN);
  dht.begin();
  initLCD();

  // อ่านค่าครั้งแรกทันทีเมื่อเปิดเครื่อง
  readAndUpdateSystem();
  previousMillis = millis();
}

void loop() {
  unsigned long currentMillis = millis();

  // อ่านค่าและอัปเดตหน้าจอทุกๆ 5 วินาที
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    readAndUpdateSystem();
  }

  // หากอุณหภูมิ >= 33°C ให้พัดลมหมุนต่อเนื่อง
  if (isHot) {
    fanSpinning();
  }
}