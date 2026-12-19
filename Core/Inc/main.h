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
  * This software component is licensed by ST under Ultimate Liberty license
  * SLA0044, the "License"; You may not use this file except in compliance with
  * the License. You may obtain a copy of the License at:
  *                             www.st.com/SLA0044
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
#include "cmsis_os2.h"
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
extern osMessageQueueId_t BlueQueueHandle;
extern osSemaphoreId_t BlueRxSemHandle;
extern osSemaphoreId_t RcRxSemHandle;
extern osMutexId_t ServoControlMutexHandle;

/* Circular DMA buffer of USART3, filled by HAL_UART_Receive_DMA. */
extern uint8_t RecieveBlu[];

/* CRSF (USART1) circular DMA buffer and decoded channels (microseconds). */
#define RC_CH_NUM        16
#define RC_RX_BUF_SIZE   64
extern uint8_t RcRxBuf[];
extern volatile uint16_t RcChannels[];
extern volatile uint32_t RcLastUpdateMs;

/* Debug counters of the USART3 (HC-05) link, printed by ARMTask. */
extern volatile uint32_t BlueIdleCnt;
extern volatile uint32_t BlueRxByteCnt;
extern volatile uint32_t BlueBadFrameCnt;
extern volatile uint8_t  BlueSample[16];
extern volatile uint32_t BlueIsrCnt;
extern volatile uint32_t BlueIsrCndtr;
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define KEY_Pin GPIO_PIN_13
#define KEY_GPIO_Port GPIOC
#define LED_Pin GPIO_PIN_8
#define LED_GPIO_Port GPIOA
/* USER CODE BEGIN Private defines */
/* USART3 (BlueTask) circular reception buffer and frame layout. */
#define RX_BLU_SIZE         70
#define BLUE_HEADER         '#'
#define BLUE_TAIL           '!'
#define PACKET_BLU_SIZE     16
#define MIN_BLU_PACKET      16
#define MAX_BLU_PACKET      20
#define BLUE_CHECK_INDEX    14
#define BLUE_TAIL_INDEX     15

/* Gripper (servo channel 0) positions, toggled by the KEY button. */
#define GRIPPER_OPEN_ANGLE   90.0f
#define GRIPPER_CLOSE_ANGLE  37.0f
#define KEY_PRESSED_LEVEL    GPIO_PIN_RESET
#define KEY_DEBOUNCE_MS      20
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
