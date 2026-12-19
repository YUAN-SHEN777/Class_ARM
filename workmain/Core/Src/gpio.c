/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   This file provides code for the configuration
  *          of all used GPIO pins.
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

/* Includes ------------------------------------------------------------------*/
#include "gpio.h"

/* USER CODE BEGIN 0 */
#include <cmsis_os2.h>
#include <Freertos.h>
/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/** Configure pins as
        * Analog
        * Input
        * Output
        * EVENT_OUT
        * EXTI
*/
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

  /*Configure GPIO pin : PtPin */
  GPIO_InitStruct.Pin = FLASH1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(FLASH1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : PC13 (onboard LED, active low) */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

}

/* USER CODE BEGIN 2 */
void StartTask03(void *argument)
{
 // 按键状态定义
    #define KEY_STATE_IDLE      0  // 空闲状态，等待按下
    #define KEY_STATE_PRESS     1  // 按下消抖状态
    #define KEY_STATE_PRESSED   2  // 已按下状态，等待释放
    #define KEY_STATE_RELEASE   3  // 释放消抖状态
    
    uint8_t key_state = KEY_STATE_IDLE;
    uint8_t key_counter = 0;
    uint8_t key_event = 0;  // 按键事件标志
    
    for(;;)
    {
        uint8_t current_level = HAL_GPIO_ReadPin(FLASH1_GPIO_Port, FLASH1_Pin);
        
        switch(key_state)
        {
        case KEY_STATE_IDLE:  // 空闲状态，等待按下
            if(current_level == 0)  // 检测到低电平（按下）
            {
                key_state = KEY_STATE_PRESS;  // 进入按下消抖状态
                key_counter = 0;
            }
            break;
            
        case KEY_STATE_PRESS:  // 按下消抖状态
            if(current_level == 0)  // 持续为低
            {
                key_counter++;
                if(key_counter >= 3)  // 连续3次为低，确认按下
                {
                    key_state = KEY_STATE_PRESSED;  // 进入已按下状态
                }
            }
            else  // 中间出现高电平，是抖动
            {
                key_state = KEY_STATE_IDLE;  // 返回空闲状态
            }
            break;
            
        case KEY_STATE_PRESSED:  // 已按下状态，等待释放
            if(current_level == 1)  // 检测到高电平（释放）
            {
                key_state = KEY_STATE_RELEASE;  // 进入释放消抖状态
                key_counter = 0;
            }
            break;
            
        case KEY_STATE_RELEASE:  // 释放消抖状态
            if(current_level == 1)  // 持续为高
            {
                key_counter++;
                if(key_counter >= 3)  // 连续3次为高，确认释放
                {
                    key_state = KEY_STATE_IDLE;  // 返回空闲状态
                    key_event = 1;  // 标记按键事件发生
                }
            }
            else  // 中间出现高电平，是抖动
            {
                key_state = KEY_STATE_PRESSED;  // 返回已按下状态
            }
            break;
        }
	   if(key_event)
        {
            key_event = 0;
            uint8_t cmd = 1;
		 printf("OK\r\n");
            osMessageQueuePut(myMessageQueue01Handle,&cmd,NULL,5);

        }
	 //HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
		osDelay(20);
	}
}
/* USER CODE END 2 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
