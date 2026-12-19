/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <cmsis_os2.h>
#include <stdio.h>
#include <stdint.h>
#define PACKET_SER_SIZE 20
#define RX_SER_SIZE 35
#define IDLE_TIMEOUT_MS 100
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
// 如果 SERVO_DATA 类型未定义，�?要先定义
typedef struct {
    uint16_t Servo0;
    uint16_t Servo1;
    uint16_t Servo2;
    uint16_t Servo3;
    uint16_t lastServo0;
    uint16_t lastServo1;
    uint16_t lastServo2;
    uint16_t lastServo3;
} SERVO_DATA;

// 声明全局变量
extern SERVO_DATA re_show;
extern osSemaphoreId_t SendSERBinarySem01Handle;
extern osMessageQueueId_t myMessageQueue01Handle;
extern osSemaphoreId_t RECSERBinarySem02Handle;
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

extern uint8_t RecieveServoData[RX_SER_SIZE];
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
int fputc(int ch, FILE *f);
int fgetc(FILE *f);
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define FLASH1_Pin GPIO_PIN_1
#define FLASH1_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
