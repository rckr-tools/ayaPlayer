#ifndef BitmapAnimator_h
#define BitmapAnimator_h

#include <Arduino.h>
#include <U8g2lib.h>

class BitmapAnimator {
public:
  /**
   * 初始化动画组件
   * @param u8g2 U8g2显示对象引用
   * @param bitmap 位图数据指针(RAM)
   * @param totalBytes 位图总字节数
   * @param speed 动画速度(毫秒，默认100)
   */
  BitmapAnimator(U8G2 &u8g2, uint8_t *bitmap, size_t totalBytes, uint16_t speed = 100);
  
  /**
   * 开始动画
   */
  void start();
  
  /**
   * 停止动画
   */
  void stop();
  
  /**
   * 切换动画状态(播放/暂停)
   */
  void toggle();
  
  /**
   * 更新动画状态(需在loop中定期调用)
   */
  void update();

  bool isPlaying() const { return _isPlaying; }

private:
  U8G2 &_u8g2;              // U8g2显示对象引用
  uint8_t *_bitmap;          // 位图数据指针(RAM)
  size_t _totalBytes;        // 位图总字节数
  uint16_t _speed;           // 动画速度(ms)
  bool _isPlaying;           // 播放状态
  uint32_t _frameIndex;      // 当前帧索引
  uint32_t _lastUpdateTime;  // 上次更新时间
  uint8_t _frameBuffer[512]; // 帧缓冲区
  
  void generateFrame();
};

#endif