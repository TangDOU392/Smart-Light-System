#include<Arduino.h>
#include<RTClib.h>
#include <SoftwareSerial.h>
#include<Wire.h>
SoftwareSerial link(2, 3);  // RX=D2, TX=D3

//Adafruit_SSD1306 display(128, 64, &Wire, -1);
extern int __heap_start, *__brkval;   //内存占用情况检测
int freeMemory() {
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}


RTC_DS3231 rtc;
const int RELAY_PIN=6;  //开灯为LOW，关灯为HIGH
const int LDR1_PIN=7;
const int LDR2_PIN=9;  
static bool dark1=true;   //光敏1检测光线
static bool dark2=true;   //光敏2检测光线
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
          LDR2ATIMEERROR,
          LDR1ATIMEERROR,
          ALLERROR
        };
LIGHTSTATE lightstate=LIGHTOPEN;  //灯光状态
EXCEPTION exceptionstate=WELL;  //异常状态

bool exception();  //检测是否有异常,出现异常返回true,并且将异常状态码写入exceptionstate
bool clockcheck();  //时钟检测块---时钟检测出了异常返回1，没有异常返回0
int ldrcheck(); //光敏检测块----正常返回0，光敏1坏了返回1，光敏2坏了返回2，光敏全坏了返回3
bool istime();  //检测是否到时间，检测到到了指定时间返回true
//bool islight(); //检测是否有天暗，检测到天暗返回true
bool usingldr1(); //使用LDR1检测天暗，返回true表示天暗
bool usingldr2(); //使用LDR2检测天暗，返回true表示天暗
void openLight(); //开灯
void closeLight(); //关灯
//void updateOLED(); //OLED显示屏

