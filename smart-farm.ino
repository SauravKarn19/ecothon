#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_BMP085.h>

Adafruit_BMP085 bmp;
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

#define RAIN_PIN 27
#define SOIL_PIN 34

// 🔧 CALIBRATION VALUES (CHANGE THESE AFTER TESTING)
int SOIL_DRY = 3100;   // value in dry soil
int SOIL_WET = 900;    // value in wet soil

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  pinMode(RAIN_PIN, INPUT_PULLUP);

  u8g2.begin();

  if (!bmp.begin()) {
    Serial.println("BMP FAIL");
    while (1);
  }
}

int getSoilPercent() {
  long sum = 0;

  // average for stability
  for (int i = 0; i < 10; i++) {
    sum += analogRead(SOIL_PIN);
    delay(10);
  }

  int raw = sum / 10;

  int percent = map(raw, SOIL_DRY, SOIL_WET, 0, 100);
  return constrain(percent, 0, 100);
}

String getSoilStatus(int percent) {
  if (percent < 30) return "DRY - WATER";
  else if (percent < 60) return "OK";
  else return "WET";
}

void loop() {

  // 🌡 BMP DATA
  float temp = bmp.readTemperature();
  float pressure = bmp.readPressure() / 100.0;

  // 🌧 RAIN
  bool rain = (digitalRead(RAIN_PIN) == LOW);

  // 🌱 SOIL
  int soilPercent = getSoilPercent();
  String soilStatus = getSoilStatus(soilPercent);

  // ---------------- SERIAL MONITOR ----------------
  Serial.println("----- SMART FARM -----");

  Serial.print("Temp: ");
  Serial.println(temp);

  Serial.print("Pressure: ");
  Serial.println(pressure);

  Serial.print("Rain: ");
  Serial.println(rain ? "YES" : "NO");

  Serial.print("Soil: ");
  Serial.print(soilPercent);
  Serial.println("%");

  Serial.println("----------------------");

  // ---------------- OLED DISPLAY ----------------
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);

  char buf[32];

  u8g2.drawStr(0, 10, "SMART FARM SYSTEM");

  sprintf(buf, "Temp: %.1f C", temp);
  u8g2.drawStr(0, 22, buf);

  sprintf(buf, "Soil: %d%%", soilPercent);
  u8g2.drawStr(0, 34, buf);

  if (rain) {
    u8g2.drawStr(0, 46, "RAINING 🌧");
  } else {
    sprintf(buf, "Soil: %s", soilStatus.c_str());
    u8g2.drawStr(0, 46, buf);
  }

  u8g2.sendBuffer();

  delay(1000);
}