#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

SoftwareSerial link(2, 3);
Adafruit_SSD1306 display(128, 64, &Wire, -1);

int rxHour = 0, rxMinute = 0, rxSecond = 0;

void setup() {
  Serial.begin(115200);
  link.begin(9600);

  Wire.begin();
  delay(1000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED失败"));
    while (1);
  }
  display.clearDisplay();
  display.display();
}

void loop() {
  if (link.available()) {
    String line = link.readStringUntil('\n');
    line.trim();
    
    Serial.print(F("RX: ["));
    Serial.print(line);
    Serial.println(F("]"));

    if (line.startsWith("TIME,")) {
      int idx1 = line.indexOf(',', 5);
      int idx2 = line.indexOf(',', idx1 + 1);
      
      if (idx1 > 0 && idx2 > 0) {
        int h = line.substring(5, idx1).toInt();
        int m = line.substring(idx1 + 1, idx2).toInt();
        int s = line.substring(idx2 + 1).toInt();
        
        if (h <= 23 && m <= 59 && s <= 59) {
          rxHour = h;
          rxMinute = m;
          rxSecond = s;
        }
      }
    }
  }

  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 500) {
    lastUpdate = millis();
    
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    
    display.setCursor(0, 0);
    display.print(F("== Central Hub =="));
    
    display.setCursor(0, 24);
    display.print(F("Time: "));
    if (rxHour < 10) display.print('0');
    display.print(rxHour);
    display.print(':');
    if (rxMinute < 10) display.print('0');
    display.print(rxMinute);
    display.print(':');
    if (rxSecond < 10) display.print('0');
    display.print(rxSecond);
    
    display.display();
  }
}