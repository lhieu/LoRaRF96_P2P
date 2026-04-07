#include "main.h"
#include "LoRa.h"
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"
#include "ssd1306_fonts.h"


extern SPI_HandleTypeDef hspi1;
extern I2C_HandleTypeDef hi2c1;
#define SSD1306_I2C_PORT hi2c1

LoRa myLoRa;

/* Prototype */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);

void Error_Handler(void);

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_SPI1_Init();
    ssd1306_Init();
    //ssd1306_Fill(Black);
    ssd1306_SetCursor(0,0);
    ssd1306_WriteString("HELLO WORLD", Font_7x10, White);
    ssd1306_UpdateScreen();
    HAL_Delay(1000);


    /* Đặt CS HIGH mặc định */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);

    /* Reset SX1278 */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
    HAL_Delay(10);

    /* Cấu hình LoRa */
    myLoRa = newLoRa();
    myLoRa.frequency = 915;

    myLoRa.hSPIx = &hspi1;

    myLoRa.CS_port = GPIOB;
    myLoRa.CS_pin = GPIO_PIN_0;

    myLoRa.reset_port = GPIOB;
    myLoRa.reset_pin = GPIO_PIN_1;

    if (LoRa_init(&myLoRa) != LORA_OK)
    {
        // Nếu init lỗi -> LED sáng đứng yên
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);
        while (1);
    }
    uint8_t test = 0x00;
    if(HAL_I2C_Master_Transmit(&hi2c1, 0x3C << 1, &test, 1, 100) == HAL_OK)
    {
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET); // sáng LED nếu OK
    }


    char send_data[32];
    uint16_t counter = 0;

    while (1)
    {
        sprintf(send_data, "Hello %d", counter);

        // ===== HIEN THI DANG GUI =====
        ssd1306_Fill(Black);

        ssd1306_SetCursor(0,0);
        ssd1306_WriteString("HELLO WORLD", Font_7x10, White);

        ssd1306_SetCursor(0,20);
        ssd1306_WriteString("Sending...", Font_7x10, White);

        ssd1306_SetCursor(0,35);
        ssd1306_WriteString(send_data, Font_7x10, White);

        ssd1306_UpdateScreen();

        // ===== GUI =====
        uint8_t status = LoRa_transmit(&myLoRa,
                                       (uint8_t*)send_data,
                                       strlen(send_data),
                                       500);

        // ===== HIEN THI DA GUI =====
        ssd1306_Fill(Black);

        ssd1306_SetCursor(0,0);
        ssd1306_WriteString("HELLO WORLD", Font_7x10, White);

        ssd1306_SetCursor(0,20);

        if(status == 1)
        {
            ssd1306_WriteString("Sent OK", Font_7x10, White);
            HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        }
        else
        {
            ssd1306_WriteString("Send FAIL", Font_7x10, White);
        }

        ssd1306_SetCursor(0,35);
        ssd1306_WriteString(send_data, Font_7x10, White);

        ssd1306_UpdateScreen();

        counter++;

        HAL_Delay(2000);
    }

}

/* ================= SPI1 INIT ================= */

static void MX_SPI1_Init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();

    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;

    if (HAL_SPI_Init(&hspi1) != HAL_OK)
    {
        Error_Handler();
    }
}

/* ================= GPIO INIT ================= */

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    /* PB0 = CS, PB1 = RESET */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* PC13 = LED */
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
}

/* ================= CLOCK CONFIG ================= */
/* Dùng HSE 8MHz + PLL lên 72MHz */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

/* ================= ERROR HANDLER ================= */

void Error_Handler(void)
{
    while (1)
    {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
        HAL_Delay(200);
    }
}
