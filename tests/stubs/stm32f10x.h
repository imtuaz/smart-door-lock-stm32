/*
 * stm32f10x.h (STUB) - only for compile-checking the firmware on a PC.
 *
 * Declares the subset of CMSIS + Standard Peripheral Library v3.5 used by
 * the firmware, with the same names and types, so `make check-firmware`
 * catches typos, wrong argument types and missing includes without an
 * ARM toolchain. It is NOT used to build the real firmware.
 */
#ifndef STM32F10X_STUB_H
#define STM32F10X_STUB_H

#include <stdint.h>

typedef enum { RESET = 0, SET = !RESET } FlagStatus, ITStatus;
typedef enum { DISABLE = 0, ENABLE = !DISABLE } FunctionalState;
typedef enum { ERROR = 0, SUCCESS = !ERROR } ErrorStatus;
typedef enum { Bit_RESET = 0, Bit_SET } BitAction;

extern uint32_t SystemCoreClock;
uint32_t SysTick_Config(uint32_t ticks);

/* ---- peripherals (opaque) ---- */
typedef struct { uint32_t dummy; } GPIO_TypeDef;
typedef struct { uint32_t dummy; } SPI_TypeDef;
typedef struct { uint32_t dummy; } I2C_TypeDef;
typedef struct { uint32_t dummy; } TIM_TypeDef;
typedef struct {
    volatile uint32_t ACR, KEYR, OPTKEYR, SR, CR, AR, RESERVED, OBR, WRPR;
} FLASH_TypeDef;

extern GPIO_TypeDef stub_gpioa, stub_gpiob, stub_gpioc;
extern SPI_TypeDef  stub_spi2;
extern I2C_TypeDef  stub_i2c1;
extern TIM_TypeDef  stub_tim4;
extern FLASH_TypeDef stub_flash;
#define GPIOA (&stub_gpioa)
#define GPIOB (&stub_gpiob)
#define GPIOC (&stub_gpioc)
#define SPI2  (&stub_spi2)
#define I2C1  (&stub_i2c1)
#define TIM4  (&stub_tim4)
#define FLASH (&stub_flash)

#define FLASH_SR_BSY      ((uint32_t)0x01)
#define FLASH_SR_PGERR    ((uint32_t)0x04)
#define FLASH_SR_WRPRTERR ((uint32_t)0x10)
#define FLASH_SR_EOP      ((uint32_t)0x20)
#define FLASH_CR_PG       ((uint32_t)0x01)
#define FLASH_CR_PER      ((uint32_t)0x02)
#define FLASH_CR_STRT     ((uint32_t)0x40)
#define FLASH_CR_LOCK     ((uint32_t)0x80)

/* ---- RCC ---- */
#define RCC_APB2Periph_AFIO   ((uint32_t)0x01)
#define RCC_APB2Periph_GPIOA  ((uint32_t)0x04)
#define RCC_APB2Periph_GPIOB  ((uint32_t)0x08)
#define RCC_APB2Periph_GPIOC  ((uint32_t)0x10)
#define RCC_APB1Periph_TIM4   ((uint32_t)0x04)
#define RCC_APB1Periph_SPI2   ((uint32_t)0x4000)
#define RCC_APB1Periph_I2C1   ((uint32_t)0x200000)
void RCC_APB2PeriphClockCmd(uint32_t periph, FunctionalState s);
void RCC_APB1PeriphClockCmd(uint32_t periph, FunctionalState s);

/* ---- GPIO ---- */
#define GPIO_Pin_0  ((uint16_t)0x0001)
#define GPIO_Pin_1  ((uint16_t)0x0002)
#define GPIO_Pin_2  ((uint16_t)0x0004)
#define GPIO_Pin_3  ((uint16_t)0x0008)
#define GPIO_Pin_4  ((uint16_t)0x0010)
#define GPIO_Pin_5  ((uint16_t)0x0020)
#define GPIO_Pin_6  ((uint16_t)0x0040)
#define GPIO_Pin_7  ((uint16_t)0x0080)
#define GPIO_Pin_8  ((uint16_t)0x0100)
#define GPIO_Pin_9  ((uint16_t)0x0200)
#define GPIO_Pin_12 ((uint16_t)0x1000)
#define GPIO_Pin_13 ((uint16_t)0x2000)
#define GPIO_Pin_14 ((uint16_t)0x4000)
#define GPIO_Pin_15 ((uint16_t)0x8000)
typedef enum { GPIO_Speed_10MHz = 1, GPIO_Speed_2MHz, GPIO_Speed_50MHz } GPIOSpeed_TypeDef;
typedef enum {
    GPIO_Mode_AIN = 0x0, GPIO_Mode_IN_FLOATING = 0x04, GPIO_Mode_IPD = 0x28,
    GPIO_Mode_IPU = 0x48, GPIO_Mode_Out_OD = 0x14, GPIO_Mode_Out_PP = 0x10,
    GPIO_Mode_AF_OD = 0x1C, GPIO_Mode_AF_PP = 0x18
} GPIOMode_TypeDef;
typedef struct {
    uint16_t          GPIO_Pin;
    GPIOSpeed_TypeDef GPIO_Speed;
    GPIOMode_TypeDef  GPIO_Mode;
} GPIO_InitTypeDef;
void    GPIO_Init(GPIO_TypeDef *g, GPIO_InitTypeDef *init);
void    GPIO_SetBits(GPIO_TypeDef *g, uint16_t pins);
void    GPIO_ResetBits(GPIO_TypeDef *g, uint16_t pins);
uint8_t GPIO_ReadInputDataBit(GPIO_TypeDef *g, uint16_t pin);

