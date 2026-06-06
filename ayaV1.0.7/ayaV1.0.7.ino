#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>
#include "ButtonDetector.h"
#include "BitmapAnimator.h"
#include "MusicPlayer.h"
#include "StaticBitmap.h"
#include "Melodies.h"
#include "AnimBitmaps.h"
#include "StaticBitmaps.h"
#include <LittleFS.h>  // 添加LittleFS支持

U8G2_SSD1316_128X32_F_HW_I2C u8g2(U8G2_R0, /* reset=*/U8X8_PIN_NONE, /* clock=*/18, /* data=*/19);

// 按钮引脚定义
const int FN1 = 8;  // 音乐控制按钮
const int FN2 = 9;  // 位图控制按钮

// 创建组件实例
ButtonDetector buttonDetector;
MusicPlayer musicPlayer(4);

// 状态变量
bool isStaticMode = false;                      // 当前显示模式
bool animationPaused = false;                   // 动画暂停状态
int currentTrack = 1;                           // 当前乐谱编号 (1-5)
int currentBitmap = 0;                          // 当前位图索引 (0-2)
int currentStaticBitmap = 0;                    // 当前静态位图索引 (0-2)
bool showingTrackNumber = false;                // 是否正在显示音乐序号
unsigned long trackNumberShowStart = 0;         // 显示开始的时间
const unsigned long TRACK_DISPLAY_TIME = 1000;  // 显示时长1秒

// 文件路径数组
const char* animFiles[] = { "/anim1.bin", "/anim2.bin", "/anim3.bin" };
const char* staticFiles[] = { "/static1.bin", "/static2.bin", "/static3.bin" };
const char* musicFiles[] = { "/music1.json", "/music2.json", "/music3.json", "/music4.json", "/music5.json" };

// 位图指针数组
uint8_t* bitmaps[3] = { nullptr, nullptr, nullptr };        // 动态分配的内存
size_t bitmapSizes[3] = { 0, 0, 0 };                        // 位图大小
uint8_t* staticBitmaps[3] = { nullptr, nullptr, nullptr };  // 动态分配的静态位图
size_t staticBitmapSizes[3] = { 0, 0, 0 };                  // 静态位图大小

// 动画器指针（动态创建）
BitmapAnimator* animator = nullptr;
// 静态位图指针 - 重命名为 staticBitmapPtr 避免冲突
StaticBitmap* staticBitmapPtr = nullptr;

// 从LittleFS加载位图
bool loadBitmapFromFS(int index) {
  if (index < 0 || index > 2) return false;

  String filename = animFiles[index];

  // 检查文件是否存在
  if (!LittleFS.exists(filename)) {
    Serial.print("File not found: ");
    Serial.println(filename);
    return false;
  }

  File file = LittleFS.open(filename, "r");
  if (!file) {
    Serial.print("Failed to open file: ");
    Serial.println(filename);
    return false;
  }

  // 释放旧内存
  if (bitmaps[index] != nullptr) {
    delete[] bitmaps[index];
    bitmaps[index] = nullptr;
  }

  // 读取文件大小
  bitmapSizes[index] = file.size();
  bitmaps[index] = new uint8_t[bitmapSizes[index]];

  // 读取文件内容
  size_t bytesRead = file.read(bitmaps[index], bitmapSizes[index]);
  file.close();

  if (bytesRead != bitmapSizes[index]) {
    Serial.print("Read incomplete: ");
    Serial.print(bytesRead);
    Serial.print("/");
    Serial.println(bitmapSizes[index]);
    delete[] bitmaps[index];
    bitmaps[index] = nullptr;
    return false;
  }

  Serial.print("Loaded bitmap ");
  Serial.print(index + 1);
  Serial.print(" from ");
  Serial.print(filename);
  Serial.print(" (");
  Serial.print(bitmapSizes[index]);
  Serial.println(" bytes)");

  return true;
}

