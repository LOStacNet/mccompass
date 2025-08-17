#include "ws2812.h"

#define WS_RESET_LEN 0
#define WS_0 (0x80)
#define WS_1 (0xE0)

static uint8_t ws_spi_buffer[WS_LED_NUM*3*24]; // G R B

static void RGB565ToGRB888(uint16_t rgb565, uint8_t *g, uint8_t *r, uint8_t *b, uint8_t brightness)
{
    // 提取RGB分量（5位红、6位绿、5位蓝）
    uint8_t r5 = (rgb565 >> 11) & 0x1F;  // 高5位：红
    uint8_t g6 = (rgb565 >> 5)  & 0x3F; // 中6位：绿
    uint8_t b5 = rgb565         & 0x1F; // 低5位：蓝

    // 5/6位 → 8位扩展（线性映射）
    *r = (r5 << 3) | (r5 >> 2);  // 5位转8位：复制高位填补低位
    *g = (g6 << 2) | (g6 >> 4);  // 6位转8位
    *b = (b5 << 3) | (b5 >> 2);
    
    // 使用16位整数计算亮度
    uint16_t scale = (uint16_t)brightness * 256 / 100;  // 256倍亮度因子
    
    // 应用亮度并右移8位
    *r = (uint8_t)(( (uint16_t)(*r) * scale ) >> 8);
    *g = (uint8_t)(( (uint16_t)(*g) * scale ) >> 8);
    *b = (uint8_t)(( (uint16_t)(*b) * scale ) >> 8);
}

static void rgb2spi(uint8_t* buffer, uint16_t color, uint8_t brightness)
{
    uint8_t r,g,b;

    RGB565ToGRB888(color, &g, &r, &b, brightness); // 转换为GRB888
    for (int bit = 0; bit < 8; bit++) 
    {
        // 绿色高位优先
        buffer[bit]     = (g & (0x80 >> bit)) ? WS_1 : WS_0;
        // 红色高位优先
        buffer[bit + 8]  = (r & (0x80 >> bit)) ? WS_1 : WS_0;
        // 蓝色高位优先
        buffer[bit + 16] = (b & (0x80 >> bit)) ? WS_1 : WS_0;
    }
}

uint8_t WS_Init(void)
{
    uint8_t res = 0;
    //MX_SPI_Init(); // CubuMx生成
    res = WS_PrintColor(WS_RED, WS_LED_NUM, 20);
    if(res != 0) return 1;
    else return 0;
}

uint8_t WS_PrintColor(uint16_t color, uint16_t length, uint8_t brightness)
{
    if(length > WS_LED_NUM) return 2;

    for(uint16_t i=0;i<length;i++)
    {
        rgb2spi(&ws_spi_buffer[i*24],color, brightness);
    }
    //填充RESET
    //memset(&ws_spi_buffer[WS_LED_NUM * 24], 0x00, WS_RESET_LEN);

    uint8_t res = HAL_SPI_Transmit_DMA(&hspi1, ws_spi_buffer, sizeof(ws_spi_buffer));
    if(res == HAL_BUSY) return 1;
    else return 0;
}

uint8_t WS_Update(const uint16_t* pixel, uint16_t length, uint8_t brightness)
{
    if(length > WS_LED_NUM) return 2;

    for(uint16_t i=0;i<length;i++)
    {
        rgb2spi(&ws_spi_buffer[i*24], pixel[i], brightness);
    }
    //填充RESET
    //memset(&ws_spi_buffer[WS_LED_NUM * 24], 0x00, WS_RESET_LEN);

    uint8_t res = HAL_SPI_Transmit_DMA(&hspi1, ws_spi_buffer, sizeof(ws_spi_buffer));
    if(res == HAL_BUSY) return 1;
    else return 0;
}

