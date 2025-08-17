#ifndef WS2812_H_
#define WS2812_H_
#include "bsp.h"

/**
 * @addtogroup WS_API
 * @{
 */

#define WS_LED_NUM 40

#define WS_WHITE (0xFFFF)
#define WS_BLACK (0x0000)
#define WS_RED   (0xF800)
#define WS_GREEN (0x07E0) 
#define WS_BLUE  (0x001F)


/**
 * @brief 初始化WS面板颜色为红
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t WS_Init(void);

/**
 * @brief 绘制WS面板为单颜色
 *
 * @param[in] color 颜色(RGB565)
 * @param[in] length 长度
 * @param[in] brightness 亮度(0-100)
 * @return 绘制结果
 * @retval 0 正常
 * @retval 1 SPI忙
 * @retval 2 绘制失败
 */
uint8_t WS_PrintColor(uint16_t color, uint16_t length, uint8_t brightness);

/**
 * @brief 刷新像素数据到WS面板
 *
 * @param[in] color 颜色数组(RGB565)
 * @param[in] length 长度
 * @param[in] brightness 亮度(0-100)
 * @return 绘制结果
 * @retval 0 正常
 * @retval 1 SPI忙
 * @retval 2 绘制失败
 */
uint8_t WS_Update(const uint16_t* pixel, uint16_t length, uint8_t brightness);

/** @} */ // end of WS_API

#endif /* WS2812_H_ */