/* ---- SPI ---- */
#define SPI_Direction_2Lines_FullDuplex ((uint16_t)0x0000)
#define SPI_Mode_Master                 ((uint16_t)0x0104)
#define SPI_DataSize_8b                 ((uint16_t)0x0000)
#define SPI_CPOL_Low                    ((uint16_t)0x0000)
#define SPI_CPHA_1Edge                  ((uint16_t)0x0000)
#define SPI_NSS_Soft                    ((uint16_t)0x0200)
#define SPI_BaudRatePrescaler_8         ((uint16_t)0x0010)
#define SPI_FirstBit_MSB                ((uint16_t)0x0000)
#define SPI_I2S_FLAG_RXNE               ((uint16_t)0x0001)
#define SPI_I2S_FLAG_TXE                ((uint16_t)0x0002)
typedef struct {
    uint16_t SPI_Direction, SPI_Mode, SPI_DataSize, SPI_CPOL, SPI_CPHA,
             SPI_NSS, SPI_BaudRatePrescaler, SPI_FirstBit, SPI_CRCPolynomial;
} SPI_InitTypeDef;
void       SPI_Init(SPI_TypeDef *s, SPI_InitTypeDef *init);
void       SPI_Cmd(SPI_TypeDef *s, FunctionalState st);
void       SPI_I2S_SendData(SPI_TypeDef *s, uint16_t data);
uint16_t   SPI_I2S_ReceiveData(SPI_TypeDef *s);
FlagStatus SPI_I2S_GetFlagStatus(SPI_TypeDef *s, uint16_t flag);

/* ---- I2C ---- */
#define I2C_Mode_I2C                    ((uint16_t)0x0000)
#define I2C_DutyCycle_2                 ((uint16_t)0xBFFF)
#define I2C_Ack_Enable                  ((uint16_t)0x0400)
#define I2C_AcknowledgedAddress_7bit    ((uint16_t)0x4000)
#define I2C_Direction_Transmitter       ((uint8_t)0x00)
#define I2C_FLAG_BUSY                   ((uint32_t)0x00020000)
#define I2C_EVENT_MASTER_MODE_SELECT              ((uint32_t)0x00030001)
#define I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED ((uint32_t)0x00070082)
#define I2C_EVENT_MASTER_BYTE_TRANSMITTED         ((uint32_t)0x00070084)
typedef struct {
    uint32_t I2C_ClockSpeed;
    uint16_t I2C_Mode, I2C_DutyCycle, I2C_OwnAddress1, I2C_Ack, I2C_AcknowledgedAddress;
} I2C_InitTypeDef;
void        I2C_Init(I2C_TypeDef *i, I2C_InitTypeDef *init);
void        I2C_Cmd(I2C_TypeDef *i, FunctionalState s);
void        I2C_GenerateSTART(I2C_TypeDef *i, FunctionalState s);
void        I2C_GenerateSTOP(I2C_TypeDef *i, FunctionalState s);
void        I2C_Send7bitAddress(I2C_TypeDef *i, uint8_t addr, uint8_t dir);
void        I2C_SendData(I2C_TypeDef *i, uint8_t data);
ErrorStatus I2C_CheckEvent(I2C_TypeDef *i, uint32_t event);
FlagStatus  I2C_GetFlagStatus(I2C_TypeDef *i, uint32_t flag);

/* ---- TIM ---- */
#define TIM_CKD_DIV1            ((uint16_t)0x0000)
#define TIM_CounterMode_Up      ((uint16_t)0x0000)
#define TIM_OCMode_PWM1         ((uint16_t)0x0060)
#define TIM_OutputState_Enable  ((uint16_t)0x0001)
#define TIM_OCPolarity_High     ((uint16_t)0x0000)
#define TIM_OCPreload_Enable    ((uint16_t)0x0008)
typedef struct {
    uint16_t TIM_Prescaler, TIM_CounterMode, TIM_Period, TIM_ClockDivision;
    uint8_t  TIM_RepetitionCounter;
} TIM_TimeBaseInitTypeDef;
typedef struct {
    uint16_t TIM_OCMode, TIM_OutputState, TIM_OutputNState, TIM_Pulse,
             TIM_OCPolarity, TIM_OCNPolarity, TIM_OCIdleState, TIM_OCNIdleState;
} TIM_OCInitTypeDef;
void TIM_TimeBaseStructInit(TIM_TimeBaseInitTypeDef *s);
void TIM_TimeBaseInit(TIM_TypeDef *t, TIM_TimeBaseInitTypeDef *s);
void TIM_OCStructInit(TIM_OCInitTypeDef *s);
void TIM_OC4Init(TIM_TypeDef *t, TIM_OCInitTypeDef *s);
void TIM_OC4PreloadConfig(TIM_TypeDef *t, uint16_t preload);
void TIM_ARRPreloadConfig(TIM_TypeDef *t, FunctionalState s);
void TIM_Cmd(TIM_TypeDef *t, FunctionalState s);
void TIM_SetCompare4(TIM_TypeDef *t, uint16_t cmp);

#endif /* STM32F10X_STUB_H */