void setup() 
{
  Serial.begin(115200);
  link.begin(9600); //通信

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LDR1_PIN, INPUT);
  pinMode(LDR2_PIN, INPUT);
  digitalWrite(RELAY_PIN,LOW);  //初始化为开灯状态

  // Wire.begin();
  // delay(1000);
  // if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {   //OLCD
  //   Serial.println(F("OLED初始化失败"));
  //   while (1);
  // }
  // display.clearDisplay();
  // display.display();

  if(!rtc.begin()){   //RTC
    Serial.println("Couldn't find RTC");
    exceptionstate=TIMEERROR;
  }
  // else{
  //   //rtc.adjust(DateTime(2026,10,3,12,0,0)); //RTC正午测试
  //   //rtc.adjust(DateTime(2026,10,3,23,0,0)); //RTC午夜测试
  //   //rtc.adjust(DateTime(2026,10,3,8,0,0));  //非RTC时段测试
  //   //rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  // }
  // 在 rtc.begin() 成功后
  else if(rtc.lostPower()){
    Serial.println("RTC lost power");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
  
  // delay(1000);
  exception();  //初检
  if(exceptionstate!=WELL){
    Serial.println(F("异常状态"));
    Serial.print(F("异常状态码:"));
    Serial.println(exceptionstate);
  }
  else{
    Serial.println(F("正常状态"));
  }

  Serial.print(F("剩余RAM: "));  //查看剩余RAM
  Serial.println(freeMemory());
}
void loop()
{

// Serial.print("LDR1=");  //光敏调试代码
// Serial.print(digitalRead(LDR1_PIN));
// Serial.print("  LDR2=");
// Serial.println(digitalRead(LDR2_PIN));

  // DateTime now = rtc.now();  //RTC调试代码
  // Serial.print("当前时间:");
  // Serial.print(now.year(), DEC);
  // Serial.print('/');
  // Serial.print(now.month(), DEC);
  // Serial.print('/');
  // Serial.print(now.day(), DEC);
  // Serial.println(" ");

  exception();  // 先做健康检测，更新 exceptionstate

   // ---- 状态缓冲期 ----
  static EXCEPTION lastState = WELL;
  static unsigned long stateChangeTime = 0;
  
   DateTime sendtime = rtc.now();
static unsigned long lastReport = 0;
if (millis() - lastReport > 1000) {
  lastReport = millis();
  link.print(F("TIME,"));
  link.print(sendtime.hour());
  link.print(',');
  link.print(sendtime.minute());
  link.print(',');
  link.println(sendtime.second());
}
  
  if (exceptionstate != lastState) {
    lastState = exceptionstate;
    stateChangeTime = millis();
  }
  // 切换后3秒内不评估灯光，保持当前状态
  if (millis() - stateChangeTime < 3000) {
    return;
  }

  bool timeOK = istime();      // 现在是否处于允许开灯时段
  //bool dark = islight();       // 天是否暗
  dark1  = usingldr1();
  dark2 = usingldr2();

  //updateOLED();

  switch(exceptionstate) {
    case WELL:
    {
      DateTime now = rtc.now();
      int h = now.hour();
      bool inRTCWindow = (h >= 22 || h < 4) || (h >= 9 && h < 15);

      if(timeOK && dark1&&dark2) {
      openLight();
      } 
      else if(timeOK && !(dark1&&dark2)) {    // RTC说该开灯，但光敏说亮
      if(inRTCWindow) {
      openLight();        // RTC窗口内光敏说亮 → 光敏可疑，保持灯亮
    } 
    else {
      // 黄昏/黎明时段，光敏可信 → 关灯
      closeLight();
    }
  } 
  else {
    if (dark1 || dark2) openLight();
    else closeLight();
  }
  break;
}

    case LDR1ERROR:
      // LDR1坏，只用LDR2
    {
      DateTime now = rtc.now();
      int h = now.hour();
      bool inRTCWindow = (h >= 22 || h < 4) || (h >= 9 && h < 15);

      if(timeOK && dark2) {
      openLight();
      } 
      else if(timeOK && !dark2) {    // RTC说该开灯，但光敏说亮
      if(inRTCWindow) {
      openLight();        // RTC窗口内光敏说亮 → 光敏可疑，保持灯亮
      } 
      else {
      // 黄昏/黎明时段，光敏可信 → 关灯
        closeLight();
      }
      } 
      else {
        if (dark2) openLight();
        else closeLight();
      }
    break;
  }

    case LDR2ERROR:
      // LDR2坏，只用LDR1
 {
      DateTime now = rtc.now();
      int h = now.hour();
      bool inRTCWindow = (h >= 22 || h < 4) || (h >= 9 && h < 15);

      if(timeOK && dark1) {
      openLight();
      } 
      else if(timeOK && !dark1) {    // RTC说该开灯，但光敏说亮
      if(inRTCWindow) {
      openLight();        // RTC窗口内光敏说亮 → 光敏可疑，保持灯亮
      } 
      else {
      // 黄昏/黎明时段，光敏可信 → 关灯
        closeLight();
      }
      } 
      else {
       if (dark1) openLight();
        else closeLight();
      }
    break;
  }
    case ALLDRERROR:
      // 光敏全坏，只靠时间
      if (timeOK) openLight();
      else closeLight();
      break;

    case TIMEERROR:
    // 时间坏，安全模式：灯常亮
      //Serial.println("RTC bad");
      openLight();  
      break;

    case LDR1ATIMEERROR:
    //  光敏1先坏，时钟后坏，安全模式：灯常亮
      //Serial.println("RTC and LDR1 bad");
      openLight();  
      break;

    case LDR2ATIMEERROR:
    // 光敏2先坏，时钟后坏，安全模式：灯常亮
      //Serial.println("RTC and LDR2 bad");
      openLight();  
      break;
    case ALLERROR:
    // 双光敏先坏，时钟后坏，安全模式：灯常亮
      //Serial.println("All bad");
      openLight();
      break;
  }
}

