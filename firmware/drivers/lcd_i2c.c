#include "board.h"
#include "lcd_i2c.h"
#include "timebase.h"

#define BIT_RS 0x01
#define BIT_EN 0x04
#define BIT_BL 0x08

#define I2C_TIMEOUT 20000       /* loop count: never hang if the LCD is missing */

/* ------------------------------------------------------- I2C helpers -- */

static int wait_event(uint32_t event)
{
    uint32_t n = I2C_TIMEOUT;
    while (I2C_CheckEvent(LCD_I2C, event) != SUCCESS)
        if (--n == 0)
            return -1;
    return 0;
}

/* START, address, bytes, STOP. Returns 0 on success. */
static int i2c_write(const uint8_t *data, uint8_t len)
{
    int r = -1;
    uint32_t n = I2C_TIMEOUT;
    while (I2C_GetFlagStatus(LCD_I2C, I2C_FLAG_BUSY) == SET)
        if (--n == 0)
            return -1;

    I2C_GenerateSTART(LCD_I2C, ENABLE);
    if (wait_event(I2C_EVENT_MASTER_MODE_SELECT) != 0)
        goto stop;
    I2C_Send7bitAddress(LCD_I2C, LCD_I2C_ADDR << 1, I2C_Direction_Transmitter);
    if (wait_event(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) != 0)
        goto stop;                      /* no ACK: wrong address / not connected */
    for (uint8_t i = 0; i < len; i++) {
        I2C_SendData(LCD_I2C, data[i]);
        if (wait_event(I2C_EVENT_MASTER_BYTE_TRANSMITTED) != 0)
            goto stop;
    }
    r = 0;
stop:
    I2C_GenerateSTOP(LCD_I2C, ENABLE);
    return r;
}

/* ------------------------------------------------------- LCD helpers -- */

/* One nibble (upper 4 bits of `nib`) with RS flag, latched by EN 1 -> 0 */
static int send_nibble(uint8_t nib, uint8_t rs)
{
    uint8_t b = (uint8_t)((nib & 0xF0) | BIT_BL | rs);
    uint8_t seq[2] = { (uint8_t)(b | BIT_EN), b };
    return i2c_write(seq, 2);
}

static void send_byte(uint8_t v, uint8_t rs)
{
    send_nibble(v, rs);                 /* high nibble first */
    send_nibble((uint8_t)(v << 4), rs);
}

static void command(uint8_t c)
{
    send_byte(c, 0);
    if (c <= 0x03)
        delay_ms(2);                    /* clear / home are slow (1.52 ms) */
}

/* ---------------------------------------------------------------- API -- */

int lcd_init(void)
{
    GPIO_InitTypeDef g;
    I2C_InitTypeDef  i;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    g.GPIO_Pin   = GPIO_Pin_6 | GPIO_Pin_7;          /* SCL, SDA */
    g.GPIO_Mode  = GPIO_Mode_AF_OD;                  /* I2C is open-drain */
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &g);

    i.I2C_ClockSpeed          = 100000;              /* standard mode */
    i.I2C_Mode                = I2C_Mode_I2C;
    i.I2C_DutyCycle           = I2C_DutyCycle_2;
    i.I2C_OwnAddress1         = 0x00;
    i.I2C_Ack                 = I2C_Ack_Enable;
    i.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(LCD_I2C, &i);
    I2C_Cmd(LCD_I2C, ENABLE);

    /* HD44780 power-on sequence for 4-bit mode (datasheet fig. 24) */
    delay_ms(50);
    if (send_nibble(0x30, 0) != 0)
        return -1;                      /* backpack not answering */
    delay_ms(5);
    send_nibble(0x30, 0);
    delay_ms(1);
    send_nibble(0x30, 0);
    delay_ms(1);
    send_nibble(0x20, 0);               /* switch to 4-bit */
    delay_ms(1);

    command(0x28);                      /* 4-bit, 2 lines, 5x8 font */
    command(0x0C);                      /* display on, cursor off   */
    command(0x06);                      /* cursor moves right       */
    command(0x01);                      /* clear                    */
    return 0;
}

void lcd_clear(void)
{
    command(0x01);
}

void lcd_set_cursor(uint8_t col, uint8_t row)
{
    command((uint8_t)(0x80 | ((row ? 0x40 : 0x00) + col)));   /* DDRAM address */
}

void lcd_print(const char *s)
{
    while (*s)
        send_byte((uint8_t)*s++, BIT_RS);
}

void lcd_show(const char *line0, const char *line1)
{
    const char *lines[2] = { line0, line1 };
    for (uint8_t r = 0; r < 2; r++) {
        const char *p = lines[r];
        lcd_set_cursor(0, r);
        for (uint8_t c = 0; c < 16; c++)
            send_byte((uint8_t)(*p ? *p++ : ' '), BIT_RS);
    }
}
