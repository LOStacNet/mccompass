#include "compass_mode.h"
#include "main_function.h"
#include <math.h>

// 初始化模式：检查环境和初始化
uint8_t CompassModeInit(void)
{
    if(dev_info.qmc == 0) return 1; // 没有必要的外设

    uint8_t res = 0;
    QMC_Data qmc_data;
    KEY_STATUS key_s = KEY_NONE;

    res += QMC_ReadMagneticField(&qmc_data);
    res += KEY_ReadStatus(&key_s);
    if(res != 0) return 1; // 读取函数无法使用
    
    printf("Compass Mode Ready.\n");
    return 0; // 正常，可以进入该模式
}

// 运行函数：执行主逻辑
void CompassModeRun(void)
{
    int16_t dir_t;
    QMC_Data qmc_data;
    KEY_STATUS key_s = KEY_NONE;

    // 首先处理按键
    KEY_ReadStatus(&key_s);
    if(key_s == KEY_DOUBLE_CLICK) // 双击进行校准
    {
        printf("Start QMC Calibrate, Please Run around.\n");
        QmcCalib(&qmc_data, 0);
    }
    else if(key_s == KEY_SINGLE_CLICK) // 单击，传送到地狱
    {
        if(SwitchMode(0) == 0)
        {
            printf("Switch TO Nether Success.\n");
            return;
        }
    }
    else if(key_s == KEY_LONG_PRESS) // 长按，切换模式2
    {
        if(SwitchMode(2) == 0)
        {
            printf("Switch TO Point Home Success.\n");
            HAL_Delay(1000);
            return;
        }
        printf("Switch TO Point Home Fail.\n");
    }
    if(QMC_GetStatus()!= 0) 
    {// 数据还没准备好
        //printf("Not Ready.\n");
        HAL_Delay(70);
        return;
    }
    
    QMC_ReadMagneticField(&qmc_data);
    QmcCalib(&qmc_data, 1);
    dir_t = (int16_t)QmcCalAngle(&qmc_data);
    //printf("QMC Data:X-%d Y-%d Angle:%d.\n",qmc_data.x,qmc_data.y,dir_t);
#if POINT_TO_N // 指向北方-无需操作
    dir_t = dir_t;
#else // 指向南方-加180度
    dir_t = dir_t + 180;
    if(dir_t > 360) //超过了一圈，减去
        dir_t = dir_t - 360;
#endif
    dir_t = Angle2Dir(dir_t);
    //printf("Compass Get Dir:%d.\n",dir_t);

    if(dir_t == dir || dir_t > 28) 
    {
        HAL_Delay(70);
        return;
    }
    dir = dir_t;
    LED_PanelDisp(compass_frame[dir]);
    
    HAL_Delay(70);
}