bool exception()  //检测是否有异常
{
  static unsigned long lastcheck=0; //隔时自检
  static bool firstRun=true;
  if(!firstRun&&millis()-lastcheck<1000) return false; 
  firstRun=false;
  lastcheck= millis();
  //Serial.println(F("---自检开始---"));

  if(clockcheck()){
    switch(exceptionstate){               
      case LDR1ERROR:
        exceptionstate=LDR1ATIMEERROR;
        break;
      case LDR2ERROR:
        exceptionstate=LDR2ATIMEERROR;
        break;
      case ALLDRERROR:
        exceptionstate=ALLERROR;
        break;
      default:
        exceptionstate=TIMEERROR;  
    }
    return true;
  }
  int ldrexception=ldrcheck();
  if(ldrexception!=0){
    switch (ldrexception)
  {
  case 1:
    //Serial.println(F("光敏1损坏"));
    exceptionstate=LDR1ERROR;
    return true;
  case 2:
    //Serial.println(F("光敏2损坏"));
    exceptionstate=LDR2ERROR;
    return true;
  case 3:
    //Serial.println(F("光敏全损"));
    exceptionstate=ALLDRERROR;
    return true;
  default:
    //Serial.println(F("未知"));
    break;
  }
  return true;
  }

  exceptionstate=WELL;
  return false;
}
bool clockcheck()
{
  static DateTime lastTime = DateTime(2020, 1, 1, 0, 0, 0);
  static bool firstCheck = true;//标记初次自检

//RTC自检
  DateTime now=rtc.now();   
  bool Clockchaos={   //时间范围方面          //这里不用rtc.begin()是因为开销太大
    now.year()<2022||now.year()>2099||      //会对运行时间有影响，只要读出垃圾值就判断RTC故障
    now.month()<1||now.month()>12||
    now.day()<1||now.day()>31||
    now.hour()>23||
    now.minute()>59
  };
  if(Clockchaos){                          
    return true;
  }

  float temp=rtc.getTemperature();  //温度方面
  if(temp<-40||temp>80){ 
    return true;
  }

  if(!firstCheck){  //上电第一次跳过，连续性方面
    long diff = (long)now.unixtime() - (long)lastTime.unixtime(); //unixtime()返回的是秒
    if(diff<0||diff>20){
      return true;
    }
  }
  firstCheck=false;
  lastTime=now;
  return false;
}
int ldrcheck()
{
  static bool mis1matchActive = false;       // 不一致检测---检测时间和RTC检测光敏的时间相斥
  static bool mis2matchActive = false;
  static unsigned long mis1Start = 0;
  static unsigned long mis2Start = 0;

  static bool ldr1Suspect = false;  //时间检测
  static unsigned long ldr1SuspectStart = 0;
  static bool ldr2Suspect = false;
  static unsigned long ldr2SuspectStart = 0;
  const unsigned long SUSPECT_WINDOW = 1000;  //判断时间

  static bool ldr1ConfirmedFault = false;   //增加错误粘性
  static bool ldr2ConfirmedFault = false;   

  DateTime now=rtc.now();
  int h=now.hour();
  //时间判断异常----判断时间点：9:00---15：00  || 22:00---4:00
  
  bool shouldBeDark = (h >= 22 || h < 4);    // 深夜
  bool shouldBeBright = (h >= 9 && h < 15); // 正午
    
  bool ldr1Dark = (digitalRead(LDR1_PIN) == HIGH);
  bool ldr2Dark = (digitalRead(LDR2_PIN) == HIGH);

  bool inrtcwindow=(shouldBeBright || shouldBeDark);
  
  //----RTC检测光敏窗口----
  if(inrtcwindow){  
  bool ldr1Suspicious = false;  //光敏1可疑标记
  if(shouldBeBright && ldr1Dark){ldr1Suspicious=true;}
  if(shouldBeDark && !ldr1Dark){ldr1Suspicious=true;}


  // 光敏1可疑计时器
    if (ldr1Suspicious) {
        if (!ldr1Suspect) {
            ldr1Suspect = true;
            ldr1SuspectStart = millis();
        }
    } 
    else {
        ldr1Suspect = false;
    }
    
  bool ldr2Suspicious = false;  //光敏2可疑标记
  if(shouldBeBright && ldr2Dark){ldr2Suspicious=true;}
  if(shouldBeDark && !ldr2Dark){ldr2Suspicious=true;}

  // 光敏2可疑计时器
    if (ldr2Suspicious) {
        if (!ldr2Suspect) {
            ldr2Suspect = true;
            ldr2SuspectStart = millis();
        }
    } 
    else {
        ldr2Suspect = false;
    }
    bool ldr1exception=(ldr1Suspect==true && millis()-ldr1SuspectStart>SUSPECT_WINDOW);
    bool ldr2exception=(ldr2Suspect==true && millis()-ldr2SuspectStart>SUSPECT_WINDOW);
    if(ldr1exception && ldr2exception){return 3;}
    if(ldr1exception){ ldr1ConfirmedFault = true;return 1;}   // 超时后设置 confirmedFault
    if(ldr2exception){ ldr2ConfirmedFault = true;return 2;}

  }

  //----不一致检测窗口----
  else{
    bool mis1matched = (!ldr1Dark && ldr2Dark); //光敏1检测亮，光敏2检测暗
    bool mis2matched = (ldr1Dark && !ldr2Dark); //光敏1检测暗，光敏2检测亮
    if(mis1matched){
      if(!mis1matchActive){
        mis1matchActive=true;
        mis1Start=millis();
      }
      if(millis()-mis1Start>=SUSPECT_WINDOW){ ldr1ConfirmedFault = true;return 1;}
    }
    else{
      mis1matchActive=false;
    }
     if(mis2matched){
      if(!mis2matchActive){
        mis2matchActive=true;
        mis2Start=millis();
      }
      if(millis()-mis2Start>=SUSPECT_WINDOW){ ldr2ConfirmedFault = true;return 2;}
    }
    else{
      mis2matchActive=false;
    }
  }
  

  if(ldr1Dark){ldr1ConfirmedFault = false;}
  if(ldr2Dark){ldr2ConfirmedFault = false;}

  // if(ldr1ConfirmedFault && ldr2ConfirmedFault) return 3;   //没必要，因为不一致检测的前提就是一光敏好一光敏坏
  if(ldr1ConfirmedFault) return 1;
  if(ldr2ConfirmedFault) return 2;

  return 0;
}
bool istime()  //检测是否到时间
{
 if (exceptionstate == TIMEERROR || 
    exceptionstate == LDR1ATIMEERROR || 
    exceptionstate == LDR2ATIMEERROR || 
    exceptionstate == ALLERROR) {
    return false;     // 如果时间异常，直接返回 false,灯光由错误处理处理
  } 
   DateTime now = rtc.now();
  int h = now.hour();
  return (h >= 18 || h < 6);   // 18:00~6:00 允许开灯
}
// bool islight() //检测是否有天暗
// {
//   static bool isDarkConfirmed = false;  // 记住上一次确认的状态
//   static unsigned long darkStartTime = 0; //记录光感器检测到天暗的时间点
//   static bool darkCandidate = false; //标记初次检测，用于初始化和更新darkStartTime
//   static unsigned long lightStartTime = 0; //记录光感器检测到天亮的时间点
//   static bool lightCandidate = false; //标记初次检测，用于初始化和更新lightStartTime

