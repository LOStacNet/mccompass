#include "main_function.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "compass_mode.h"
#include "point_mode.h"

/* System Data */
// QMC校准量
#define QMC_CAL_X 0
#define QMC_CAL_Y 0
#define QMC_CAL_XS 0.0001
#define QMC_CAL_YS 0.0001
#define QMC_CAL_S 10000
MODE_Init mode_init_table[] = {NetherModeInit, CompassModeInit, PointModeInit};
MODE_Run mode_run_table[] = {NetherModeRun, CompassModeRun, PointModeRun};

// 系统配置
typedef struct {
    /* QMC 校正值*/
    int16_t qmc_calib_x;
    int16_t qmc_calib_y;
    float qmc_x_scale;
    float qmc_y_scale;
    /* GPS家的位置 */
    float home_lat;
    float home_long;
}SysConfig;
static SysConfig sys_config;
static uint8_t mode_run_id; // 当前运行的模式id

/* API For System */

// 保存配置到存储设备 返回0:正常 返回1：BSP错误
uint8_t SaveConfig(void)
{
    uint8_t res=0;

    union{
        uint32_t fullcrc;
        uint8_t partcrc[4];
    }crcdata;
    
    uint8_t data_t[2+sizeof(SysConfig)+2]; //2帧头+20主体+2校验和=24字节，刚好3页
    uint8_t data_t2[2+sizeof(SysConfig)+2];
    //SysConfig* config_t = (SysConfig*)(data_t+2);这里不能用指针指向data_t中的一段，不然会导致非对齐内存访问进hardfault

    // 填入数据
    data_t[0] = 0xF0;data_t[1] = 0xF0;
    memcpy(data_t+2, &sys_config, sizeof(SysConfig)); // 避免直接访问指针
    // 计算校验和
    res = CRC_Calculate(data_t, 2+sizeof(SysConfig), &crcdata.fullcrc);
    if(res != 0) return 1; // BSP 层错误
    data_t[2+sizeof(SysConfig)] = crcdata.partcrc[1];
    data_t[2+sizeof(SysConfig)+1] = crcdata.partcrc[3];
    // 写入数据
    res = AT24_MemWrite(0, data_t, 2+sizeof(SysConfig)+2);
    if(res != 0) return 1; // BSP 层错误
    // 读取数据进行验证
    res = AT24_MemRead(0, data_t2, 2+sizeof(SysConfig)+2);
    if(res != 0) return 1; // BSP 层错误
    if(memcmp(data_t, data_t2, 2+sizeof(SysConfig)+2) != 0)
        return 1; // BSP 层错误

    return 0;
}

// 重制配置为初始值 返回0:正常 返回1：BSP错误
uint8_t ResetConfig(void)
{
    uint8_t res = 0;

    sys_config.home_lat = UESTC_HOME_LAT;
    sys_config.home_long = UESTC_HOME_LONG;
    sys_config.qmc_calib_x = QMC_CAL_X;
    sys_config.qmc_calib_y = QMC_CAL_Y;
    sys_config.qmc_x_scale = QMC_CAL_XS;
    sys_config.qmc_y_scale =  QMC_CAL_YS;
    res = SaveConfig();
    if(res == 1) return 1; // BSP 层错误

    return 0;
}

// 从存储设备中读取配置，若失败则初始化配置 返回0:正常 返回1：BSP错误 返回2：配置重制
uint8_t LoadConfig(void)
{
    uint8_t res=0;

    union{
        uint32_t fullcrc;
        uint8_t partcrc[4];
    }crcdata;
    
    SysConfig config_t;
    uint8_t data_t[2+sizeof(SysConfig)+2]; //2帧头+20主体+2校验和=24字节，刚好3页

    res = AT24_MemRead(0, data_t, 2+sizeof(SysConfig)+2);
    if(res != 0) return 1; // BSP 层错误
    // 校验数据是否正确
    res = CRC_Calculate(data_t, 2+sizeof(SysConfig), &crcdata.fullcrc);
    if(res != 0) return 1; // BSP 层错误
    // 校验帧头和校验和
    if(data_t[0] == 0xF0 && data_t[1] == 0xF0 && data_t[2+sizeof(SysConfig)] == crcdata.partcrc[1] && data_t[2+sizeof(SysConfig)+1] == crcdata.partcrc[3])
    {// 校验通过，读取配置
        memcpy(&config_t, data_t+2,  sizeof(SysConfig)); // 避免直接访问指针
        sys_config.home_lat = config_t.home_lat;
        sys_config.home_long = config_t.home_long;
        sys_config.qmc_calib_x = config_t.qmc_calib_x;
        sys_config.qmc_calib_y = config_t.qmc_calib_y;
        sys_config.qmc_x_scale = config_t.qmc_x_scale;
        sys_config.qmc_y_scale = config_t.qmc_y_scale;

        return 0; // 正常
    }
    else
    {//校验不通过，初始化配置
        res = ResetConfig();
        if(res != 0) return 1; // BSP 层错误

        return 2; // 重置配置
    }
}

