#include <Arduino.h>

const int RELAY_PIN = 6; // 开灯为LOW，关灯为HIGH
const int LDR_PIN = 5;
enum EXCEPTION
{
    WELL,
    LDRERROR
};
enum LIGHTSTATE
{ // 灯光状态
    LIGHTOPEN,
    LIGHTCLOSE
};
LIGHTSTATE lightstate = LIGHTOPEN; // 灯光状态
EXCEPTION exceptionstate = WELL;   // 异常状态

bool isdark();
bool exception();
void openlight();
void closelight();

void setup()
{
    Serial.begin(115200);
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(LDR_PIN, INPUT);
    digitalWrite(RELAY_PIN, LOW); // 初始化为开灯状态

    if (exception())
    {
        exceptionstate = LDRERROR;
        Serial.println("LDR ERROR");
    }
    else
    {
        Serial.println("WELL");
    }
}

void loop()
{
    bool dark = isdark();

    if (exceptionstate == WELL)
    {
        Serial.println("WELL");
        if (dark)
        {
            openlight();
        }
        else
        {
            closelight();
        }
    }

    else
    {
        Serial.println("LDR ERROR");
    }
}

bool isdark()
{
    static unsigned long darkStart_Time = 0;
    static unsigned long lightStart_Time = 0;
    static bool darkCand_idate = false; // 标记初次检测，初始化数据
    static bool lightCand_idate = false;
    static bool isDark_Confirmed = false;

    bool dark = (digitalRead(LDR_PIN) == HIGH);
    if (dark)
    {
        lightCand_idate = false;
        if (!darkCand_idate)
        {
            darkCand_idate = true;
            darkStart_Time = millis();
        }
        if (millis() - darkStart_Time > 3000)
            isDark_Confirmed = true;
    }

    else
    {
        darkCand_idate = false;
        if (!lightCand_idate)
        {
            lightCand_idate = true;
            lightStart_Time = millis();
        }
        if (millis() - lightStart_Time > 2000)
            isDark_Confirmed = false;
    }
    return isDark_Confirmed;
}
void openLight()
{
    digitalWrite(RELAY_PIN, LOW);
}
void colseLight()
{
    digitalWrite(RELAY_PIN, HIGH);
}