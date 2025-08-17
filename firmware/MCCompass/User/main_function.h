#ifndef MAIN_FUNCTION_H_
#define MAIN_FUNCTION_H_
#include "bsp.h"
#include "pic.h"

// 时间广场中心
#define UESTC_HOME_LAT   (30.751941f)
#define UESTC_HOME_LONG  (103.92747f)

/* Modes Define */
typedef uint8_t (*MODE_Init)(void); // 模式初始化函数，返回0为可以进入，返回1为无法进入
typedef void (*MODE_Run)(void); // 模式运行函数，在主循环运行
uint8_t NetherModeInit(void);
void NetherModeRun(void);

/* API For Modes */
extern uint8_t dir; // 当前显示的帧
uint8_t SwitchMode(uint8_t modeid); // 切换到指定模式 modeid=0为地狱 返回1切换失败
uint8_t SetHome(struct GPS_Data* gps_data); // 设置新的家位置
void GetHome(struct GPS_Data* gps_data); // 获取当前家的位置

float QmcCalAngle(struct QMC_Data* qmc_data); //根据XY计算北方的角度-从X轴正方向顺时针0-360
void QmcCalib(struct QMC_Data* qmc_data, uint8_t mode); // 校正XY数据 mode=0-更新校正值 mode=1-对数据进行校正
float GpsCalBearing(struct GPS_Data* gps_1, struct GPS_Data* gps_2); // 计算位置1到位置2的方位角-0~360
uint8_t Angle2Dir(int16_t angle); //根据角度计算动画帧索引-从X轴正方向开始顺时针0-360
uint8_t GetDirFromNether(void); //随机获取一个方向-你怎么跑地狱去了

/* API For Main */
void SYS_Init(void); // 放到初始化中
void SYS_Run(void); // 放到while中

#endif /* MAIN_FUNCTION_H_ */
