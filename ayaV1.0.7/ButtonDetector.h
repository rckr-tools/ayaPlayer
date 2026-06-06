#ifndef ButtonDetector_h
#define ButtonDetector_h

#include <Arduino.h>

// 按钮事件类型
enum ButtonEvent {
  NO_EVENT,
  SINGLE_CLICK,
  DOUBLE_CLICK,
  LONG_PRESS
};

class ButtonDetector {
public:
  // 初始化按钮检测器
  ButtonDetector();
  
  // 添加要检测的按钮
  void addButton(uint8_t pin);
  
  // 检测特定事件
  ButtonEvent checkEvent(uint8_t pin, ButtonEvent eventType);
  
  // 更新所有按钮状态(需在loop中定期调用)
  void update();

private:
  struct Button {
    uint8_t pin;                  // 按钮引脚
    uint8_t state;                // 当前状态
    unsigned long lastPressTime;  // 上次按下时间
    unsigned long lastReleaseTime;// 上次释放时间
    bool pressed;                 // 当前是否按下
    bool longPressTriggered;      // 长按已触发标志
    bool singleClickTriggered;    // 新增：单击已触发标志
    bool doubleClickTriggered;    // 新增：双击已触发标志
  };

  static const uint8_t MAX_BUTTONS = 10;  // 最大支持按钮数
  Button buttons[MAX_BUTTONS];            // 按钮数组
  uint8_t buttonCount = 0;                // 当前按钮数量
  
  // 时间参数(可根据需要调整)
  const unsigned long DEBOUNCE_DELAY = 20;       // 消抖时间(ms)
  const unsigned long CLICK_INTERVAL = 250;       // 单击时间窗口(ms)
  const unsigned long DOUBLE_CLICK_INTERVAL = 300; // 双击间隔(ms)
  const unsigned long LONG_PRESS_TIME = 500;      // 长按时间(ms)
  
  // 查找按钮索引
  int findButton(uint8_t pin);
};

#endif