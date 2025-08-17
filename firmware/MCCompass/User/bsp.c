#include "bsp.h"
/* Include User Header */
#include "key.h"
#include "qmc5883l.h"
#include "qmc5883p.h"
#include "gps.h"
#include "ws2812.h"

/* User Data */
#define AT24C02_ADDR 0xA0
const uint16_t bat_vol_table[11] = {300,360,366,373,380,387,392,398,406,415,420}; // 电量和电压对应表
struct Device_Info dev_info;

uint8_t LED_PanelInit(void)
{
    return WS_Init();
}

uint8_t LED_PanelDisp(const uint16_t pixel[])
{
    return WS_Update(pixel,40,20);
}

uint8_t GPS_Init(void)
{
	uint8_t res = 0;
	res = ATGM_Init();
	if(res != 0)
	{
		dev_info.gps = 0;
		return 1;
	}
	else
	{
		dev_info.gps = 1;
		return 0;
	}
}

uint8_t GPS_ReadPos(struct GPS_Data* gps_data)
{
	uint8_t res = 0;

	res = ATGM_ParseGpsBuffer(&gps_data->dlat, &gps_data->dlong);

	if(res == 0) return 0; // 正常
	else if(res == 2) return 1; //定位无效
	else if(res == 1)return 2; //数据未接收到
	else if(res == 3)
	{
		//TODO:接收有效，但是接收流程关闭，需要重启
		return 0; // 认为接收有效
	}
	else return 2; // 意外返回值
}

uint8_t QMC_Init(void)
{
    uint8_t res = 0;
    res = QMC5883L_Init();
    if(res == 0)
    {// 设备正常
        dev_info.qmc = 1;
        return 0;
    }
    // 初始化5883L出错
    res = QMC5883P_Init();
    if(res == 0)
    {// 设备正常
        dev_info.qmc = 2;
        return 0;
    }
    else if (res == 1)
    {// 没有设备
        dev_info.qmc = 0;
        return 1;
    }
    else 
        return 2;
}

uint8_t QMC_ReadMagneticField(struct QMC_Data* qmc_data)
{
    uint8_t res = 0;
    if(dev_info.qmc == 0) return 1;
    else if(dev_info.qmc == 1)
        res = QMC5883L_ReadMagRaw(&qmc_data->x,&qmc_data->y,&qmc_data->z);
    else if(dev_info.qmc == 2)
    {
        res = QMC5883P_ReadMagRaw(&qmc_data->x,&qmc_data->y,&qmc_data->z);
        // 将P坐标转换为L坐标
        int16_t t = qmc_data->x ;
        qmc_data->x = qmc_data->y;
        qmc_data->y = -t;
    }
    return res;
}

uint8_t QMC_GetStatus(void)
{
    uint8_t res = 0;
    uint8_t status = 0;
    if(dev_info.qmc == 1)
        res = QMC5883L_GetStatus(&status);
    else if(dev_info.qmc == 2)
        res = QMC5883P_GetStatus(&status);
    //TODO: 通过GPIO获取信息

    if(res == 0 && status != 1) return 0;
    else return 1;
}

uint8_t AT24_Init(void)
{
	uint8_t res=0;
	//MX_I2C2_Init();//CubuMX生成
	res = HAL_I2C_IsDeviceReady(&hi2c2,AT24C02_ADDR,3,100);
	if(res == HAL_ERROR) 
	{//没有该设备
		dev_info.eeprom = 0;
		return 1;
	}
	else if (res == HAL_OK) 
	{//设备正常
		dev_info.eeprom = 1;
		return 0;
	}
	else return 2;
}

uint8_t AT24_MemRead(uint8_t addr, uint8_t data[], uint16_t length)
{
	uint8_t res = 0;
	if(length+addr > 256) return 1;

	res = HAL_I2C_Mem_Read(&hi2c2, AT24C02_ADDR,(uint16_t)addr,I2C_MEMADD_SIZE_8BIT, data, length,1000);
	if(res != HAL_OK) return 1;
	return 0;
}

