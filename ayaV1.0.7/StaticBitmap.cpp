#include "StaticBitmap.h"

StaticBitmap::StaticBitmap(U8G2 &u8g2, uint8_t *bitmap)
  : _u8g2(u8g2), _bitmap(bitmap) {}

void StaticBitmap::display() {
  _u8g2.clearBuffer();
  _u8g2.drawXBM(0, 0, 128, 32, _bitmap);  // 直接使用RAM中的位图数据
  _u8g2.sendBuffer();
}