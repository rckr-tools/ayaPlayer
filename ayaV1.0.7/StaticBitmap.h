#ifndef StaticBitmap_h
#define StaticBitmap_h

#include <Arduino.h>
#include <U8g2lib.h>

class StaticBitmap {
public:
  StaticBitmap(U8G2 &u8g2, uint8_t *bitmap);
  ~StaticBitmap() = default;
  void display();

private:
  U8G2 &_u8g2;
  uint8_t *_bitmap;  // 修改为指向RAM的指针
};

#endif