uint8_t AT24_MemWrite(uint8_t addr, uint8_t data[], uint16_t length)
{
	uint8_t res = 0;
	if(length+addr > 256) return 1;

	if(length == 1) // 单字节写
	{
		res = HAL_I2C_Mem_Write(&hi2c2, AT24C02_ADDR, (uint16_t)addr,I2C_MEMADD_SIZE_8BIT, data, length, 100);
		if(res != HAL_OK) return 1;
		
    HAL_Delay(10); // 等待写入完成至少5ms
    // 检查EEPROM是否写入完成
    res = HAL_I2C_IsDeviceReady(&hi2c2,AT24C02_ADDR,3,1000);
    if(res == HAL_ERROR) return 1; //依然没响应
		return 0;
	}
	else // 页写入
	{
		if(addr % 8 != 0) return 1; //地址未对齐
		uint8_t NumOfPage = 0, NumOfSingle = 0;
		NumOfPage = length / 8;
		NumOfSingle = length % 8;

		if(NumOfPage == 0)// 写入数量少于一页
		{
			res = HAL_I2C_Mem_Write(&hi2c2, AT24C02_ADDR, (uint16_t)addr,I2C_MEMADD_SIZE_8BIT, data, length, 100);
			if(res != HAL_OK) return 1;
      
      HAL_Delay(10); // 等待写入完成至少5ms
      //检查EEPROM是否写入完成
      res = HAL_I2C_IsDeviceReady(&hi2c2,AT24C02_ADDR,3,1000);
      if(res == HAL_ERROR) return 1; //依然没响应

      return 0;
		}
		else // 写入数量多于一页
		{
			for(uint8_t i=0;i<NumOfPage;i++) // 写入整页
			{
				res = HAL_I2C_Mem_Write(&hi2c2, AT24C02_ADDR, (uint16_t)(addr+i*8),I2C_MEMADD_SIZE_8BIT, data+i*8, 8, 100);
				if(res != HAL_OK) return 1;
        
				HAL_Delay(7); // 等待写入完成至少5ms
        // 检查EEPROM是否写入完成
        res = HAL_I2C_IsDeviceReady(&hi2c2,AT24C02_ADDR,3,1000);
        if(res == HAL_ERROR) return 1; //依然没响应
        
			}

			if(NumOfSingle != 0) // 写入剩余
			{
				res = HAL_I2C_Mem_Write(&hi2c2, AT24C02_ADDR, (uint16_t)(addr+NumOfPage*8),I2C_MEMADD_SIZE_8BIT, data+NumOfPage*8, NumOfSingle, 100);
				if(res != HAL_OK) return 1;
        
				HAL_Delay(10); // 等待写入完成至少5ms
        // 检查EEPROM是否写入完成
        res = HAL_I2C_IsDeviceReady(&hi2c2,AT24C02_ADDR,3,1000);
        if(res == HAL_ERROR) return 1; //依然没响应
			}

			return 0;
		}
	}
}

void LED_Control(uint8_t com)
{
	if(com == 0) HAL_GPIO_WritePin(GPIOB,GPIO_PIN_0,GPIO_PIN_SET);
	else if(com == 1) HAL_GPIO_WritePin(GPIOB,GPIO_PIN_0,GPIO_PIN_RESET);
	else HAL_GPIO_TogglePin(GPIOB,GPIO_PIN_0);
}

uint8_t CRC_Init(void)
{
	//MX_CRC_Init(); //CubuMx 生成,设置了计算单位为byte
	
	return 0;
}

uint8_t CRC_Calculate(const uint8_t data[], uint32_t length, uint32_t* result)
{
	*result = HAL_CRC_Calculate(&hcrc,(uint32_t *)data,length);

	return 0;
}

uint8_t BAT_Init(void)
{
	uint8_t re = 0;
	
	//MX_ADC_Init();
	re += HAL_ADCEx_Calibration_Start(&hadc1);// 进行ADC自校准
	
	if(re != 0)
		return 1;
	else
		return 0;
}

uint8_t BAT_ReadStatus(uint8_t* status)
{
	uint16_t adc_value;
	float bat_vol;
	uint8_t re = 0;
	// Read ADC value
	re += HAL_ADC_Start(&hadc1);
	re += HAL_ADC_PollForConversion(&hadc1,100); // 100ms timeout
	if(re != 0)
		return 1;
	
	adc_value = HAL_ADC_GetValue(&hadc1);
	bat_vol = ((adc_value*2*3.3)/4096)*100;
	for(uint8_t i = 1;i<11;i++)
	{
		if(bat_vol >= bat_vol_table[i-1] && bat_vol <= bat_vol_table[i])
		{
			*status = i*10;
			break;
		}
		if(bat_vol > bat_vol_table[10] || bat_vol < bat_vol_table[0])//电压超限了，出现错误了
		{
			*status = 66;
			return 1;
		}
	}
	
	return 0;
}

uint8_t KEY_Init(void)
{
	return KEY_Config_Init(200,1500,GPIO_PIN_1,GPIOA,&htim16,&htim14);
}

uint8_t KEY_ReadStatus(KEY_STATUS* key_status)
{
	switch (KEY_GetEvent())
	{
	case 0:*key_status = KEY_NONE;break;
	case 1:*key_status = KEY_SINGLE_CLICK;break;
	case 2:*key_status = KEY_DOUBLE_CLICK;break;
	case 3:*key_status = KEY_LONG_PRESS;break;
	default:
		break;
	}

	return 0;
}

uint8_t KEY_ReadValue(void)
{
	return KEY_GetStatus();
}

//串口重定向
int fputc(int ch, FILE *f) {
  HAL_UART_Transmit(&huart2, (uint8_t*)&ch, 1, 1000); // 阻塞发送
  return ch;
}

/*=====Redefine Interrupt Call Back======*/
void HAL_GPIO_EXTI_Rising_Callback(uint16_t GPIO_Pin)
{
	KEY_GPIO_EXTI_EdgeCallback(GPIO_Pin);
}

void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
	KEY_GPIO_EXTI_EdgeCallback(GPIO_Pin);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    HAL_TIM_Base_Stop(htim);
	KEY_TIM_PeriodCallback(htim);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t size)
{
	ATGM_Int_Handle(huart,size);
}
