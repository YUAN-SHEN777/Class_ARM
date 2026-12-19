/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
#include "usart.h"

/* USER CODE BEGIN 0 */
#include "Message.h"
#include <string.h>

/* USART3 circular DMA buffer, written by the DMA and read by BlueTask. */
uint8_t RecieveBlu[RX_BLU_SIZE];

/* USART1 circular DMA buffer for the ELRS receiver (CRSF protocol). */
uint8_t RcRxBuf[RC_RX_BUF_SIZE];
volatile uint16_t RcChannels[RC_CH_NUM];
volatile uint32_t RcLastUpdateMs = 0U;

/* Debug counters for the USART3 (HC-05) link, printed by ARMTask. */
volatile uint32_t BlueIdleCnt = 0U;
volatile uint32_t BlueRxByteCnt = 0U;
volatile uint32_t BlueBadFrameCnt = 0U;
volatile uint8_t  BlueSample[16];
/* Taken directly in the USART3 IDLE ISR (independent of task scheduling). */
volatile uint32_t BlueIsrCnt = 0U;
volatile uint32_t BlueIsrCndtr = 0U;
/* USER CODE END 0 */

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart1_rx;
DMA_HandleTypeDef hdma_usart1_tx;
DMA_HandleTypeDef hdma_usart3_rx;

/* USART1 init function */

void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;  /* debug printf port (was 420000 CRSF) */
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}
/* USART3 init function */

