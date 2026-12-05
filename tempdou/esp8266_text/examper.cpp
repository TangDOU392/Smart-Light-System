#include <SoftwareSerial.h>
#include<arduino.h>

// 根据扩展板常见定义，软串口RX接D2，TX接D3
SoftwareSerial esp8266(2, 3); 

// ====== 请修改为你的网络信息 ======
const char* WIFI_SSID = "smartlight"; // 你的WiFi名称
const char* WIFI_PWD  = "12345678"; // 你的WiFi密码
const char* SERVER_IP = "192.168.1.100"; // 你的数据接收端IP
const int   SERVER_PORT = 8080;          // 你的数据接收端端口
// =================================

void setup() {
  Serial.begin(9600);       // 用于电脑端调试查看
  esp8266.begin(115200);    // 与ESP8266通信，若失败可尝试改为9600
  delay(1000);

  Serial.println("1. 测试通信...");
  if (!sendAT("AT", "OK", 2000)) {
    Serial.println("ESP8266无响应，检查拨码开关是否为ON，或尝试修改波特率。");
    while (1); // 停止
  }

  Serial.println("2. 设置Station模式...");
  sendAT("AT+CWMODE=1", "OK", 2000);

  Serial.println("3. 连接WiFi...");
  String cmd = "AT+CWJAP=\"" + String(WIFI_SSID) + "\",\"" + String(WIFI_PWD) + "\"";
  if (!sendAT(cmd, "WIFI CONNECTED", 10000)) { // WiFi连接需要较长超时
    Serial.println("WiFi连接失败，检查账号密码。");
    while (1);
  }
  Serial.println("WiFi连接成功！");
}

void loop() {
  // 每次循环发送一条示例数据
  String dataToSend = "Hello from Arduino, millis=" + String(millis());
  sendDataOverTCP(dataToSend);
  delay(10000); // 每10秒发送一次
}

// 核心函数：向TCP服务器发送一段字符串数据
bool sendDataOverTCP(String payload) {
  Serial.println("-> 建立TCP连接...");
  String startCmd = "AT+CIPSTART=\"TCP\",\"" + String(SERVER_IP) + "\"," + String(SERVER_PORT);
  if (!sendAT(startCmd, "OK", 5000)) {
    Serial.println("TCP连接失败");
    return false;
  }

  Serial.println("-> 准备发送...");
  String sendCmd = "AT+CIPSEND=" + String(payload.length());
  if (!sendAT(sendCmd, ">", 2000)) { // 期待ESP8266回复 '>' 提示符
    Serial.println("进入发送模式失败");
    return false;
  }

  esp8266.print(payload); // 发送实际数据
  if (!sendAT("", "SEND OK", 5000)) { // 等待发送完成确认
    Serial.println("数据发送确认失败");
    return false;
  }

  Serial.println("-> 发送成功，关闭连接");
  sendAT("AT+CIPCLOSE", "OK", 2000); // 发送完毕及时关闭
  return true;
}

// 封装函数：发送AT指令，并等待预期回复
bool sendAT(String cmd, String expected, unsigned long timeout) {
  esp8266.flush();
  while (esp8266.available()) esp8266.read(); // 清空旧数据

  if (cmd.length() > 0) {
    esp8266.println(cmd);
    Serial.println("发送指令: " + cmd);
  }

  unsigned long start = millis();
  String response = "";
  while (millis() - start < timeout) {
    while (esp8266.available()) {
      char c = esp8266.read();
      response += c;
    }
    if (response.indexOf(expected) != -1) {
      Serial.println("收到预期回复: " + expected);
      return true;
    }
  }
  Serial.println("等待 [" + expected + "] 超时，实际收到: " + response);
  return false;
}