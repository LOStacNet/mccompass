#include "qmc5883p.h"
// QMC5883P
#define QMC5883P_ADDR               0x58
#define QMC5883P_ID			        0x00
#define QMC5883P_DATA_READ_X_LSB	0x01
#define QMC5883P_DATA_READ_X_MSB	0x02
#define QMC5883P_DATA_READ_Y_LSB	0x03
#define QMC5883P_DATA_READ_Y_MSB	0x04
#define QMC5883P_DATA_READ_Z_LSB	0x05
#define QMC5883P_DATA_READ_Z_MSB	0x06
#define QMC5883P_TEMP_READ_LSB		0x07
#define QMC5883P_TEMP_READ_MSB		0x08 
#define QMC5883P_STATUS		        0x09 // None | OVL | DRDY
#define QMC5883P_CONFIG_1		    0x0A // OSR2 | OSR1 | ODR | MODE
#define QMC5883P_CONFIG_2		    0x0B // SOFT_RST | SELF_TEST | RNG | None

static uint8_t QMCP_ReadReg(uint8_t addr,uint8_t* data,uint8_t length)
{
    uint8_t res =0;
    res = HAL_I2C_Mem_Read(&hi2c2,QMC5883P_ADDR|0x01,addr,I2C_MEMADD_SIZE_8BIT,data,length,10);

    if(res != HAL_OK) return 1;
    else return 0;
}

static uint8_t QMCP_WriteReg(uint8_t addr,uint8_t data)
{
    uint8_t res =0;
    uint8_t buffer[2] = {addr,data};
    res = HAL_I2C_Master_Transmit(&hi2c2,QMC5883P_ADDR|0x00,buffer,2,10);

    if(res != HAL_OK) return 1;
    else return 0;
}

uint8_t QMC5883P_Init(void)
{
    uint8_t res=0,data;
    //MX_I2C2_Init();//CubuMX生成
    res = HAL_I2C_IsDeviceReady(&hi2c2,QMC5883P_ADDR,3,100);
    if(res == HAL_ERROR) return 1; // 不存在设备

    res = QMCP_ReadReg(QMC5883P_ID,&data,1);
    if(res == 1 || data != 0x80) return 2;

    res += QMCP_WriteReg(QMC5883P_CONFIG_2,0x80); //Reset device
    res += QMCP_WriteReg(QMC5883P_CONFIG_2,0x00); //Restart device
    res += QMCP_WriteReg(0x29,0x06); // 切换坐标系为datasheet中的标注(默认Y轴和datasheet中相反)
    res += QMCP_WriteReg(QMC5883P_CONFIG_2,(0x08)); //8G量程
    res += QMCP_WriteReg(QMC5883P_CONFIG_1,0xC0|(0x02 << 2)|(0x01 << 0)); //  OSR2 = 11/ OSR1 = 00/100Hz/normal模式
    if(res != HAL_OK) return 2;
    else return 0;
}

uint8_t QMC5883P_ReadMagRaw(int16_t* x,int16_t* y,int16_t* z)
{
    uint8_t res = 0;
    uint8_t buffer[6];

    res = QMCP_ReadReg(0x01,buffer,6);
    if(res != HAL_OK) return 1;

    *x = ((int16_t)buffer[1] << 8) | buffer[0];
    *y = ((int16_t)buffer[3] << 8) | buffer[2];
    *z = ((int16_t)buffer[5] << 8) | buffer[4];

    return 0;
}

uint8_t QMC5883P_GetStatus(uint8_t* status)
{
    uint8_t res = 0;
    res = QMCP_ReadReg(QMC5883P_STATUS,status,1);
    if(res != HAL_OK) return 1;

    if((*status)&0x01) *status = 0; // 数据准备完成
    else *status = 1; //数据未准备完成
    if((*status)&0x02) *status = 1; // 数据超量程

    return 0;
}

