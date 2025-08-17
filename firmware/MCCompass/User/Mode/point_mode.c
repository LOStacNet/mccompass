#include "point_mode.h"
#include "main_function.h"
#include <string.h>

static GPS_Data gps_data,home_gps_data;
static uint8_t has_located = 0;

// 检查GPS和QMC是否正常
uint8_t PointModeInit(void)
{
    if(dev_info.qmc == 0 || dev_info.gps == 0) return 1; // 没有必要的外设

    uint8_t res = 0;
    QMC_Data qmc_data;
    KEY_STATUS key_s = KEY_NONE;

    res += QMC_ReadMagneticField(&qmc_data);
    res += KEY_ReadStatus(&key_s);
    // 这里不读GPS，因为GPS数据不能保证必读到
    if(res != 0) return 1; // 读取函数无法使用

    // 初始化一些数据防止报错
    GetHome(&home_gps_data);
    GetHome(&gps_data);
    
    printf("Ponit Mode Ready:Ponit Home-%f-%f.\n",home_gps_data.dlat,home_gps_data.dlong);
    return 0; // 正常，可以进入该模式
}

void PointModeRun(void)
{
    int16_t dir_t;
    QMC_Data qmc_data;
    KEY_STATUS key_s = KEY_NONE;

    // 首先处理按键
    KEY_ReadStatus(&key_s);
    if(key_s == KEY_DOUBLE_CLICK) // 双击,重置家坐标
    {
        LED_PanelDisp(sys_in_config1);HAL_Delay(300);
        home_gps_data.dlat = UESTC_HOME_LAT;
        home_gps_data.dlong = UESTC_HOME_LONG;
        SetHome(&home_gps_data);
    }
    else if(key_s == KEY_SINGLE_CLICK) // 单击,记录当前位置为家
    {
        LED_PanelDisp(sys_in_config1);HAL_Delay(300);
        SetHome(&gps_data);
        GetHome(&home_gps_data);
    }
    else if(key_s == KEY_LONG_PRESS) // 长按，切换模式1
    {
        if(SwitchMode(1) == 0)
        {
            printf("Switch TO Compass Success.\n");
            HAL_Delay(1000);
            return;
        }
        printf("Switch TO Compass Fail.\n");
    }
    
    if(QMC_GetStatus()!= 0) 
    {// 数据还没准备好
        //printf("Not Ready.\n");
        HAL_Delay(70);
        return;
    }
    
    // 读取GPS数据
    dir_t = GPS_ReadPos(&gps_data);
    
    if(has_located == 0 && dir_t != 0) // 定位未成功过，阻止所有不成功定位往下运行
    {

         LED_PanelDisp(sys_in_config1);
         HAL_Delay(100);
         return;
    }
    else //定位成功过，沿用定位成果即可
    {
         has_located = 1;
    }
    
    //printf("GPS Pos %f %f To Home %f %f.\n",gps_data.dlat,gps_data.dlong,home_gps_data.dlat,home_gps_data.dlong);
    // 其余情况直接沿用数据计算方位角
    dir_t = (int16_t)GpsCalBearing(&gps_data, &home_gps_data); // 方位角-北方顺时针转多少角度指向gps2

    // 读取方向-北方在X轴顺时针转多少的方向上
    QMC_ReadMagneticField(&qmc_data);
    QmcCalib(&qmc_data, 1);
    dir_t = (int16_t)QmcCalAngle(&qmc_data) + dir_t;
    
    if(dir_t > 360) // 转了超过一圈，从0开始
        dir_t = dir_t - 360;
    dir_t = Angle2Dir(dir_t);
    
    // 刷新
    if(dir_t == dir|| dir_t > 28) return;
    dir = dir_t;
    LED_PanelDisp(compass_frame[dir]);
    
    HAL_Delay(50);
}


