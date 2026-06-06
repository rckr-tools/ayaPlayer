#include "ButtonDetector.h"

ButtonDetector::ButtonDetector() {
  // 初始化按钮数组
  for (int i = 0; i < MAX_BUTTONS; i++) {
    buttons[i] = {0, 0, 0, 0, false, false, false, false};
  }
}

void ButtonDetector::addButton(uint8_t pin) {
  if (buttonCount >= MAX_BUTTONS) return;
  
  buttons[buttonCount].pin = pin;
  buttons[buttonCount].state = 0;
  buttons[buttonCount].lastPressTime = 0;
  buttons[buttonCount].lastReleaseTime = 0;
  buttons[buttonCount].pressed = false;
  buttons[buttonCount].longPressTriggered = false;
  buttons[buttonCount].singleClickTriggered = false; // 新增
  buttons[buttonCount].doubleClickTriggered = false; // 新增
  
  pinMode(pin, INPUT_PULLUP); // 使用内部上拉电阻
  buttonCount++;
}

int ButtonDetector::findButton(uint8_t pin) {
  for (int i = 0; i < buttonCount; i++) {
    if (buttons[i].pin == pin) {
      return i;
    }
  }
  return -1; // 未找到
}

ButtonEvent ButtonDetector::checkEvent(uint8_t pin, ButtonEvent eventType) {
  int index = findButton(pin);
  if (index == -1) return NO_EVENT;
  
  Button* btn = &buttons[index];
  unsigned long currentTime = millis();

  // 检测双击(在按下时触发)
  if (eventType == DOUBLE_CLICK && 
      !btn->doubleClickTriggered && // 新增：检查是否已触发
      btn->pressed && 
      currentTime - btn->lastReleaseTime < DOUBLE_CLICK_INTERVAL) {
    btn->lastPressTime = currentTime; // 重置时间防止重复触发
    btn->doubleClickTriggered = true; // 标记已触发
    return DOUBLE_CLICK;
  }
  
  // 检测单击(在释放时触发)
  if (eventType == SINGLE_CLICK && 
      !btn->singleClickTriggered && // 新增：检查是否已触发
      !btn->pressed && 
      !btn->longPressTriggered && 
      currentTime - btn->lastReleaseTime < CLICK_INTERVAL) {
    btn->singleClickTriggered = true; // 标记已触发
    return SINGLE_CLICK;
  }
  
  // 检测长按
  if (eventType == LONG_PRESS && 
      btn->pressed && 
      !btn->longPressTriggered && 
      currentTime - btn->lastPressTime > LONG_PRESS_TIME) {
    btn->longPressTriggered = true; // 标记已触发
    return LONG_PRESS;
  }
  
  return NO_EVENT;
}

void ButtonDetector::update() {
  unsigned long currentTime = millis();
  
  for (int i = 0; i < buttonCount; i++) {
    Button* btn = &buttons[i];
    
    // 读取当前状态(按下为LOW)
    bool currentState = digitalRead(btn->pin) == LOW;
    
    // 状态变化检测
    if (currentState != btn->pressed) {
      // 消抖处理
      if (currentTime - (btn->pressed ? btn->lastPressTime : btn->lastReleaseTime) > DEBOUNCE_DELAY) {
        btn->pressed = currentState;
        
        if (currentState) {
          // 按下事件
          btn->lastPressTime = currentTime;
          btn->longPressTriggered = false; // 重置长按标记
          btn->doubleClickTriggered = false; // 重置双击标记
        } else {
          // 释放事件
          btn->lastReleaseTime = currentTime;
          btn->singleClickTriggered = false; // 重置单击标记
        }
      }
    }
  }
}