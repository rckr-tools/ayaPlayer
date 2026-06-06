#include "MusicPlayer.h"
#include <ArduinoJson.h>  // 添加JSON支持

// 定义固定的音符频率数组
const int MusicPlayer::_toneArray[40] = {
  0, 262, 294, 330, 350, 393, 441, 495, 525, 589,
  661, 700, 786, 882, 990, 131, 147, 165, 175, 196,
  221, 248, 139, 156, 0, 185, 208, 234, 277, 311,
  0, 371, 416, 467, 556, 624, 0, 742, 833, 935
};

MusicPlayer::MusicPlayer(int buzzerPin)
  : _buzzerPin(buzzerPin), _music(nullptr), _musicLength(0),
    _isPlaying(false), _isPaused(false), _currentNoteIndex(0),
    _noteStartTime(0), _pausedTime(0), _pausedDuration(0),
    _currentTrack(0) {
  pinMode(_buzzerPin, OUTPUT);

  // 初始化所有乐谱为空
  for (int i = 0; i < 5; i++) {
    _tracks[i] = nullptr;
    _trackLengths[i] = 0;
  }
}

bool MusicPlayer::setTrackFromJSON(int trackIndex, const String& json) {
  if (trackIndex < 0 || trackIndex > 4) return false;

  // 解析JSON
  DynamicJsonDocument doc(2048);
  DeserializationError error = deserializeJson(doc, json);

  if (error) {
    Serial.print("JSON解析错误: ");
    Serial.println(error.c_str());
    return false;
  }

  // 检查是否为数组
  if (!doc.is<JsonArray>()) {
    Serial.println("JSON格式错误: 应为数组");
    return false;
  }

  JsonArray array = doc.as<JsonArray>();
  int musicLength = array.size();

  // 创建临时存储 - 使用堆分配
  MusicNote* notes = new MusicNote[musicLength];

  // 提取音符数据
  int i = 0;
  for (JsonObject note : array) {
    // 修复：确保字段名匹配
    notes[i].toneIndex = note["toneIndex"];  // 改为与JSON字段匹配
    notes[i].duration = note["duration"];
    i++;
  }

  // 设置到播放器
  setTrack(trackIndex, notes, musicLength);

  // 注意：不要立即删除，setTrack只存储指针
  // 在切换轨道时保留内存
  return true;
}

void MusicPlayer::setMusic(const MusicNote* music, int musicLength) {  // 添加 const
  _music = music;
  _musicLength = musicLength;
  stop();  // 重置状态
}

void MusicPlayer::setTrack(int trackIndex, const MusicNote* music, int musicLength) {  // 添加 const
  if (trackIndex >= 0 && trackIndex < 5) {
    _tracks[trackIndex] = music;
    _trackLengths[trackIndex] = musicLength;
  }
}

void MusicPlayer::switchTrack(int trackIndex) {
  if (trackIndex >= 0 && trackIndex < 5 && _tracks[trackIndex] != nullptr) {
    _currentTrack = trackIndex;
    _music = _tracks[trackIndex];  // 现在类型匹配
    _musicLength = _trackLengths[trackIndex];
    stop();  // 重置状态
  }
}

int MusicPlayer::getCurrentTrack() const {
  return _currentTrack;
}

void MusicPlayer::start() {
  if (_musicLength == 0) return;

  _currentNoteIndex = 0;
  _isPlaying = true;
  _isPaused = false;
  _pausedDuration = 0;

  // 从PROGMEM读取第一个音符
  memcpy_P(&_currentNote, &_music[0], sizeof(MusicNote));
  int frequency = _toneArray[_currentNote.toneIndex];
  tone(_buzzerPin, frequency);
  _noteStartTime = millis();
}

void MusicPlayer::pause() {
  if (!_isPlaying || _isPaused) return;

  noTone(_buzzerPin);
  _isPaused = true;
  _pausedTime = millis();
}

void MusicPlayer::resume() {
  if (!_isPlaying || !_isPaused) return;

  _isPaused = false;
  _pausedDuration += millis() - _pausedTime;

  // 继续播放当前音符
  int frequency = _toneArray[_music[_currentNoteIndex].toneIndex];
  tone(_buzzerPin, frequency);
}

void MusicPlayer::stop() {
  noTone(_buzzerPin);
  _isPlaying = false;
  _isPaused = false;
  _currentNoteIndex = 0;
  _pausedDuration = 0;
}

void MusicPlayer::toggle() {
  if (!_isPlaying) {
    start();
  } else if (_isPaused) {
    resume();
  } else {
    pause();
  }
}

void MusicPlayer::update() {
  if (!_isPlaying || _isPaused) return;

  unsigned long currentTime = millis() - _pausedDuration;
  unsigned long elapsedTime = currentTime - _noteStartTime;

  // 检查当前音符是否播放完成
  if (elapsedTime >= (unsigned long)_currentNote.duration) {
    noTone(_buzzerPin);  // 停止当前音符

    _currentNoteIndex++;  // 移动到下一个音符

    if (_currentNoteIndex < _musicLength) {
      // 从PROGMEM读取下一个音符
      memcpy_P(&_currentNote, &_music[_currentNoteIndex], sizeof(MusicNote));
      int frequency = _toneArray[_currentNote.toneIndex];
      tone(_buzzerPin, frequency);
      _noteStartTime = currentTime;
    } else {
      // 播放完成
      stop();
    }
  }
}

bool MusicPlayer::isPlaying() const {
  return _isPlaying;
}

bool MusicPlayer::isPaused() const {
  return _isPaused;
}