//   bool bothDark = (digitalRead(LDR1_PIN) == HIGH && digitalRead(LDR2_PIN) == HIGH);

//   if(bothDark) {
//     lightCandidate = false;  // 如果检测到天暗，重置天亮标记
//     if (!darkCandidate) {
//       darkCandidate = true;
//       darkStartTime = millis();
//     }
//     if (millis() - darkStartTime > 3000) {    //注意此处处理：millis() 是 unsigned long，约49天会溢出归零。
//     isDarkConfirmed = true;                   //用减法可以自动处理溢出，更安全

//     }
//   }
//   else {
//     darkCandidate = false;  // 如果检测到天亮，重置天暗标记
//     if (!lightCandidate) {
//       lightCandidate = true;
//       lightStartTime = millis();
//     }
//     if (millis() - lightStartTime > 3000) {
//       isDarkConfirmed = false;
//     }
//   }
//   return isDarkConfirmed;
// }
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
  //Serial.println("开灯");
}
void closeLight() //关灯
{
  if(lightstate==LIGHTCLOSE) return;
  digitalWrite(RELAY_PIN,HIGH);
  lightstate=LIGHTCLOSE;
  //Serial.println("关灯");
}

// void updateOLED() {
//     static unsigned long lastUpdate = 0;
//     if (millis() - lastUpdate < 500) return;
//     lastUpdate = millis();

//     DateTime now = rtc.now();
//     int h = now.hour();
//     int m = now.minute();
//     int s = now.second();

//     display.clearDisplay();
//     display.setTextSize(1);
//     display.setTextColor(SSD1306_WHITE);

//     // 第一行：标题
//     display.setCursor(0, 0);
//     display.print(F("== Smart Light =="));

//     // 第二行：时间（手动补零）
//     display.setCursor(0, 16);
//     display.print(F("Time: "));
//     if (h < 10) display.print('0');
//     display.print(h);
//     display.print(':');
//     if (m < 10) display.print('0');
//     display.print(m);
//     display.print(':');
//     if (s < 10) display.print('0');
//     display.print(s);

//     // 第三行：光敏
//     display.setCursor(0, 32);
//     display.print(F("LDR1:"));
//     display.print(dark1 ? F("D") : F("L"));
//     display.print(F("  LDR2:"));
//     display.print(dark2 ? F("D") : F("L"));

//     // 第四行：异常状态
//     display.setCursor(0, 48);
//     display.print(F("State: "));
//     switch (exceptionstate) {
//         case WELL:            display.print(F("OK")); break;
//         case LDR1ERROR:       display.print(F("LDR1 ERR")); break;
//         case LDR2ERROR:       display.print(F("LDR2 ERR")); break;
//         case ALLDRERROR:      display.print(F("ALL LDR")); break;
//         case TIMEERROR:       display.print(F("TIME ERR")); break;
//         case LDR1ATIMEERROR:  display.print(F("LDR1+T")); break;
//         case LDR2ATIMEERROR:  display.print(F("LDR2+T")); break;
//         case ALLERROR:        display.print(F("ALL ERR")); break;
//     }

//     // 第五行：灯光状态
//     display.setCursor(0, 56);
//     display.print(F("Light: "));
//     display.print(lightstate == LIGHTOPEN ? F("ON") : F("OFF"));

//     display.display();
// }