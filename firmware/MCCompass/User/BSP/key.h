#ifndef KEY_H_
#define KEY_H_

#include "bsp.h"

/**
 * @addtogroup KEY_API
 * @{
 */

 /**
 * @brief 设置按钮的基础参数
 *
 * @param[in] tap2_time 双击最大间隔(ms)
 * @param[in] longpress_time 长按最小时间(ms)
 * @param[in] key_pin 按键的GPIO Pin
 * @param[in] key_port 按键的GPIO Port
 * @param[in] key_timer 用于处理状态机的定时器
 * @param[in] debounce_timer 用于消抖的定时器
 * @return 配置状态
 * @retval 0 正常
 * @retval 1 失败
 */
uint8_t KEY_Config_Init(uint16_t tap2_time, uint16_t longpress_time, uint16_t key_pin, GPIO_TypeDef* key_port, TIM_HandleTypeDef* key_timer, TIM_HandleTypeDef* debounce_timer);

 /**
 * @brief 获取按键事件并重置
 *
 * @return 事件状态
 */
uint8_t KEY_GetEvent(void);

 /**
 * @brief 获取按键按下状态
 *
 * @return 按键状态
 * @retval 0 按键按下
 * @retval 1 按键松开
 */
uint8_t KEY_GetStatus(void);

 /**
 * @brief 定时器中断回调函数
 *
 * @param[in] htim 中断的定时器
 */
void KEY_TIM_PeriodCallback(TIM_HandleTypeDef *htim);

 /**
 * @brief GPIO边缘中断回调
 *
 * @param[in] GPIO_Pin 中断的引脚
 */
void KEY_GPIO_EXTI_EdgeCallback(uint16_t GPIO_Pin);

/** @} */ // end of KEY_API

#endif /* KEY_H_ */
