#include <Arduino.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

SoftwareSerial link(2, 3); // RX=D2, TX=D3
Adafruit_SSD1306 display(128, 64, &Wire, -1);

// 解析出来的状态
int rxException = 0;
bool rxDark1 = false;
bool rxDark2 = false;
bool rxLightOn = false;
bool newData = false;
int nowhour = 0;
int nowminute = 0;
int nowscend = 0;

void setup()
{
  Serial.begin(115200);
  link.begin(9600);

  Wire.begin();
  delay(1000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println(F("OLED失败"));
    while (1)
      ;
  }
  display.clearDisplay();
  display.display();
}

void loop()
{
  // 接收节点数据
  if (link.available())
  {
    String line = link.readStringUntil('\n');
    line.trim();

    // 调试打印（可选，调试完删掉）
    Serial.print(F("RX: ["));
    Serial.print(line);
    Serial.println(F("]"));

    if (line.startsWith("STATUS,"))
    {
      int idx1 = line.indexOf(',', 7);
      int idx2 = line.indexOf(',', idx1 + 1);
      int idx3 = line.indexOf(',', idx2 + 1);
      int idx4 = line.indexOf(',', idx3 + 1);
      int idx5 = line.indexOf(',', idx4 + 1);
      int idx6 = line.indexOf(',', idx5 + 1);

      bool valid = (idx1 >= 0 && idx2 >= 0 && idx3 >= 0 &&
                    idx4 >= 0 && idx5 >= 0 && idx6 >= 0);

      if (valid && line.indexOf("STATUS", 7) == -1)
      {
        int h = line.substring(idx4 + 1, idx5).toInt();
        int m = line.substring(idx5 + 1, idx6).toInt();
        int s = line.substring(idx6 + 1).toInt();

        if (h <= 23 && m <= 59 && s <= 59)
        {
          rxException = line.substring(7, idx1).toInt();
          rxDark1 = line.substring(idx1 + 1, idx2).toInt() == 1;
          rxDark2 = line.substring(idx2 + 1, idx3).toInt() == 1;
          rxLightOn = line.substring(idx3 + 1, idx4).toInt() == 1;
          nowhour = h;
          nowminute = m;
          nowscend = s;
          newData = true;
        }
      }
    }
  }

  // 刷新OLED
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 500)
  {
    lastUpdate = millis();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.print(F("== Central Hub =="));

    display.setCursor(0, 16);
    display.print(F("Time: "));
    if (nowhour < 10)
      display.print('0');
    display.print(nowhour);
    display.print(':');
    if (nowminute < 10)
      display.print('0');
    display.print(nowminute);
    display.print(':');
    if (nowscend < 10)
      display.print('0');
    display.print(nowscend);

    display.setCursor(0, 32);
    display.print(F("Light: "));
    display.print(rxLightOn ? F("ON") : F("OFF"));

    display.setCursor(0, 48);
    display.print(F("State: "));
    switch (rxException)
    {
    case 0:
      display.print(F("OK"));
      break;
    case 1:
      display.print(F("LDR1 ERR"));
      break;
    case 2:
      display.print(F("LDR2 ERR"));
      break;
    case 3:
      display.print(F("ALL LDR"));
      break;
    case 4:
      display.print(F("TIME ERR"));
      break;
    case 5:
      display.print(F("LDR1+T"));
      break;
    case 6:
      display.print(F("LDR2+T"));
      break;
    case 7:
      display.print(F("ALL ERR"));
      break;
    }

    display.display();
  }
}