// 从LittleFS加载静态位图
bool loadStaticBitmapFromFS(int index) {
  if (index < 0 || index > 2) return false;

  String filename = staticFiles[index];

  // 检查文件是否存在
  if (!LittleFS.exists(filename)) {
    Serial.print("File not found: ");
    Serial.println(filename);
    return false;
  }

  File file = LittleFS.open(filename, "r");
  if (!file) {
    Serial.print("Failed to open file: ");
    Serial.println(filename);
    return false;
  }

  // 释放旧内存
  if (staticBitmaps[index] != nullptr) {
    delete[] staticBitmaps[index];
    staticBitmaps[index] = nullptr;
  }

  // 读取文件大小
  staticBitmapSizes[index] = file.size();
  staticBitmaps[index] = new uint8_t[staticBitmapSizes[index]];

  // 读取文件内容
  size_t bytesRead = file.read(staticBitmaps[index], staticBitmapSizes[index]);
  file.close();

  if (bytesRead != staticBitmapSizes[index]) {
    Serial.print("Read incomplete: ");
    Serial.print(bytesRead);
    Serial.print("/");
    Serial.println(staticBitmapSizes[index]);
    delete[] staticBitmaps[index];
    staticBitmaps[index] = nullptr;
    return false;
  }

  Serial.print("Loaded static bitmap ");
  Serial.print(index + 1);
  Serial.print(" from ");
  Serial.print(filename);
  Serial.print(" (");
  Serial.print(staticBitmapSizes[index]);
  Serial.println(" bytes)");

  return true;
}

bool loadMusicFromFS(int trackIndex) {
  if (trackIndex < 0 || trackIndex > 4) return false;

  String filename = musicFiles[trackIndex];

  if (!LittleFS.exists(filename)) {
    Serial.print("Music file not found: ");
    Serial.println(filename);
    return false;
  }

  File file = LittleFS.open(filename, "r");
  if (!file) {
    Serial.print("Failed to open music file: ");
    Serial.println(filename);
    return false;
  }

  String json = file.readString();
  file.close();

  // 设置到音乐播放器
  if (!musicPlayer.setTrackFromJSON(trackIndex, json)) {
    Serial.println("Failed to parse music JSON");
    return false;
  }

  Serial.print("Loaded music track ");
  Serial.print(trackIndex + 1);
  Serial.print(" from ");
  Serial.println(filename);
  return true;
}

void switchBitmap() {
  // 保存当前播放状态
  bool wasPlaying = animator ? animator->isPlaying() : false;

  // 删除旧动画器
  delete animator;
  animator = nullptr;

  // 切换到下一个位图
  currentBitmap = (currentBitmap + 1) % 3;

  // 尝试加载位图
  if (!loadBitmapFromFS(currentBitmap)) {
    // 如果加载失败，回退到前一个位图
    currentBitmap = (currentBitmap + 2) % 3;
    loadBitmapFromFS(currentBitmap);
  }

  // 创建新动画器
  if (bitmaps[currentBitmap] != nullptr) {
    animator = new BitmapAnimator(u8g2, bitmaps[currentBitmap], bitmapSizes[currentBitmap], 80);

    // 恢复播放状态
    if (wasPlaying) {
      animator->start();
    }
  }

  Serial.print("Switched to animation bitmap ");
  Serial.println(currentBitmap + 1);
}

void switchStaticBitmap() {
  // 切换到下一个静态位图
  currentStaticBitmap = (currentStaticBitmap + 1) % 3;

  // 尝试加载位图
  if (!loadStaticBitmapFromFS(currentStaticBitmap)) {
    // 如果加载失败，回退到前一个位图
    currentStaticBitmap = (currentStaticBitmap + 2) % 3;
    loadStaticBitmapFromFS(currentStaticBitmap);
  }

  // 删除旧静态位图
  delete staticBitmapPtr;

  // 创建新静态位图
  if (staticBitmaps[currentStaticBitmap] != nullptr) {
    staticBitmapPtr = new StaticBitmap(u8g2, staticBitmaps[currentStaticBitmap]);

    // 立即显示新位图
    staticBitmapPtr->display();
  }

  Serial.print("Switched to static bitmap ");
  Serial.println(currentStaticBitmap + 1);
}

void playTone(int frequency, int duration) {
  if (frequency >= 0) {
    tone(4, frequency, duration);  // 使用标准tone函数
    delay(duration);               // 阻塞等待发声完成
  }
  noTone(4);  // 停止发声
}

