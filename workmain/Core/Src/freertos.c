/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for SendTask */
osThreadId_t SendTaskHandle;
const osThreadAttr_t SendTask_attributes = {
  .name = "SendTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myRecTask */
osThreadId_t myRecTaskHandle;
const osThreadAttr_t myRecTask_attributes = {
  .name = "myRecTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for KeyTask03 */
osThreadId_t KeyTask03Handle;
const osThreadAttr_t KeyTask03_attributes = {
  .name = "KeyTask03",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myMessageQueue01 */
osMessageQueueId_t myMessageQueue01Handle;
const osMessageQueueAttr_t myMessageQueue01_attributes = {
  .name = "myMessageQueue01"
};
/* Definitions for SendSERBinarySem01 */
osSemaphoreId_t SendSERBinarySem01Handle;
const osSemaphoreAttr_t SendSERBinarySem01_attributes = {
  .name = "SendSERBinarySem01"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
osSemaphoreId_t  RECSERBinarySem02Handle;
const osSemaphoreAttr_t  RECSERBinarySem02_attributes = {
  .name = "RECSERBinarySem02"
};
/* USER CODE END FunctionPrototypes */

void StartSendTask(void *argument);
void StartRecTask02(void *argument);
void StartTask03(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of SendSERBinarySem01 */
  SendSERBinarySem01Handle = osSemaphoreNew(1, 1, &SendSERBinarySem01_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  RECSERBinarySem02Handle = osSemaphoreNew(1, 1, &RECSERBinarySem02_attributes);
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of myMessageQueue01 */
  myMessageQueue01Handle = osMessageQueueNew (16, sizeof(uint8_t), &myMessageQueue01_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of SendTask */
  SendTaskHandle = osThreadNew(StartSendTask, NULL, &SendTask_attributes);

  /* creation of myRecTask */
  myRecTaskHandle = osThreadNew(StartRecTask02, NULL, &myRecTask_attributes);

  /* creation of KeyTask03 */
  KeyTask03Handle = osThreadNew(StartTask03, NULL, &KeyTask03_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartSendTask */
/**
  * @brief  Function implementing the SendTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartSendTask */
__weak void StartSendTask(void *argument)
{
  /* USER CODE BEGIN StartSendTask */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartSendTask */
}

/* USER CODE BEGIN Header_StartRecTask02 */
/**
* @brief Function implementing the myRecTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartRecTask02 */
__weak void StartRecTask02(void *argument)
{
  /* USER CODE BEGIN StartRecTask02 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartRecTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the KeyTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
__weak void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTask03 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