void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 38400;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART1 DMA Init */
    /* USART1_RX Init */
    hdma_usart1_rx.Instance = DMA1_Channel5;
    hdma_usart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_usart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart1_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart1_rx.Init.Mode = DMA_CIRCULAR;
    hdma_usart1_rx.Init.Priority = DMA_PRIORITY_LOW;
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmarx,hdma_usart1_rx);

    /* USART1_TX Init */
    hdma_usart1_tx.Instance = DMA1_Channel4;
    hdma_usart1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
    hdma_usart1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart1_tx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart1_tx.Init.Mode = DMA_NORMAL;
    hdma_usart1_tx.Init.Priority = DMA_PRIORITY_LOW;
    if (HAL_DMA_Init(&hdma_usart1_tx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmatx,hdma_usart1_tx);

    /* USART1 interrupt Init */
    HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspInit 1 */

  /* USER CODE END USART1_MspInit 1 */
  }
  else if(uartHandle->Instance==USART3)
  {
  /* USER CODE BEGIN USART3_MspInit 0 */

  /* USER CODE END USART3_MspInit 0 */
    /* USART3 clock enable */
    __HAL_RCC_USART3_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**USART3 GPIO Configuration
    PB10     ------> USART3_TX
    PB11     ------> USART3_RX
    */
    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_11;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* USART3 DMA Init */
    /* USART3_RX Init */
    hdma_usart3_rx.Instance = DMA1_Channel3;
    hdma_usart3_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_usart3_rx.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_usart3_rx.Init.MemInc = DMA_MINC_ENABLE;
    hdma_usart3_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart3_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
    hdma_usart3_rx.Init.Mode = DMA_CIRCULAR;
    hdma_usart3_rx.Init.Priority = DMA_PRIORITY_LOW;
    if (HAL_DMA_Init(&hdma_usart3_rx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle,hdmarx,hdma_usart3_rx);

    /* USART3 interrupt Init */
    HAL_NVIC_SetPriority(USART3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(USART3_IRQn);
  /* USER CODE BEGIN USART3_MspInit 1 */

  /* USER CODE END USART3_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART1)
  {
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PA9     ------> USART1_TX
    PA10     ------> USART1_RX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_9|GPIO_PIN_10);

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmarx);
    HAL_DMA_DeInit(uartHandle->hdmatx);

    /* USART1 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART1_IRQn);
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  }
  else if(uartHandle->Instance==USART3)
  {
  /* USER CODE BEGIN USART3_MspDeInit 0 */

  /* USER CODE END USART3_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART3_CLK_DISABLE();

    /**USART3 GPIO Configuration
    PB10     ------> USART3_TX
    PB11     ------> USART3_RX
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_10|GPIO_PIN_11);

    /* USART3 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmarx);

    /* USART3 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART3_IRQn);
  /* USER CODE BEGIN USART3_MspDeInit 1 */

  /* USER CODE END USART3_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
void Blue_UART_Start(void)
{
  /* Raw circular DMA + IDLE only. HAL_UART_Receive_DMA() enables the error
     interrupt (EIE), and HAL_UART_IRQHandler() then aborts the DMA reception
     for good on any FE/NE/ORE flag (and its completion callback stops at the
     first circular lap). Starting the DMA directly keeps the link alive. */
  __HAL_UART_CLEAR_IDLEFLAG(&huart3);
  HAL_DMA_Start(&hdma_usart3_rx, (uint32_t)&huart3.Instance->DR,
                (uint32_t)RecieveBlu, RX_BLU_SIZE);
  __HAL_UART_ENABLE_IT(&huart3, UART_IT_IDLE);
  SET_BIT(huart3.Instance->CR3, USART_CR3_DMAR);
}

/* Frame: '#' servo0(2) servo1(2) servo2(2) servo3(2) mastertime(4) cmd(1) crc(1) '!' */
uint8_t is_valid_blu_packet(uint8_t *packet, uint32_t length)
{
  if (length != PACKET_BLU_SIZE)
  {
    return 0;
  }
  if ((packet[0] != BLUE_HEADER) || (packet[BLUE_TAIL_INDEX] != BLUE_TAIL))
  {
    return 0;
  }

  uint8_t checksum = 0;
  for (uint32_t i = 0; i < BLUE_CHECK_INDEX; i++)
  {
    checksum = (uint8_t)(checksum + packet[i]);
  }

  return (checksum == packet[BLUE_CHECK_INDEX]) ? 1 : 0;
}

void parse_blu_packet(uint8_t *packet, uint32_t length)
{
  SERVOBlue servo;

  if (length < PACKET_BLU_SIZE)
  {
    return;
  }

  servo.cmd = packet[13];
  memcpy(&servo.servo0, &packet[1], sizeof(servo.servo0));
  memcpy(&servo.servo1, &packet[3], sizeof(servo.servo1));
  memcpy(&servo.servo2, &packet[5], sizeof(servo.servo2));
  memcpy(&servo.servo3, &packet[7], sizeof(servo.servo3));
  memcpy(&servo.mastertime, &packet[9], sizeof(servo.mastertime));

  (void)osMessageQueuePut(BlueQueueHandle, &servo, 0U, 0U);
}

/* Wakes up on every USART3 IDLE event and drains the circular DMA buffer. */
void StartBlueTask(void *argument)
{
  uint8_t packet[MAX_BLU_PACKET];
  uint32_t last_pos = 0;
  uint32_t last_wp = 0;

  (void)argument;

  Blue_UART_Start();

  for (;;)
  {
    osSemaphoreAcquire(BlueRxSemHandle, osWaitForever);

    uint32_t write_pos = RX_BLU_SIZE - __HAL_DMA_GET_COUNTER(&hdma_usart3_rx);
    BlueIdleCnt++;
    {
      uint32_t delta = (write_pos >= last_wp) ? (write_pos - last_wp)
                                              : (RX_BLU_SIZE - last_wp + write_pos);
      BlueRxByteCnt += delta;
      last_wp = write_pos;
    }
    if (write_pos != last_pos)
    {
      for (uint32_t k = 0; k < 16U; k++)
      {
        BlueSample[k] = RecieveBlu[(last_pos + k) % RX_BLU_SIZE];
      }
    }
    uint32_t available = (write_pos >= last_pos) ? (write_pos - last_pos)
                                                 : (RX_BLU_SIZE - last_pos + write_pos);
    uint8_t waiting_more = 0;

    while ((available >= MIN_BLU_PACKET) && (waiting_more == 0))
    {
      uint32_t start = last_pos;
      uint32_t searched = 0;

      while ((searched < available) && (RecieveBlu[start] != BLUE_HEADER))
      {
        start = (start + 1U) % RX_BLU_SIZE;
        searched++;
      }

      if (searched >= available)
      {
        last_pos = write_pos;   /* no header left, drop the whole batch */
        break;
      }

      uint32_t left = available - searched;
      uint32_t window = (left < MAX_BLU_PACKET) ? left : MAX_BLU_PACKET;
      uint32_t len = 0;

      /* Only look for the tail at or beyond the minimum frame length, so a
         0x21 byte inside the binary payload can't truncate the frame. */
      for (uint32_t k = MIN_BLU_PACKET; k <= window; k++)
      {
        if (RecieveBlu[(start + k - 1U) % RX_BLU_SIZE] == BLUE_TAIL)
        {
          len = k;
          break;
        }
      }

      if (len < MIN_BLU_PACKET)
      {
        if (left > MAX_BLU_PACKET)
        {
          /* too much data without a tail: drop this header and resync */
          last_pos = (start + 1U) % RX_BLU_SIZE;
          available -= (searched + 1U);
          continue;
        }
        /* incomplete frame, keep it until the next IDLE event */
        last_pos = start;
        waiting_more = 1;
        break;
      }

      for (uint32_t k = 0; k < len; k++)
      {
        packet[k] = RecieveBlu[(start + k) % RX_BLU_SIZE];
      }

      if (is_valid_blu_packet(packet, len))
      {
        parse_blu_packet(packet, len);
      }
      else
      {
        BlueBadFrameCnt++;
      }

      last_pos = (start + len) % RX_BLU_SIZE;
      available -= (searched + len);
    }
  }
}

/* CRSF / ELRS receiver on USART1 --------------------------------------------*/
#define CRSF_SYNC_BYTE      0xC8U
#define CRSF_TYPE_RC_CH     0x16U
#define CRSF_RC_FRAME_LEN   24U   /* type + 22 payload + crc */
#define CRSF_MAX_FRAME_LEN  62U

static uint8_t Crc8DvbS2(uint8_t crc, uint8_t data)
{
  crc ^= data;
  for (uint8_t i = 0; i < 8U; i++)
  {
    if ((crc & 0x80U) != 0U)
    {
      crc = (uint8_t)((crc << 1) ^ 0xD5U);
    }
    else
    {
      crc = (uint8_t)(crc << 1);
    }
  }
  return crc;
}

/* CRSF raw 172..1811 <-> 988..2012 us (992 -> 1500 us). */
static uint16_t CrsfRawToUs(uint16_t raw)
{
  int32_t us = 988 + ((((int32_t)raw - 172) * 1024) / 1639);
  if (us < 988)
  {
    us = 988;
  }
  if (us > 2012)
  {
    us = 2012;
  }
  return (uint16_t)us;
}

static void CrsfParseFrame(const uint8_t *frame, uint8_t frame_len)
{
  if ((frame_len < CRSF_RC_FRAME_LEN) || (frame[2] != CRSF_TYPE_RC_CH))
  {
    return;
  }

  const uint8_t *payload = &frame[3];
  uint32_t bitbuf = 0U;
  uint8_t bits = 0U;
  uint8_t idx = 0U;

  for (uint8_t i = 0U; (i < 22U) && (idx < RC_CH_NUM); i++)
  {
    bitbuf |= (uint32_t)payload[i] << bits;
    bits += 8U;

    while ((bits >= 11U) && (idx < RC_CH_NUM))
    {
      uint16_t raw = (uint16_t)(bitbuf & 0x7FFU);
      RcChannels[idx++] = CrsfRawToUs(raw);
      bitbuf >>= 11;
      bits -= 11U;
    }
  }

  RcLastUpdateMs = HAL_GetTick();
}

void Rc_UART_Start(void)
{
  __HAL_UART_CLEAR_IDLEFLAG(&huart1);
  __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
  HAL_UART_Receive_DMA(&huart1, RcRxBuf, RC_RX_BUF_SIZE);
}

void RcTask(void *argument)
{
  uint8_t frame[64];
  uint32_t last_pos = 0U;

  (void)argument;

  Rc_UART_Start();

  for (;;)
  {
    osSemaphoreAcquire(RcRxSemHandle, osWaitForever);

    uint32_t write_pos = RC_RX_BUF_SIZE - __HAL_DMA_GET_COUNTER(&hdma_usart1_rx);
    uint32_t available = (write_pos >= last_pos) ? (write_pos - last_pos)
                                                 : (RC_RX_BUF_SIZE - last_pos + write_pos);

    while (available > 0U)
    {
      uint32_t start = last_pos;
      uint32_t searched = 0U;

      while ((searched < available) && (RcRxBuf[start] != CRSF_SYNC_BYTE))
      {
        start = (start + 1U) % RC_RX_BUF_SIZE;
        searched++;
      }

      if (searched >= available)
      {
        last_pos = write_pos;
        break;
      }

      if ((available - searched) < 2U)
      {
        last_pos = start;   /* wait for the length byte */
        break;
      }

      uint8_t frame_len = RcRxBuf[(start + 1U) % RC_RX_BUF_SIZE];
      if ((frame_len < 2U) || (frame_len > CRSF_MAX_FRAME_LEN))
      {
        last_pos = (start + 1U) % RC_RX_BUF_SIZE;   /* resync */
        available -= (searched + 1U);
        continue;
      }

      uint32_t total = (uint32_t)frame_len + 2U;
      if ((available - searched) < total)
      {
        last_pos = start;   /* incomplete frame, wait for next IDLE */
        break;
      }

      for (uint32_t k = 0U; k < total; k++)
      {
        frame[k] = RcRxBuf[(start + k) % RC_RX_BUF_SIZE];
      }

      uint8_t crc = 0U;
      for (uint32_t i = 2U; i < (1U + frame_len); i++)
      {
        crc = Crc8DvbS2(crc, frame[i]);
      }

      if (crc == frame[1U + frame_len])
      {
        CrsfParseFrame(frame, frame_len);
      }

      last_pos = (start + total) % RC_RX_BUF_SIZE;
      available -= (searched + total);
    }
  }
}
/* USER CODE END 1 */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