void setup() {
  Serial.begin(115200);
  u8g2.begin();

  // 初始化LittleFS
  bool fsFormatted = false;
  if (!LittleFS.begin()) {
    Serial.println("LittleFS初始化失败! 尝试格式化...");

    // 尝试格式化文件系统
    if (LittleFS.format()) {
      Serial.println("LittleFS格式化成功");
      fsFormatted = true;  // 标记已格式化

      // 格式化后重新尝试初始化
      if (LittleFS.begin()) {
        Serial.println("格式化后初始化成功");
      } else {
        Serial.println("格式化后初始化仍然失败! 使用默认资源");
      }
    } else {
      Serial.println("格式化失败! 使用默认资源");
    }
  } else {
    Serial.println("LittleFS初始化成功");
  }

  // 加载初始动画位图
  for (int i = 0; i < 3; i++) {
    if (fsFormatted || !loadBitmapFromFS(i)) {
      Serial.print("使用默认动画位图: ");
      Serial.println(i + 1);

      // 使用PROGMEM中的默认位图
      size_t size = 0;
      const uint8_t* src = nullptr;

      switch (i) {
        case 0:
          size = sizeof(bitmapLong1);
          src = bitmapLong1;
          break;
        case 1:
          size = sizeof(bitmapLong2);
          src = bitmapLong2;
          break;
        case 2:
          size = sizeof(bitmapLong3);
          src = bitmapLong3;
          break;
      }

      if (src && size > 0) {
        bitmapSizes[i] = size;
        bitmaps[i] = new uint8_t[size];
        memcpy_P(bitmaps[i], src, size);

        // 保存到文件系统
        String filename = animFiles[i];
        File file = LittleFS.open(filename, "w");
        if (file) {
          file.write(bitmaps[i], size);
          file.close();
          Serial.print("Saved default animation bitmap to ");
          Serial.println(filename);
        }
      }
    }
  }

  // 加载初始静态位图
  for (int i = 0; i < 3; i++) {
    if (fsFormatted || !loadStaticBitmapFromFS(i)) {
      Serial.print("使用默认静态位图: ");
      Serial.println(i + 1);

      // 使用PROGMEM中的默认位图
      size_t size = 0;
      const uint8_t* src = nullptr;

      switch (i) {
        case 0:
          size = sizeof(staticBitmap1);
          src = staticBitmap1;
          break;
        case 1:
          size = sizeof(staticBitmap2);
          src = staticBitmap2;
          break;
        case 2:
          size = sizeof(staticBitmap3);
          src = staticBitmap3;
          break;
      }

      if (src && size > 0) {
        staticBitmapSizes[i] = size;
        staticBitmaps[i] = new uint8_t[size];
        memcpy_P(staticBitmaps[i], src, size);

        // 保存到文件系统
        String filename = staticFiles[i];
        File file = LittleFS.open(filename, "w");
        if (file) {
          file.write(staticBitmaps[i], size);
          file.close();
          Serial.print("Saved default static bitmap to ");
          Serial.println(filename);
        }
      }
    }
  }

  // 添加按钮
  buttonDetector.addButton(FN1);
  buttonDetector.addButton(FN2);

  // 初始化乐谱 - 先尝试从文件加载，失败则使用默认
  for (int i = 0; i < 5; i++) {
    if (fsFormatted || !loadMusicFromFS(i)) {
      Serial.print("Using default melody for track ");
      Serial.println(i + 1);

      // 使用默认乐谱
      switch (i) {
        case 0:
          musicPlayer.setTrack(i, melody1, sizeof(melody1) / sizeof(MusicNote));
          break;
        case 1:
          musicPlayer.setTrack(i, melody2, sizeof(melody2) / sizeof(MusicNote));
          break;
        case 2:
          musicPlayer.setTrack(i, melody3, sizeof(melody3) / sizeof(MusicNote));
          break;
        case 3:
          musicPlayer.setTrack(i, melody4, sizeof(melody4) / sizeof(MusicNote));
          break;
        case 4:
          musicPlayer.setTrack(i, melody5, sizeof(melody5) / sizeof(MusicNote));
          break;
      }
    }
  }

  // 移除以下重复设置默认乐谱的代码 - 这些会覆盖从文件系统加载的数据
  // musicPlayer.setTrack(0, melody1, sizeof(melody1) / sizeof(MusicNote));
  // musicPlayer.setTrack(1, melody2, sizeof(melody2) / sizeof(MusicNote));
  // musicPlayer.setTrack(2, melody3, sizeof(melody3) / sizeof(MusicNote));
  // musicPlayer.setTrack(3, melody4, sizeof(melody4) / sizeof(MusicNote));
  // musicPlayer.setTrack(4, melody5, sizeof(melody5) / sizeof(MusicNote));

  // 激活第一个乐谱
  musicPlayer.switchTrack(0);
  currentTrack = 1;

  // 创建动画器（使用第一个位图）
  if (bitmaps[0] != nullptr) {
    animator = new BitmapAnimator(u8g2, bitmaps[0], bitmapSizes[0], 80);
    animator->start();
  }

  // 创建静态位图（使用第一个静态位图）
  if (staticBitmaps[0] != nullptr) {
    staticBitmapPtr = new StaticBitmap(u8g2, staticBitmaps[0]);
    staticBitmapPtr->display();
  }

  Serial.println("Initialized with animation bitmap 1 and static bitmap 1");

  // 启动提示音
  playTone(1000, 50);
  delay(100);
  playTone(1500, 50);
}

