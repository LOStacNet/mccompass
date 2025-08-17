#include "gps.h"
#include <string.h>
#include <stdlib.h>

/* User Define*/
#define GPS_BUFFER_SIZE (1024) 
#define GPS_UART_HANDLE huart1

/* User Data*/
static char uart_buffer[GPS_BUFFER_SIZE+1];
static volatile uint8_t data_ready = 0; // 接收到了需要的数据
static char* volatile gps_str=NULL;

static float dms_to_decimal(const char *dms_str) {
    char t_str[10] = {0};
    const char *dot = strchr(dms_str, '.');
    
    if (!dot || dot == dms_str) return 0.0f;
    
    // 提取度数部分
    uint8_t degrees_len = dot - dms_str - 2;
    strncpy(t_str, dms_str, degrees_len);
    int degrees = atoi(t_str);
    
    // 提取分钟部分
    strncpy(t_str, dot - 2, sizeof(t_str) - 1);
    
    // 计算十进制度数
    float minutes = atof(t_str);
    
    return (float)degrees + minutes / 60.0f;
}

/* User Function*/
uint8_t ATGM_Init(void)
{
    uint8_t res = 0;

    //MX_UART_Init();//CubuMx生成
    uart_buffer[0] = '\0'; // 清空缓冲区

    // 收一小段判断是否存在GPS设备
    res = HAL_UART_Receive(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE/2,2000); // 不关闭Overrun这里必超时
    if(res != HAL_OK) return 1;
    uart_buffer[GPS_BUFFER_SIZE/2] = '\0'; //末尾添加字符串结尾
    if(strstr(uart_buffer,"$G")==NULL && strstr(uart_buffer,"$B")==NULL) // 两个开头都没有，说明不可能是GPS数据
    {
        return 1;
    }

    //开始接收
    res = HAL_UARTEx_ReceiveToIdle_DMA(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE);
    if(res != HAL_OK) return 1;

    return 0;
}
# include "stdio.h"
uint8_t ATGM_ParseGpsBuffer(float* dlat, float* dlong)
{
    if(data_ready == 0) // GPS 没开始接收数据
    {
        data_ready = 1; //Start Rx
        HAL_UARTEx_ReceiveToIdle_DMA(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE);
        return 1;
    }
    else if(data_ready == 1) // GPS 正在接收数据，但还没收到
    {
        return 1;
    }
    // data_ready == 2(GNGLL)或者3(GNRMC) 接收到目标数据
    uint8_t status_index,lat_index,long_index;
    if(data_ready == 2){status_index = 6;lat_index = 1;long_index = 3;}
    else if(data_ready == 3){status_index = 2;lat_index = 3;long_index = 5;}
    data_ready = 0;

    uint8_t res = 0;
    //先检查数据是否有效
    char* cpos = strchr(gps_str,'V');
    if(cpos) // GPGLL字段中有V，数据无效
    {
        res = HAL_UARTEx_ReceiveToIdle_DMA(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE);
        //TODO: Handle bad res
        data_ready = 0; 
        return 2; 
    }

    char* fields[7]; // 存储所有分割后字段
    uint8_t i = 0;
    char* token = strtok(gps_str, ",");
    while (token != NULL && i < 7) // 先将所有字段分出
    {
        fields[i++] = token;
        token = strtok(NULL, ",");
    }

    // 检查定位状态
    if(fields[status_index][0] == 'V') // 定位数据无效
    {
        res = HAL_UARTEx_ReceiveToIdle_DMA(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE);
        //TODO: Handle bad res
        return 2; 
    }

    float lat_t = dms_to_decimal(fields[lat_index]);
    if(fields[lat_index+1][0] == 'S') lat_t = -lat_t; // 在南半球
    float long_t = dms_to_decimal(fields[long_index]);
    if(fields[long_index+1][0] == 'W') lat_t = -lat_t; // 在西经
    
    *dlat = lat_t;*dlong = long_t;

    // 结束，重新开始一轮接收
    res = HAL_UARTEx_ReceiveToIdle_DMA(&GPS_UART_HANDLE,(uint8_t*)uart_buffer,GPS_BUFFER_SIZE);
    if(res != HAL_OK) return 3; // 开始接收失败
    
    return 0;
}

//中断回调-DMA接收满回调或串口空闲回调
void ATGM_Int_Handle(UART_HandleTypeDef* huart, uint16_t size)
{
    if(size == GPS_BUFFER_SIZE/2 ) return; // DMA half中断
    if(huart != &GPS_UART_HANDLE) return;
    if(data_ready != 1) return; // 串口空闲中断后又触发了DMA传输完成中断，或者是意外触发
    if(size <= 240) // 接收的东西太少了,比没定位的都少
    {
        data_ready = 0;
        return;
    }

    char* data_start;
    char* data_end;
    uart_buffer[size] = '\0'; //末尾添加字符串结尾
    // 判断缓冲区是否存在需要的数据
    data_start = strstr(uart_buffer, "$GNGLL");
    data_end = strstr(uart_buffer, "$GPGSA");
    if(data_end == NULL)// 由于GPS型号问题，可能是"GNGSA"
        data_end = strstr(uart_buffer, "$GNGSA");
    if(data_start != NULL && data_end != NULL && data_start<data_end) //找到GNGLL
    {
        *data_end = '\0';
        gps_str = data_start;
        data_ready = 2;
        return;
    }
    data_start = strstr(uart_buffer, "$GNRMC");
    data_end = strstr(uart_buffer, "$GNVTG");
    if(data_start != NULL && data_end != NULL && data_start<data_end) //找到GNRMC
    {
        *data_end = '\0';
        gps_str = data_start;
        data_ready = 3;
        return;
    }

    data_ready = 0; // 什么东西都没有
}
