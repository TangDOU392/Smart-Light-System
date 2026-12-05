#include<Arduino.h>
#define BUZZER_PIN 8 // 假设蜂鸣器接在D8

// 音高定义 (C大调)
#define NOTE_C3  131
#define NOTE_D3  147
#define NOTE_E3  165
#define NOTE_F3  175
#define NOTE_G3  196
#define NOTE_A3  220
#define NOTE_B3  247
#define NOTE_C4  261
#define NOTE_D4  294
#define NOTE_C5  523   // 高音Do
#define NOTE_B4  494   // 中音Si（如果之前没定义的话）
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494

// 旋律数组: {音高, 时长(ms)}
int melody[][2] = {
  // 因为享受着它的灿烂
  {NOTE_G4, 500}, {NOTE_D4, 500}, {NOTE_D4, 500},
  {NOTE_D4, 375}, {NOTE_C4, 125},
  {NOTE_C4, 250}, {NOTE_C4, 250},
  {NOTE_C4, 375}, {NOTE_D4, 125},
  {NOTE_D4, 500}, {NOTE_E4, 750}, {NOTE_E4, 500},

  // 因为忍受着它的腐烂
  {NOTE_G4, 500}, {NOTE_D4, 500}, {NOTE_D4, 500},
  {NOTE_D4, 375}, {NOTE_C4, 125},
  {NOTE_C4, 250}, {NOTE_C4, 250},
  {NOTE_C4, 375}, {NOTE_D4, 125},
  {NOTE_D4, 500}, {NOTE_F4, 500}, {NOTE_E4, 750}, {NOTE_E4, 500},

  // 你说别爱啊又依依不舍
  {NOTE_E4, 500}, {NOTE_E4, 500},
  {NOTE_A4, 500}, {NOTE_C5, 500}, {NOTE_B4, 500}, {NOTE_A4, 500},
  {NOTE_A4, 375}, {NOTE_G4, 125},

  // 所以生命啊它苦涩如歌
  {NOTE_E4, 500}, {NOTE_E4, 500}, {NOTE_E4, 500},
  {NOTE_G4, 500}, {NOTE_E4, 500}, {NOTE_G4, 500},
  {NOTE_D4, 500}, {NOTE_D4, 500},
  {NOTE_D4, 500}, {NOTE_C4, 500}, {NOTE_B3, 500}, {NOTE_A3, 500},
  {NOTE_A3, 375}, {NOTE_C4, 125}, {NOTE_C4, 375}, {NOTE_D4, 125},
  {NOTE_D4, 500}, {NOTE_E4, 750}, {NOTE_E4, 375}, {NOTE_D4, 125}, {NOTE_D4, 500}
};
void playTone(int note, int duration) {
  if (note == 0) {
    // 休止符，等待指定时长
    delay(duration);
  } else {
    tone(BUZZER_PIN, note, duration);
    // 稍微延长一点，让音符之间更清晰
    delay(duration * 1.1); 
  }
}

void setup() {
  // 循环播放整个前奏
  for (int i = 0; i < sizeof(melody) / sizeof(melody[0]); i++) {
    playTone(melody[i][0], melody[i][1]);
  }
  // 播放完后可以让蜂鸣器安静下来
  noTone(BUZZER_PIN);
}

void loop() {
  // 空
}