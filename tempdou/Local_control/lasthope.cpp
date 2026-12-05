#include<Arduino.h>

const int RELAY_PIN=6;  //开灯为LOW，关灯为HIGH
const int LDR1_PIN=7;
const int LDR2_PIN=9;  
enum LIGHTSTATE{     //灯光状态
          LIGHTOPEN,
          LIGHTCLOSE
        };
enum EXCEPTION{  //异常状态
          WELL,
          LDR1ERROR,
          LDR2ERROR,
          ALLDRERROR,
          TIMEERROR,
          ALLERROR
        };
LIGHTSTATE lightstate=LIGHTOPEN;  //灯光状态
EXCEPTION exceptionstate=WELL;  //异常状态

bool exception();  //检测是否有异常,出现异常返回true,并且将异常状态码写入exceptionstate
bool istime();  //检测是否到时间，检测到到了指定时间返回true
bool islight(); //检测是否有天暗，检测到天暗返回true
bool usingldr1(); //使用LDR1检测天暗，返回true表示天暗
bool usingldr2(); //使用LDR2检测天暗，返回true表示天暗
void debounce(); //防抖处理
void openLight(); //开灯
void closeLight(); //关灯

void setup() 
{
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LDR1_PIN, INPUT);
  pinMode(LDR2_PIN, INPUT);
  digitalWrite(RELAY_PIN,LOW);  //初始化为开灯状态

  delay(1000);
  if(exception()){
    Serial.println("异常状态");
    Serial.print("异常状态码:");
    Serial.println(exceptionstate);
  }
  else{
    Serial.println("正常状态");
  }
}
void loop()
{

// Serial.print("LDR1=");  //调试代码
// Serial.print(digitalRead(LDR1_PIN));
// Serial.print("  LDR2=");
// Serial.println(digitalRead(LDR2_PIN));

  exception();  // 先做健康检测，更新 exceptionstate

  bool timeOK = istime();      // 现在是否处于允许开灯时段
  bool dark = islight();       // 天是否暗

  switch(exceptionstate) {
    case WELL:
      // 正常：时间 + 光敏双重判断
      if (timeOK && dark) openLight();
      else closeLight();
      break;

    case LDR1ERROR:
      // LDR1坏，只用LDR2
      if (timeOK && usingldr2()) openLight();
      else closeLight();
      break;

    case LDR2ERROR:
      // LDR2坏，只用LDR1
      if (timeOK && usingldr1()) openLight();
      else closeLight();
      break;

    case ALLDRERROR:
      // 光敏全坏，只靠时间
      if (timeOK) openLight();
      else closeLight();
      break;

    case TIMEERROR:
      openLight();  // 时间坏，安全模式：灯常亮
      break;

    case ALLERROR:
      // 全坏，安全模式：灯常亮
      openLight();
      break;
  }
}

bool exception()  //检测是否有异常
{
  return false;
}
bool istime()  //检测是否到时间
{
  return true;
}
bool islight() //检测是否有天暗
{
  static bool isDarkConfirmed = false;  // 记住上一次确认的状态
  static unsigned long darkStartTime = 0; //记录光感器检测到天暗的时间点
  static bool darkCandidate = false; //标记初次检测，用于初始化和更新darkStartTime
  static unsigned long lightStartTime = 0; //记录光感器检测到天亮的时间点
  static bool lightCandidate = false; //标记初次检测，用于初始化和更新lightStartTime

  bool bothDark = (digitalRead(LDR1_PIN) == HIGH && digitalRead(LDR2_PIN) == HIGH);

  if(bothDark) {
    lightCandidate = false;  // 如果检测到天暗，重置天亮标记
    if (!darkCandidate) {
      darkCandidate = true;
      darkStartTime = millis();
    }
    if (millis() - darkStartTime > 3000) {    //注意此处处理：millis() 是 unsigned long，约49天会溢出归零。
    isDarkConfirmed = true;                   //用减法可以自动处理溢出，更安全

    }
  }
  else {
    darkCandidate = false;  // 如果检测到天亮，重置天暗标记
    if (!lightCandidate) {
      lightCandidate = true;
      lightStartTime = millis();
    }
    if (millis() - lightStartTime > 3000) {
      isDarkConfirmed = false;
    }
  }
  return isDarkConfirmed;
}
bool usingldr1() //使用LDR1检测天暗
{
  static bool isDarkConfirmed = false;  // 记住上一次确认的状态
  static bool ldr1DarkCandidate = false; //标记初次检测，用于usingldr1初始化和更新darkStartTime
  static unsigned long ldr1darkStartTime = 0; //记录光感器检测到天暗的时间点
  static unsigned long ldr1lightStartTime = 0; //记录光感器检测到天亮的时间点
  static bool ldr1lightCandidate = false; //标记初次检测，用于usingldr1初始化和更新lightStartTime

  bool ldr1Dark = (digitalRead(LDR1_PIN) == HIGH);
  
  if(ldr1Dark){
    ldr1lightCandidate = false;  // 如果检测到天暗，重置天亮标记
    if(!ldr1DarkCandidate) {
      ldr1DarkCandidate = true;
      ldr1darkStartTime = millis();
    }
    if(millis() - ldr1darkStartTime > 3000) {
      isDarkConfirmed = true;
    }
  }
  else {
    ldr1DarkCandidate = false;  // 如果检测到天亮，重置天暗标记
    if (!ldr1lightCandidate) {
      ldr1lightCandidate = true;
      ldr1lightStartTime = millis();
    }
    if (millis() - ldr1lightStartTime > 3000) {
      isDarkConfirmed = false;
    }
  }
  return isDarkConfirmed;
}
bool usingldr2() //使用LDR2检测天暗
{
  static bool isDarkConfirmed = false;  // 记住上一次确认的状态
  static unsigned long ldr2lightStartTime = 0; //记录光感器检测到天亮的时间点
  static bool ldr2lightCandidate = false; //标记初次检测，用于usingldr2初始化和更新lightStartTime
  static bool ldr2DarkCandidate = false; //标记初次检测，用于usingldr2初始化darkStartTime
  static unsigned long ldr2darkStartTime = 0; //记录光感器检测到天暗的时间点
  bool ldr2Dark = (digitalRead(LDR2_PIN) == HIGH);
  if(ldr2Dark){
    ldr2lightCandidate = false;  // 如果检测到天暗，重置天亮标记
    if(!ldr2DarkCandidate) {
      ldr2DarkCandidate = true;
      ldr2darkStartTime = millis();
    }
    if(millis() - ldr2darkStartTime > 3000) {
      isDarkConfirmed = true;
    }
  }
  else {
    ldr2DarkCandidate = false;  // 如果检测到天亮，重置天暗标记
    if(!ldr2lightCandidate) {
      ldr2lightCandidate = true;
      ldr2lightStartTime = millis();
    }
    if(millis() - ldr2lightStartTime > 3000) {
      isDarkConfirmed = false;
    }
  }
  return isDarkConfirmed;
}
void openLight() //开灯
{
  if(lightstate==LIGHTOPEN) return;
  digitalWrite(RELAY_PIN,LOW);
  lightstate=LIGHTOPEN;
  Serial.println("开灯");
}
void closeLight() //关灯
{
  if(lightstate==LIGHTCLOSE) return;
  digitalWrite(RELAY_PIN,HIGH);
  lightstate=LIGHTCLOSE;
  Serial.println("关灯");
}