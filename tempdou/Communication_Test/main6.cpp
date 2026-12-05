#include<Arduino.h>
#include <SoftwareSerial.h>
SoftwareSerial link(2, 3);  // RX=D2, TX=D3

void setup() {
  Serial.begin(115200);     // 硬件串口，给电脑看
  link.begin(9600);          // 软串口，接收板A数据
  Serial.println("接收端启动，等待数据...");
}

void loop() {
  if (link.available()) {
    char c = link.read();
    Serial.write(c);         // 把收到的数据打到电脑
  }
}