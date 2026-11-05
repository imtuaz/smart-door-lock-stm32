#include "board.h"
#include "rc522.h"
#include "timebase.h"

/* ------------------------------------------------ MFRC522 registers -- */
#define REG_COMMAND     0x01
#define REG_COM_IEN     0x02
#define REG_COM_IRQ     0x04
#define REG_DIV_IRQ     0x05
#define REG_ERROR       0x06
#define REG_FIFO_DATA   0x09
#define REG_FIFO_LEVEL  0x0A
#define REG_CONTROL     0x0C
#define REG_BIT_FRAMING 0x0D
#define REG_MODE        0x11
#define REG_TX_CONTROL  0x14
#define REG_TX_ASK      0x15
#define REG_CRC_RESULT_H 0x21
#define REG_CRC_RESULT_L 0x22
#define REG_T_MODE      0x2A
#define REG_T_PRESCALER 0x2B
#define REG_T_RELOAD_H  0x2C
#define REG_T_RELOAD_L  0x2D
#define REG_VERSION     0x37

/* Reader commands */
#define CMD_IDLE        0x00
#define CMD_CALC_CRC    0x03
#define CMD_TRANSCEIVE  0x0C
#define CMD_SOFT_RESET  0x0F

/* Card (PICC) commands */
#define PICC_REQA       0x26
#define PICC_ANTICOLL   0x93
#define PICC_HALT       0x50

/* ------------------------------------------------------ SPI helpers -- */

static uint8_t spi_xfer(uint8_t b)
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET) {
    }
    SPI_I2S_SendData(SPI2, b);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) {
    }
    return (uint8_t)SPI_I2S_ReceiveData(SPI2);
}

/* Address byte: bit7 = 1 read / 0 write, bits 6..1 = register, bit0 = 0 */
static void reg_write(uint8_t reg, uint8_t val)
{
    GPIO_ResetBits(RC522_CS_PORT, RC522_CS_PIN);
    spi_xfer((uint8_t)((reg << 1) & 0x7E));
    spi_xfer(val);
    GPIO_SetBits(RC522_CS_PORT, RC522_CS_PIN);
}

static uint8_t reg_read(uint8_t reg)
{
    uint8_t v;
    GPIO_ResetBits(RC522_CS_PORT, RC522_CS_PIN);
    spi_xfer((uint8_t)(((reg << 1) & 0x7E) | 0x80));
    v = spi_xfer(0x00);
    GPIO_SetBits(RC522_CS_PORT, RC522_CS_PIN);
    return v;
}

static void reg_set_bits(uint8_t reg, uint8_t mask)
{
    reg_write(reg, (uint8_t)(reg_read(reg) | mask));
}

static void reg_clear_bits(uint8_t reg, uint8_t mask)
{
    reg_write(reg, (uint8_t)(reg_read(reg) & ~mask));
}

/* ------------------------------------------------------------- init -- */

void rc522_init(void)
{
    GPIO_InitTypeDef g;
    SPI_InitTypeDef  s;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

    g.GPIO_Speed = GPIO_Speed_50MHz;
    g.GPIO_Pin   = GPIO_Pin_13 | GPIO_Pin_15;          /* SCK, MOSI */
    g.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOB, &g);
    g.GPIO_Pin   = GPIO_Pin_14;                        /* MISO */
    g.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &g);
    g.GPIO_Pin   = RC522_CS_PIN;                       /* CS by software */
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(RC522_CS_PORT, &g);
    g.GPIO_Pin   = RC522_RST_PIN;
    GPIO_Init(RC522_RST_PORT, &g);
    GPIO_SetBits(RC522_CS_PORT, RC522_CS_PIN);
    GPIO_SetBits(RC522_RST_PORT, RC522_RST_PIN);       /* leave hard reset */

    /* SPI mode 0, MSB first, 36 MHz / 8 = 4.5 MHz (RC522 max 10 MHz) */
    s.SPI_Direction         = SPI_Direction_2Lines_FullDuplex;
    s.SPI_Mode              = SPI_Mode_Master;
    s.SPI_DataSize          = SPI_DataSize_8b;
    s.SPI_CPOL              = SPI_CPOL_Low;
    s.SPI_CPHA              = SPI_CPHA_1Edge;
    s.SPI_NSS               = SPI_NSS_Soft;
    s.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_8;
    s.SPI_FirstBit          = SPI_FirstBit_MSB;
    s.SPI_CRCPolynomial     = 7;
    SPI_Init(SPI2, &s);
    SPI_Cmd(SPI2, ENABLE);

    delay_ms(50);
    reg_write(REG_COMMAND, CMD_SOFT_RESET);
    delay_ms(50);

    /* Internal timer: f = 13.56 MHz / (2*0x0D3E+1) ~ 2 kHz, reload 30
     * -> ~15 ms timeout when no card answers */
    reg_write(REG_T_MODE, 0x8D);
    reg_write(REG_T_PRESCALER, 0x3E);
    reg_write(REG_T_RELOAD_L, 30);
    reg_write(REG_T_RELOAD_H, 0);
    reg_write(REG_TX_ASK, 0x40);         /* 100 % ASK modulation */
    reg_write(REG_MODE, 0x3D);           /* CRC preset 0x6363 (ISO 14443-A) */
    reg_set_bits(REG_TX_CONTROL, 0x03);  /* antenna on (TX1, TX2) */
}

