#include "key.h"

enum key_internal_state{
    KEY_NOT_USE=0,      // 未启用
    KEY_IDLE,           // 按键空闲
    KEY_DOWN1,          // 第一次按下期间
    KEY_ON1,            // 第一次松开后期间
    KEY_DOWN2,          // 第二次按下期间
    KEY_LONGPRESS,      // 长按
};

struct Key_Struct
{
    uint8_t debounce_time;              // 消抖时间
    uint16_t tap2_time;                 // 双击最大间隔
    uint16_t longpress_time;            // 长按最小时间

    uint16_t key_pin;                   // 按键引脚
    GPIO_TypeDef* key_port;             // 关联的IO口
    TIM_HandleTypeDef* key_timer;       // 关联的定时器
    TIM_HandleTypeDef* debounce_timer;  // 用于消抖的定时器
    volatile uint8_t internel_state;    // 内部按键状态
    volatile uint8_t key_status;        // 按键电平状态
    volatile uint16_t press_time;                // 按下时间计数
    volatile uint16_t wait_time;                 // 双击等待时间计数

    volatile uint8_t key_event;                  // 事件输出
};

static struct Key_Struct hkey={.internel_state=KEY_NOT_USE,.key_event=0};

inline static void KEY_TimerStartMs(uint16_t ms, struct Key_Struct* key)
{
    __HAL_TIM_SET_AUTORELOAD(key->key_timer,ms);
    HAL_TIM_Base_Start_IT(key->key_timer);
}

uint8_t KEY_Config_Init(uint16_t tap2_time, uint16_t longpress_time, uint16_t key_pin, GPIO_TypeDef* key_port, TIM_HandleTypeDef* key_timer, TIM_HandleTypeDef* debounce_timer)
{
    if(tap2_time > longpress_time) return 1;

    hkey.debounce_time = 10; // 10ms 消抖
    hkey.tap2_time = tap2_time;
    hkey.longpress_time = longpress_time;

    hkey.key_port = key_port;
    hkey.key_pin = key_pin;
    hkey.key_timer = key_timer;
    hkey.debounce_timer = debounce_timer;
    // 开启按键
    hkey.press_time = 0;
    hkey.wait_time = 0;
    hkey.internel_state = KEY_IDLE;
    hkey.key_status = HAL_GPIO_ReadPin(hkey.key_port, hkey.key_pin); // 更新初始状态

    return 0;
}

uint8_t KEY_GetEvent(void)
{
    struct Key_Struct* key = &hkey;
    uint8_t event_t = key->key_event;
    key->key_event = 0; // 重置

    return event_t;
}

uint8_t KEY_GetStatus(void)
{
    struct Key_Struct* key = &hkey;

    return key->key_status;
}

void KEY_GPIO_EXTI_EdgeCallback(uint16_t GPIO_Pin)
{
    struct Key_Struct* key = &hkey;
    if(key->internel_state == KEY_NOT_USE) return; // 按键未启动
    if (GPIO_Pin != key->key_pin) return;
    // 消抖定时器
    __HAL_TIM_SET_AUTORELOAD(key->debounce_timer,key->debounce_time);
    HAL_TIM_Base_Start_IT(key->debounce_timer);
}

void KEY_TIM_PeriodCallback(TIM_HandleTypeDef *htim)
{
    struct Key_Struct* key = &hkey;
    if(key->internel_state == KEY_NOT_USE) return; // 按键未启动
    if(htim == key->debounce_timer) // 消抖
    {
        uint8_t pin_s = HAL_GPIO_ReadPin(key->key_port, key->key_pin);
        if(pin_s != key->key_status) // 出现状态变换
        {
            key->key_status = pin_s;
            if(HAL_TIM_Base_GetState(key->key_timer) != HAL_TIM_STATE_BUSY)// 启动按键状态管理定时器
                KEY_TimerStartMs(10,key); 
        }

        return;
    }
    if (htim != key->key_timer) return;

    switch (key->internel_state) {
        case KEY_IDLE: // 空闲状态按键变化
            if(key->key_status == 0) // 按键按下
            {
                key->internel_state = KEY_DOWN1;
                key->press_time = key->debounce_time+10; // 加上经过的时间
                KEY_TimerStartMs(50,key); // 对按下时间计时
            }
            else // 按键松开
            {
                //do nothing
            }
            break;

        case KEY_DOWN1: // 第一次按下期间
            key->press_time += 50;
            if (key->key_status == 0) 
            {// 按键按下，继续记录时间
                if(key->press_time >= key->longpress_time) // 达到设定长按阈值
                {
                    key->internel_state = KEY_LONGPRESS;
                    key->key_event = 3; //长按事件
                }
                KEY_TimerStartMs(50,key); // 保持状态机运作,20ms检查一次是否松开
            } 
            else 
            {// 按键松开,进入双击检测
                key->internel_state = KEY_ON1;
                KEY_TimerStartMs(50,key); // 保持状态机运作，50ms后再次检测
            }
            break;
        
        case KEY_ON1:
            key->wait_time += 50;
            if(key->key_status == 0) // 按键再次按下,是双击
            {
                key->internel_state = KEY_DOWN2;
                key->key_event = 2; //双击事件
            }
            else // 按键依然松开，计时
            {
                if(key->wait_time >= key->tap2_time) // 等待时间超过设置值,说明不是双击
                {
                    key->press_time = 0;
                    key->wait_time = 0;
                    key->internel_state = KEY_IDLE;

                    key->key_event = 1; //单击事件
                    return;
                }
            }
            KEY_TimerStartMs(50,key); // 保持状态机运作,50ms检查一次是否松开
            break;

        case KEY_DOWN2:
            if(key->key_status == 0) // 依然按下，无操作
            {
                KEY_TimerStartMs(200,key); // 保持状态机运作,200ms检查一次是否松开
            }
            else // 松开，复位按钮，停止状态机运作
            {
                key->press_time = 0;
                key->wait_time = 0;
                key->internel_state = KEY_IDLE;
                return;
            }
            break;

        case KEY_LONGPRESS:
            if(key->key_status == 0) // 依然按下，无操作
            {
                //key->press_time += 200; // 继续计时
                KEY_TimerStartMs(200,key); // 保持状态机运作,200ms检查一次是否松开
            }
            else // 松开，复位按钮，停止状态机运作
            {
                key->press_time = 0;
                key->wait_time = 0;
                key->internel_state = KEY_IDLE;
                return;
            }
            break;

        default:
            break;
    }
}

