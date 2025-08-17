#ifndef GPS_H_
#define GPS_H_
#include "bsp.h"

/**
 * @addtogroup GPS_API
 * @{
 */

 /**
 * @brief 初始化 ATGM336H-5N 外设
 *
 * 通过接收时候超时和接收数据中有无特定字符判断是否存在设备，同时开启DMA传输
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t ATGM_Init(void);

/**
 * @brief 读取 GPS 定位数据
 *
 * 在DMA接收完成后，解析GPS数据，并判断是否正常。同时，重新开始DMA接收
 *
 * @param[in] dlat 读取到的维度
 * @param[in] dlong 读取到的经度
 * @return 读取结果
 * @retval 0 正常
 * @retval 1 数据未准备完成
 * @retval 2 定位数据无效
 * @retval 3 重启接收失败
 */
uint8_t ATGM_ParseGpsBuffer(float* dlat, float* dlong);

/**
 * @brief DMA中断处理
 *
 * 接收指定长度数据后判断其中有无关键数据信息，若没有再次开启接收。
 *
 * @param[in] huart 
 */
void ATGM_Int_Handle(UART_HandleTypeDef* huart, uint16_t size);

/** @} */ // end of GPS_API

#endif /* GPS_H_*/