uint8_t rc522_version(void)
{
    return reg_read(REG_VERSION);
}

/* -------------------------------------------- talk to a card (PICC) -- */

/* Send `len` bytes to the card and read its answer.
 * Returns number of bits received, or -1 on timeout/error. */
static int transceive(const uint8_t *tx, uint8_t len, uint8_t *rx, uint8_t rx_max)
{
    reg_write(REG_COM_IEN, 0x77 | 0x80);
    /* IRQ registers: writing 1 to a flag bit (with bit 7 = 0) CLEARS it */
    reg_write(REG_COM_IRQ, 0x7F);        /* clear all interrupt flags   */
    reg_set_bits(REG_FIFO_LEVEL, 0x80);  /* flush FIFO                  */
    reg_write(REG_COMMAND, CMD_IDLE);

    for (uint8_t i = 0; i < len; i++)
        reg_write(REG_FIFO_DATA, tx[i]);
    reg_write(REG_COMMAND, CMD_TRANSCEIVE);
    reg_set_bits(REG_BIT_FRAMING, 0x80); /* StartSend */

    /* Wait: RxIRq/IdleIRq (0x30) = answer received, TimerIRq (0x01) = no card */
    uint16_t guard = 2000;
    uint8_t irq;
    do {
        irq = reg_read(REG_COM_IRQ);
    } while (--guard && !(irq & 0x31));
    reg_clear_bits(REG_BIT_FRAMING, 0x80);

    if (guard == 0 || (irq & 0x01) || (reg_read(REG_ERROR) & 0x1B))
        return -1;                       /* timeout, or buffer/parity/protocol error */

    uint8_t n     = reg_read(REG_FIFO_LEVEL);
    uint8_t last  = reg_read(REG_CONTROL) & 0x07;   /* valid bits in last byte */
    int     bits  = last ? (n - 1) * 8 + last : n * 8;
    if (n > rx_max)
        n = rx_max;
    for (uint8_t i = 0; i < n; i++)
        rx[i] = reg_read(REG_FIFO_DATA);
    return bits;
}

/* Let the RC522 compute the ISO 14443-A CRC of data (for HALT) */
static void calc_crc(const uint8_t *data, uint8_t len, uint8_t crc[2])
{
    reg_write(REG_COMMAND, CMD_IDLE);    /* stop any running command    */
    reg_write(REG_DIV_IRQ, 0x04);        /* clear CRCIRq (write 1 = clear) */
    reg_set_bits(REG_FIFO_LEVEL, 0x80);
    for (uint8_t i = 0; i < len; i++)
        reg_write(REG_FIFO_DATA, data[i]);
    reg_write(REG_COMMAND, CMD_CALC_CRC);
    uint16_t guard = 255;
    while (--guard && !(reg_read(REG_DIV_IRQ) & 0x04)) {
    }
    crc[0] = reg_read(REG_CRC_RESULT_L);
    crc[1] = reg_read(REG_CRC_RESULT_H);
}

static void halt_card(void)
{
    uint8_t buf[4] = { PICC_HALT, 0x00, 0, 0 };
    uint8_t dummy[2];
    calc_crc(buf, 2, &buf[2]);
    reg_write(REG_BIT_FRAMING, 0x00);
    transceive(buf, 4, dummy, sizeof dummy);   /* no answer expected */
}

int rc522_read_uid(uint8_t uid[5])
{
    uint8_t cmd[2];
    uint8_t rx[5];

    /* 1. REQA is a short frame: only 7 bits are sent */
    reg_write(REG_BIT_FRAMING, 0x07);
    cmd[0] = PICC_REQA;
    if (transceive(cmd, 1, rx, sizeof rx) != 16)   /* ATQA = 2 bytes */
        return 0;

    /* 2. Anticollision, cascade level 1 */
    reg_write(REG_BIT_FRAMING, 0x00);
    cmd[0] = PICC_ANTICOLL;
    cmd[1] = 0x20;
    if (transceive(cmd, 2, rx, sizeof rx) != 40)   /* 5 bytes */
        return 0;

    if ((rx[0] ^ rx[1] ^ rx[2] ^ rx[3]) != rx[4])  /* BCC check */
        return 0;

    for (int i = 0; i < 5; i++)
        uid[i] = rx[i];
    halt_card();
    return 1;
}