/* API For Modes */
uint8_t dir=0; // 存储当前显示的帧

// 设置新的家位置
uint8_t SetHome(struct GPS_Data* gps_data)
{
    sys_config.home_lat = gps_data->dlat;
    sys_config.home_long = gps_data->dlong;
    return SaveConfig();
}

// 获取当前家的位置
void GetHome(struct GPS_Data* gps_data)
{
    gps_data->dlat = sys_config.home_lat;
    gps_data->dlong = sys_config.home_long;
}

// 切换到指定模式 0为地狱 返回1切换失败
uint8_t SwitchMode(uint8_t modeid)
{
    LED_PanelDisp(sys_in_config);
    
    if(modeid > sizeof(mode_init_table)/sizeof(MODE_Init))
        return 1; // 索引超限
    
    if(mode_init_table[modeid]() != 0)
        return 1; // 切换失败
    
    mode_run_id = modeid; // 切换模式
    return 0;
}

//随机获取一个方向-你怎么跑地狱去了
uint8_t GetDirFromNether(void) 
{
    srand((unsigned int)HAL_GetTick()); // 使用系统时钟作为种子
    return (uint8_t)(rand()%29); // 生成一个0-28的随机数
}

//根据XY计算角度-从X轴正方向顺时针0-360
float QmcCalAngle(struct QMC_Data* qmc_data)
{
    float deg = atan2f((float)qmc_data->y,(float)qmc_data->x)*180.0f/3.14159f; // 计算角度输出-pi~pi
    deg = -deg; // 逆时针转顺时针
    if(deg < 0) deg += 360; // 转换到0~360
    return deg;
}

// 校正XY数据 mode=0-更新校正值 mode=1-对数据进行校正
void QmcCalib(struct QMC_Data* qmc_data, uint8_t mode)
{
    if(dev_info.qmc == 0) // 没有设备，停止
        return;

    if(mode == 1) // 校正数据,让中心回到原点,大小不重要
    {
        qmc_data->x = (qmc_data->x - sys_config.qmc_calib_x)*sys_config.qmc_x_scale*QMC_CAL_S;
        qmc_data->y = (qmc_data->y - sys_config.qmc_calib_y)*sys_config.qmc_y_scale*QMC_CAL_S;
        return;
    }
    // mode==0 重新校准

    int16_t max_y=INT16_MIN,min_y=INT16_MAX,max_x=INT16_MIN,min_x=INT16_MAX;
    //int16_t max_z=INT16_MIN,min_z=INT16_MAX;

    //设置显示为固定显示
    LED_PanelDisp(sys_in_config);

    //4s内多次采样获取极值
    if(QMC_ReadMagneticField(qmc_data)!=0) // 初次读取失败，直接返回
        return;
    for(uint8_t i=0; i<100 ;i++) // 20s
    {
        QMC_ReadMagneticField(qmc_data);
        // 更新最大值和最小值
        if(qmc_data->x < min_x) min_x = qmc_data->x;
        if(qmc_data->y < min_y) min_y = qmc_data->y;
        //if(qmc_data->z < min_z) min_z = qmc_data->z;

        if(qmc_data->x > max_x) max_x = qmc_data->x;
        if(qmc_data->y > max_y) max_y = qmc_data->y;
        //if(qmc_data->z > max_z) max_z = qmc_data->z;

        HAL_Delay(200); // 200ms对10Hz绰绰有余
    }
    sys_config.qmc_calib_x = (min_x + max_x)/2;
    sys_config.qmc_calib_y = (min_y + max_y)/2;
    //sys_config.qmc_calib_z = (min_z + max_z)/2;
    
    sys_config.qmc_x_scale = 2.0f / (max_x - min_x);
    sys_config.qmc_y_scale = 2.0f / (max_y - min_y);

    qmc_data->x = (qmc_data->x - sys_config.qmc_calib_x)*sys_config.qmc_x_scale*QMC_CAL_S;
    qmc_data->y = (qmc_data->y - sys_config.qmc_calib_y)*sys_config.qmc_y_scale*QMC_CAL_S;

    SaveConfig();
}

