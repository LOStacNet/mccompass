#include "qmc5883l.h"
// QMC5883L
#define QMC5883L_ADDR               0x1A
#define QMC5883L_DATA_READ_X_LSB	0x00
#define QMC5883L_DATA_READ_X_MSB	0x01
#define QMC5883L_DATA_READ_Y_LSB	0x02
#define QMC5883L_DATA_READ_Y_MSB	0x03
#define QMC5883L_DATA_READ_Z_LSB	0x04
#define QMC5883L_DATA_READ_Z_MSB	0x05
#define QMC5883L_TEMP_READ_LSB		0x07
#define QMC5883L_TEMP_READ_MSB		0x08 
#define QMC5883L_STATUS		        0x06 // DOR | OVL | DRDY
#define QMC5883L_CONFIG_1		    0x09 // OSR | RNG | ODR | MODE
#define QMC5883L_CONFIG_2		    0x0A // SOFT_RST | ROL_PNT | INT_ENB
#define QMC5883L_CONFIG_3		    0x0B // SET/RESET Period FBR [7:0]
#define QMC5883L_ID			        0x0D

static uint8_t QMCL_ReadReg(uint8_t addr,uint8_t* data,uint8_t length)
{
    uint8_t res =0;
    res = HAL_I2C_Mem_Read(&hi2c2,QMC5883L_ADDR|0x01,addr,I2C_MEMADD_SIZE_8BIT,data,length,10);

    if(res != HAL_OK) return 1;
    else return 0;
}

static uint8_t QMCL_WriteReg(uint8_t addr,uint8_t data)
{
    uint8_t res =0;
    uint8_t buffer[2] = {addr,data};
    res = HAL_I2C_Master_Transmit(&hi2c2,QMC5883L_ADDR|0x00,buffer,2,10);

    if(res != HAL_OK) return 1;
    else return 0;
}

uint8_t QMC5883L_Init(void)
{
    uint8_t res=0,data;
    //MX_I2C2_Init();//CubuMX生成
    res = HAL_I2C_IsDeviceReady(&hi2c2,QMC5883L_ADDR,3,100);
    if(res == HAL_ERROR) return 1; // 不存在设备

    res = QMCL_ReadReg(QMC5883L_ID,&data,1);
    if(res == 1 || data != 0xFF) return 2;

    res += QMCL_WriteReg(QMC5883L_CONFIG_3,0x01); //Reset device
    res += QMCL_WriteReg(QMC5883L_CONFIG_1,(0x00 << 6)|(0x01 << 4)|(0x02 << 2)|(0x01 << 0)); //  512过采样/8G量程/100Hz/连续模式
    if(res != HAL_OK) return 2;
    else return 0;
}

uint8_t QMC5883L_ReadMagRaw(int16_t* x,int16_t* y,int16_t* z)
{
    uint8_t res = 0;
    uint8_t buffer[6];

    res = QMCL_ReadReg(0,buffer,6);
    if(res != HAL_OK) return 1;

    *x = ((int16_t)buffer[1] << 8) | buffer[0];
    *y = ((int16_t)buffer[3] << 8) | buffer[2];
    *z = ((int16_t)buffer[5] << 8) | buffer[4];

    return 0;
}

uint8_t QMC5883L_GetStatus(uint8_t* status)
{
    uint8_t res = 0;
    res = QMCL_ReadReg(QMC5883L_STATUS,status,1);
    if(res != HAL_OK) return 1;

    if((*status)&0x01) *status = 0; // 数据准备完成
    else *status = 1; //数据未准备完成
    if((*status)&0x02) *status = 2; // 数据超量程

    return 0;
}