void loop() {
  buttonDetector.update();

  // 处理串口命令
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();

    if (command.startsWith("SET_ANIM:")) {
      int indexEnd = command.indexOf(':', 9);
      if (indexEnd != -1) {
        int index = command.substring(9, indexEnd).toInt() - 1;
        String data = command.substring(indexEnd + 1);

        if (index >= 0 && index < 3) {
          // 移除所有非十六进制字符
          data.replace("0x", "");
          data.replace(",", "");

          // 计算数据长度
          size_t dataLen = data.length() / 2;
          uint8_t* buffer = new uint8_t[dataLen];

          // 转换十六进制字符串为字节
          for (size_t i = 0; i < dataLen; i++) {
            String byteStr = data.substring(i * 2, i * 2 + 2);
            buffer[i] = (uint8_t)strtol(byteStr.c_str(), NULL, 16);
          }

          // 保存到文件
          String filename = animFiles[index];
          File file = LittleFS.open(filename, "w");
          if (file) {
            file.write(buffer, dataLen);
            file.close();
            Serial.print("ANIM_UPDATED:");
            Serial.println(index + 1);

            // 重新加载位图
            loadBitmapFromFS(index);
          } else {
            Serial.println("ERROR:文件写入失败");
          }

          delete[] buffer;
        } else {
          Serial.println("ERROR:索引无效");
        }
      }
    } else if (command.startsWith("SET_STATIC:")) {
      int indexEnd = command.indexOf(':', 11);
      if (indexEnd != -1) {
        int index = command.substring(11, indexEnd).toInt() - 1;
        String data = command.substring(indexEnd + 1);

        if (index >= 0 && index < 3) {
          // 移除所有非十六进制字符
          data.replace("0x", "");
          data.replace(",", "");

          // 计算数据长度
          size_t dataLen = data.length() / 2;
          uint8_t* buffer = new uint8_t[dataLen];

          // 转换十六进制字符串为字节
          for (size_t i = 0; i < dataLen; i++) {
            String byteStr = data.substring(i * 2, i * 2 + 2);
            buffer[i] = (uint8_t)strtol(byteStr.c_str(), NULL, 16);
          }

          // 保存到文件
          String filename = staticFiles[index];
          File file = LittleFS.open(filename, "w");
          if (file) {
            file.write(buffer, dataLen);
            file.close();
            Serial.print("STATIC_UPDATED:");
            Serial.println(index + 1);

            // 重新加载位图
            loadStaticBitmapFromFS(index);

            // 如果当前显示的是静态位图，立即更新显示
            if (isStaticMode && index == currentStaticBitmap) {
              delete staticBitmapPtr;
              staticBitmapPtr = new StaticBitmap(u8g2, staticBitmaps[index]);
              staticBitmapPtr->display();
            }
          } else {
            Serial.println("ERROR:文件写入失败");
          }

          delete[] buffer;
        } else {
          Serial.println("ERROR:索引无效");
        }
      }
    } else if (command.startsWith("SET_MUSIC:")) {
      int firstColon = command.indexOf(':');
      int secondColon = command.indexOf(':', firstColon + 1);

      if (secondColon != -1) {
        int trackIndex = command.substring(firstColon + 1, secondColon).toInt() - 1;
        String jsonData = command.substring(secondColon + 1);

        if (trackIndex >= 0 && trackIndex < 5) {
          // 保存到文件
          String filename = musicFiles[trackIndex];
          File file = LittleFS.open(filename, "w");
          if (file) {
            file.print(jsonData);
            file.close();
            Serial.print("MUSIC_UPDATED:");
            Serial.println(trackIndex + 1);

            // 重新加载音乐
            if (loadMusicFromFS(trackIndex)) {
              // 如果当前正在播放该轨道，重新加载
              if (musicPlayer.getCurrentTrack() == trackIndex) {
                musicPlayer.stop();
                musicPlayer.switchTrack(trackIndex);
              }
            }
          } else {
            Serial.println("ERROR:音乐文件写入失败");
          }
        } else {
          Serial.println("ERROR:轨道索引无效");
        }
      }
    }
  }

  // 处理GPIO9（FN2）长按 - 切换到动画模式
  if (buttonDetector.checkEvent(FN2, LONG_PRESS) == LONG_PRESS) {
    switchBitmap();
    tone(4, 800, 100);

    // 切换到动画模式
    isStaticMode = false;
    animationPaused = false;
    if (animator) animator->start();

    Serial.println("GPIO9 LONG_PRESS: Switched to Animation Mode");
  }

  // 处理GPIO9（FN2）单击 - 切换到静态模式并切换位图
  if (buttonDetector.checkEvent(FN2, SINGLE_CLICK) == SINGLE_CLICK) {
    switchStaticBitmap();
    tone(4, 600, 100);

    // 切换到静态模式
    isStaticMode = true;
    animationPaused = true;
    if (animator) animator->stop();

    Serial.println("GPIO9 SINGLE_CLICK: Switched to Static Mode");
  }

  // 处理GPIO8（FN1）长按 - 切换乐谱
  if (buttonDetector.checkEvent(FN1, LONG_PRESS) == LONG_PRESS) {
    tone(4, 1000, 100);
    currentTrack = (currentTrack % 5) + 1;
    musicPlayer.switchTrack(currentTrack - 1);

    // 触发显示音乐序号
    showingTrackNumber = true;
    trackNumberShowStart = millis();

    Serial.print("GPIO8 LONG_PRESS: Switch to Track ");
    Serial.println(currentTrack);
  }

  // 处理GPIO8（FN1）单击 - 播放当前乐谱
  if (buttonDetector.checkEvent(FN1, SINGLE_CLICK) == SINGLE_CLICK) {
    Serial.print("GPIO8 SINGLE_CLICK: Play Track ");
    Serial.println(currentTrack);
    musicPlayer.start();
  }

  // 更新显示
  if (showingTrackNumber) {
    // 显示音乐序号
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_10x20_tr);  // 使用较大的字体

    String displayText = "Music: " + String(currentTrack);

    // 计算居中位置（考虑文本长度）
    int textWidth = u8g2.getStrWidth(displayText.c_str());
    int xPos = (128 - textWidth) / 2;  // 128是屏幕宽度

    u8g2.setCursor(xPos, 22);  // 22是垂直位置
    u8g2.print(displayText);
    u8g2.sendBuffer();

    // 检查是否超过显示时间
    if (millis() - trackNumberShowStart >= TRACK_DISPLAY_TIME) {
      showingTrackNumber = false;

      // 恢复之前的显示状态
      if (isStaticMode && staticBitmapPtr) {
        staticBitmapPtr->display();
      }
    }
  } else {
    // 正常的显示逻辑
    if (isStaticMode) {
      if (staticBitmapPtr) staticBitmapPtr->display();
    } else {
      if (animator) animator->update();
    }
  }

  // 更新音乐播放器
  musicPlayer.update();

  delay(10);
}