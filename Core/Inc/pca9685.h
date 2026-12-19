#ifndef __PCA9685_H
#define __PCA9685_H

#include <cmsis_os2.h>
#include <stdio.h>
#include <stdint.h>
#include "i2c.h"

#define PCA9685_MODE1		0x00
#define PCA9685_MODE2 	0x02
#define PCA9685_PRESCALE      0xFE
#define LED0_ON_L        	0x06
#define LED0_ON_H		0x07
#define LED0_OFF_L		0x08
#define LED0_OFF_H		0x09
#define ALL_LED_ON_L  	0xFA
#define ALL_LED_ON_H  	0xFB
#define ALL_LED_OFF_L		0xFC
#define ALL_LED_OFF_H		0xFD
#define PCA9685_ADDR  	(0x40 << 1)

typedef struct {
    float angle;
    float rate;
    float p[2][2];
    float Q_angle;
    float Q_rate;
    float R_Messure;
} KEALMAN_Filter;


void PCA9685_Init(I2C_HandleTypeDef*hi2c);
void PCA9685_Reset(I2C_HandleTypeDef*hi2c);
void PCA9685_SetPWMFreq(I2C_HandleTypeDef*hi2c,float freq);
void SetPWM(I2C_HandleTypeDef*hi2c,uint8_t num,uint16_t on,uint16_t off);
void PCA9685_Control(I2C_HandleTypeDef*hi2c,uint8_t num,float angle);

/* Updates LED0..LED5 (channels 0..5) in one DMA transfer, angles in degree. */
HAL_StatusTypeDef PCA9685_Set6Servos_DMA(I2C_HandleTypeDef *hi2c,
                                         const float angles[6]);

/* Set while the I2C DMA write is in flight. */
extern volatile uint8_t pca9685_dma_busy;
/* Handle of the servo task, used to signal DMA completion from callbacks. */
extern osThreadId_t myARMTaskID;
/* Thread flag raised by HAL_I2C_MemTxCpltCallback / HAL_I2C_ErrorCallback. */
#define DMA_COMPLETE_FLAG   0x00000001U

#endif
