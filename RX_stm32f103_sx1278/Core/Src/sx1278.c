#include "sx1278.h"

extern SPI_HandleTypeDef hspi1;

/* --------- NSS control --------- */
#define NSS_LOW()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define NSS_HIGH()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)

/* --------- SPI Read --------- */
uint8_t SX1278_Read(uint8_t addr)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = addr & 0x7F;   // MSB=0 for read
    tx[1] = 0x00;

    NSS_LOW();
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 2, 100);
    NSS_HIGH();

    return rx[1];
}

/* --------- SPI Write --------- */
void SX1278_Write(uint8_t addr, uint8_t data)
{
    uint8_t tx[2];

    tx[0] = addr | 0x80;   // MSB=1 for write
    tx[1] = data;

    NSS_LOW();
    HAL_SPI_Transmit(&hspi1, tx, 2, 100);
    NSS_HIGH();
}

/* --------- RX Init --------- */
void SX1278_RxInit(void)
{
    SX1278_Write(0x01, 0x80);   // Sleep
    SX1278_Write(0x01, 0x81);   // LoRa + Standby

    // 433 MHz
    SX1278_Write(0x06, 0x6C);
    SX1278_Write(0x07, 0x80);
    SX1278_Write(0x08, 0x00);

    SX1278_Write(0x1D, 0x72);   // BW125 + CR4/5
    SX1278_Write(0x1E, 0x74);   // SF7 + CRC

    SX1278_Write(0x0C, 0x23);   // LNA boost
    SX1278_Write(0x0F, 0x00);   // FIFO RX base
    SX1278_Write(0x40, 0x00);   // DIO0=RxDone
    SX1278_Write(0x12, 0xFF);   // Clear IRQ

    SX1278_Write(0x01, 0x85);   // Continuous RX
}

/* --------- Receive Function --------- */
uint8_t SX1278_Receive(uint8_t *buffer)
{
    uint8_t irq = SX1278_Read(0x12);

    if (irq & 0x40)
    {
        uint8_t addr = SX1278_Read(0x10);
        SX1278_Write(0x0D, addr);

        uint8_t len = SX1278_Read(0x13);

        for (uint8_t i = 0; i < len; i++)
        {
            buffer[i] = SX1278_Read(0x00);
        }

        buffer[len] = '\0';

        SX1278_Write(0x12, 0xFF);

        return len;
    }

    return 0;
}
