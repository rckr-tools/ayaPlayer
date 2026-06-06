#ifndef MusicPlayer_h
#define MusicPlayer_h

#include <Arduino.h>
#include <ArduinoJson.h>  // 添加JSON支持

// 音符结构体
struct MusicNote {
  int toneIndex;  // 音符在tone_array中的索引
  int duration;   // 音符持续时间(ms)
};

class MusicPlayer {
public:
  /**
   * 初始化音乐播放器
   * @param buzzerPin 蜂鸣器控制引脚
   */
  MusicPlayer(int buzzerPin);

  /**
   * 设置当前乐谱
   * @param music 乐谱数组指针（PROGMEM）
   * @param musicLength 乐谱长度（音符个数）
   */
  void setMusic(const MusicNote *music, int musicLength);  // 添加 const

  /**
   * 设置指定位置的乐谱
   * @param trackIndex 乐谱索引(0-4)
   * @param music 乐谱数组指针
   * @param musicLength 乐谱长度（音符个数）
   */
  void setTrack(int trackIndex, const MusicNote *music, int musicLength);  // 添加 const

  /**
   * 切换到指定乐谱
   * @param trackIndex 乐谱索引(0-4)
   */
  void switchTrack(int trackIndex);

  /**
   * 开始播放音乐
   */
  void start();

  /**
   * 暂停播放
   */
  void pause();

  /**
   * 继续播放
   */
  void resume();

  /**
   * 停止播放并重置
   */
  void stop();

  /**
   * 切换播放状态（播放/暂停）
   */
  void toggle();

  /**
   * 更新播放状态（需在loop中定期调用）
   */
  void update();

  /**
   * 检查是否正在播放
   * @return true 正在播放，false 停止或暂停
   */
  bool isPlaying() const;

  /**
   * 检查是否暂停
   * @return true 已暂停，false 未暂停
   */
  bool isPaused() const;

  /**
   * 获取当前乐谱索引
   * @return 当前乐谱索引(0-4)
   */
  int getCurrentTrack() const;

  /**
   * 从JSON字符串设置乐谱
   * @param trackIndex 乐谱索引(0-4)
   * @param json JSON格式的乐谱数据
   * @return 是否设置成功
   */
  bool setTrackFromJSON(int trackIndex, const String &json);

private:
  int _buzzerPin;           // 蜂鸣器引脚
  const MusicNote *_music;  // 添加 const       // 当前乐谱数组指针
  int _musicLength;         // 当前乐谱长度

  // 内部固定的音符频率数组
  static const int _toneArray[40];

  // 多乐谱支持
  const MusicNote *_tracks[5];  // 指向PROGMEM的指针
  int _trackLengths[5];         // 每个乐谱的长度
  int _currentTrack;            // 当前乐谱索引(0-4)

  bool _isPlaying;                // 播放状态
  bool _isPaused;                 // 暂停状态
  int _currentNoteIndex;          // 当前音符索引
  unsigned long _noteStartTime;   // 音符开始时间
  unsigned long _pausedTime;      // 暂停时间
  unsigned long _pausedDuration;  // 已暂停时间

  // 当前音符缓存（从PROGMEM读取）
  MusicNote _currentNote;  // 当前音符缓存
};

#endif