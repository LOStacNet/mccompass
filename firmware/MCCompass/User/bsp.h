#ifndef BSP_H_
#define BSP_H_
/* Include System Header */
#include <stdio.h>
#include "main.h"
#include "adc.h"
#include "crc.h"
#include "dma.h"
#include "i2c.h"
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Include User Header */

/**
 * @addtogroup BSP_API
 * @{
 */
 
 /**
 * @brief 设备表
 *
 * 用于存储设备信息。
 */
struct Device_Info {
    uint8_t eeprom;  /**< AT24C02 */
    uint8_t qmc;    /**< QMC5883L */
    uint8_t gps;    /**< GPS */
};
extern struct Device_Info dev_info;

 /**
 * @brief GPS 数据结构体
 *
 * 用于传递位置信息。
 */
typedef struct GPS_Data {
    float dlat;  /**< 纬度 - 北纬正南纬负 */
    float dlong; /**< 经度 - 东经正西经负 */
    // float dalt; /**< 高度（可选） */
} GPS_Data;

/**
 * @brief QMC 数据结构体
 *
 * 存放三轴磁场数据的结构体。
 */
typedef struct QMC_Data {
    int16_t x; /**< X 轴磁场数据 */
    int16_t y; /**< Y 轴磁场数据 */
    int16_t z; /**< Z 轴磁场数据 */
} QMC_Data;

/**
 * @brief 按键状态枚举
 *
 * 表示按钮的三种按下状态，分别为单击、双击、长按。
 */
typedef enum {
    KEY_NONE = 0,          /**< 无事件 */
    KEY_SINGLE_CLICK,     /**< 按键单击 */
    KEY_DOUBLE_CLICK,     /**< 按键双击 */
    KEY_LONG_PRESS        /**< 按键长按 */
} KEY_STATUS;

/**
 * @brief 控制LED灯
 *
 * @param[in] com 命令：0-灯灭 1-灯亮 2-翻转
 */
void LED_Control(uint8_t com);

/**
 * @brief 初始化 LED 面板
 *
 * 初始化 SPI、DMA 等相关外设，包括硬件初始化以及设置初始界面。
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t LED_PanelInit(void);

/**
 * @brief 刷新 LED 面板显示
 *
 * 将 pixel 中的数据刷新到 LED 上。如果上次刷新未完成，返回错误码。该函数构造要发送的数据，并通过 SPI+DMA 进行无阻塞刷新。
 *
 * @param[in] pixel 要刷新的像素信息，固定长度 40 个，RGB565 格式
 * @return 刷新结果
 * @retval 0 正常
 * @retval 1 设备忙（上次刷新未完成）
 * @retval 2 刷新失败
 */
uint8_t LED_PanelDisp(const uint16_t pixel[]);

/**
 * @brief 初始化 GPS 外设
 *
 * 包括硬件初始化以及串口配置 GPS 输出模式。同时检测是否存在 GPS 设备。
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t GPS_Init(void);

/**
 * @brief 读取 GPS 定位数据
 *
 * @param[out] gps_data 读取到的位置信息
 * @return 读取结果
 * @retval 0 正常
 * @retval 1 定位无效
 * @retval 2 读取失败
 */
uint8_t GPS_ReadPos(struct GPS_Data* gps_data);

/**
 * @brief 初始化 QMC 磁场传感器
 *
 * 包括 IIC 硬件初始化以及配置传感器。同时检测是否存在 QMC 设备。
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 没有 QMC 设备
 * @retval 2 初始化失败
 */
uint8_t QMC_Init(void);

/**
 * @brief 读取 QMC 磁场传感器数据
 *
 * @param[out] qmc_data 读取到的磁场信息
 * @return 读取结果
 * @retval 0 正常
 * @retval 1 读取失败
 */
uint8_t QMC_ReadMagneticField(struct QMC_Data* qmc_data);

/**
 * @brief 获取 QMC 数据状态
 *
 * 返回 QMC 数据是否准备完成，可以直接读取引脚或者寄存器获取信息。
 *
 * @return 数据状态
 * @retval 0 数据准备完成
 * @retval 1 数据未准备完成
 */
uint8_t QMC_GetStatus(void);

/**
 * @brief 初始化 EEPROM
 *
 * 包括 IIC 硬件初始化以及配置。同时检测是否存在 EEPROM。
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 没有 ROM 设备
 * @retval 2 初始化失败
 */
uint8_t AT24_Init(void);

/**
 * @brief 从 EEPROM 中读取数据
 *
 * 从 EEPROM 中指定地址读取指定长度数据。当数据超长时，不读取，返回错误。
 *
 * @param[in] addr 读取起始地址
 * @param[out] data 存放读取的数据
 * @param[in] length 要读取的长度
 * @return 读取结果
 * @retval 0 正常
 * @retval 1 读取失败
 */
uint8_t AT24_MemRead(uint8_t addr, uint8_t data[], uint16_t length);

/**
 * @brief 向 EEPROM 中写入数据
 *
 * 向 EEPROM 中指定地址写入指定长度数据。当数据超长时，不写入，返回错误。写入多字节时，需要地址页对齐。
 *
 * @param[in] addr 起始地址
 * @param[in] data 存放要写入的数据
 * @param[in] length 要写入的长度
 * @return 写入结果
 * @retval 0 正常
 * @retval 1 写入失败
 */
uint8_t AT24_MemWrite(uint8_t addr,uint8_t data[], uint16_t length);

/**
 * @brief 初始化 CRC 计算组件
 *
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t CRC_Init(void);

/**
 * @brief 计算数据的 CRC 值
 *
 * @param[in] data 存放要计算的数据
 * @param[in] length 要计算数据的长度(bytes)
 * @param[out] result 存放计算结果
 * @return 计算结果
 * @retval 0 正常
 * @retval 1 计算失败
 */
uint8_t CRC_Calculate(const uint8_t data[], uint32_t length, uint32_t* result);

/**
 * @brief 初始化读取电池电压的外设
 *
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t BAT_Init(void);

/**
 * @brief 读取电池电量
 *
 * @param[out] status 电池电量（百分制）
 * @return 读取结果
 * @retval 0 正常
 * @retval 1 读取失败
 */
uint8_t BAT_ReadStatus(uint8_t* status);

/**
 * @brief 初始化按键外设
 *
 * 包括硬件初始化以及必要的初始化步骤。
 *
 * @return 初始化结果
 * @retval 0 正常
 * @retval 1 初始化失败
 */
uint8_t KEY_Init(void);

/**
 * @brief 查询按键状态
 *
 * 无阻塞的查询按键最新的状态。按键状态具体的判断逻辑在中断中实现。
 *
 * @param[out] key_status 按键的状态
 * @return 查询结果
 * @retval 0 正常
 * @retval 1 读取失败
 */
uint8_t KEY_ReadStatus(KEY_STATUS* key_status);

/**
 * @brief 读取按键当前值
 *
 * 直接读取按键当前的值。
 *
 * @return 按键值
 * @retval 0 按键按下
 * @retval 1 按键松开
 */
uint8_t KEY_ReadValue(void);

/** @} */ // end of BSP_API

#endif /*BSP_H_*/