// 计算位置1到位置2的方位角-0~360
float GpsCalBearing(struct GPS_Data* gps_1, struct GPS_Data* gps_2)
{
    // 方位角：是从某点的指北经线起，依顺时针方向到目标方向线之间的地表夹角
    // 这里使用球模型进行计算，但实际上不需要这么精确，应该平面模型即可

    if (gps_1->dlat == gps_2->dlat && gps_1->dlong == gps_2->dlong) {
        return 0; // 相同点，返回0
    }

    float rlat1 = gps_1->dlat * 3.14159f/180.0f;
    float rlong1 = gps_1->dlong * 3.14159f/180.0f;
    float rlat2 = gps_2->dlat * 3.14159f/180.0f;
    float rlong2 = gps_2->dlong * 3.14159f/180.0f;

    float numerator = sinf(rlong2 - rlong1) * cosf(rlat2);
    float denominator = cosf(rlat1) * sinf(rlat2) - sinf(rlat1) * cosf(rlat2) * cosf(rlong2 - rlong1);
    float x = atan2f(numerator, denominator);
    x = x * 180.0f/3.14159f;

    if(x < 0) x=x+360.0f;
    
    return x;
}

//根据角度计算动画帧索引-从X轴正方向开始顺时针0-360
uint8_t Angle2Dir(int16_t angle)
{
    if(angle < 0 || angle > 360) // 超限，从地狱获取坐标
        return GetDirFromNether();
    
    if (angle > 353) {
        angle = 3; // 特别处理的情况
    }
    uint8_t interval_index = (uint8_t)((angle + 180.0/29) / (360.0/29));
    return interval_index;
}

/* Nether Mode */
// 哎呀 你怎么跑下界来了
uint8_t NetherModeInit(void)
{
    return 0;
}

void NetherModeRun(void)
{
    // 处理按键
    KEY_STATUS key_s = KEY_NONE;
    KEY_ReadStatus(&key_s);
    if(key_s == KEY_DOUBLE_CLICK) // 双击进行重置
    {
        printf("Start Reset In Nether.\n");
        ResetConfig();
    }
    else if(key_s == KEY_SINGLE_CLICK) // 单击，尝试切换到第一个有效状态
    {
        if(SwitchMode(1) == 0)
        {
            printf("Switch TO World Success.\n");
            return;
        }
        printf("Switch TO World Fail.\n");
    }

    // 随机显示一个方向
    uint8_t frame = GetDirFromNether();
    LED_PanelDisp(compass_frame[frame]);
    HAL_Delay(100);
}

/* API For Main */
void SYS_Init(void)
{
    uint8_t res = 0;
    printf("Built in :%s %s\n", __DATE__, __TIME__);
    printf("Built by LO_StacNet.\n");
    printf("Start Init...\n");
    HAL_Delay(1000); // Wait 1s for init

    // 基础外设必须完成初始化
    res += LED_PanelInit();
    res += KEY_Init();
    res += CRC_Init();
    res += BAT_Init();
    if(res != 0) // STM32本身的外设都有问题了
    {
        while(1)
        {
            printf("Hard Error Occurred!\n");
            LED_Control(2);
            HAL_Delay(1000);
        }
    }
    // 非基础外设可以视模式要求完成,信息记录在dev_info中
    res = AT24_Init();
    res = QMC_Init();
    res = GPS_Init();
    
    // 可选外设显示
    printf("Available Dev:EEPROM-%d | QMC-%d | GPS-%d .\n",dev_info.eeprom,dev_info.qmc,dev_info.gps);

    // 读取配置
    if(dev_info.eeprom)
    {
        if(KEY_ReadValue() == 0) 
        {// 按键启动时按下, 重置设备
            res = ResetConfig();
            printf("Key Reset Config.\n");
        }
        else
        {// 从存储中加载
            res = LoadConfig();
        
            if(res == 2)
            {
                printf("Config Not Init:Reset Config.\n");
            }
            else if(res == 1)
            {   
                ResetConfig(); // 将内存中设置初始化(虽然还是会保存失败)
                printf("Load Config Error:Use default value.\n");
            }
            else
            {
                printf("Load Config Success.\n");
            }
        }
        
        printf("Config: Home:%f %f | Calib: %d %d %f %f.\n",sys_config.home_lat,sys_config.home_long,sys_config.qmc_calib_x,sys_config.qmc_calib_y,sys_config.qmc_x_scale,sys_config.qmc_y_scale);
    }

    // 尝试切换到第一个有效模式
    if(SwitchMode(1) == 0)
    {
        printf("Switch TO World Success.\n");
    }
    else // 切换失败，进入地狱
    {
        printf("Switch TO World Fail.\n");
        SwitchMode(0);
    }
    HAL_Delay(100);
    printf("Init Done.\n");
}

void SYS_Run(void)
{
    // 运行模式主功能
    mode_run_table[mode_run_id]();
    
    LED_Control(2);
}


