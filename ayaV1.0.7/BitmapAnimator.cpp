#include "BitmapAnimator.h"

BitmapAnimator::BitmapAnimator(U8G2 &u8g2, uint8_t *bitmap, size_t totalBytes, uint16_t speed)
  : _u8g2(u8g2), _bitmap(bitmap), _totalBytes(totalBytes), _speed(speed) {
  _isPlaying = false;
  _frameIndex = 0;
  _lastUpdateTime = 0;
}

void BitmapAnimator::start() {
  _isPlaying = true;
  _lastUpdateTime = millis();
}

void BitmapAnimator::stop() {
  _isPlaying = false;
}

void BitmapAnimator::toggle() {
  _isPlaying = !_isPlaying;
  if (_isPlaying) {
    _lastUpdateTime = millis();
  }
}

void BitmapAnimator::update() {
  if (!_isPlaying) return;
  
  uint32_t currentTime = millis();
  if (currentTime - _lastUpdateTime >= _speed) {
    _lastUpdateTime = currentTime;
    
    // 生成新帧
    generateFrame();
    
    // 显示动画
    _u8g2.clearBuffer();
    _u8g2.drawXBM(0, 0, 128, 32, _frameBuffer);
    _u8g2.sendBuffer();
    
    // 更新帧索引
    const uint16_t bytesPerRow = _totalBytes / 32;
    _frameIndex = (_frameIndex + 1) % bytesPerRow;
  }
}

void BitmapAnimator::generateFrame() {
  const uint16_t bytesPerRow = _totalBytes / 32;
  
  for (uint8_t row = 0; row < 32; row++) {
    const uint32_t rowStart = static_cast<uint32_t>(row) * bytesPerRow;
    const uint16_t destOffset = row * 16;
    
    if (_frameIndex + 16 <= bytesPerRow) {
      for (uint8_t col = 0; col < 16; col++) {
        const uint32_t srcPos = rowStart + _frameIndex + col;
        _frameBuffer[destOffset + col] = _bitmap[srcPos]; // 直接访问RAM
      }
    } else {
      const uint16_t firstPart = bytesPerRow - _frameIndex;
      const uint16_t secondPart = 16 - firstPart;
      
      for (uint16_t i = 0; i < firstPart; i++) {
        const uint32_t srcPos = rowStart + _frameIndex + i;
        _frameBuffer[destOffset + i] = _bitmap[srcPos];
      }
      
      for (uint16_t i = 0; i < secondPart; i++) {
        _frameBuffer[destOffset + firstPart + i] = _bitmap[rowStart + i];
      }
    }
  }
}