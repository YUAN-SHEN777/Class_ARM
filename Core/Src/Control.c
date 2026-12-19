/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    Control.c
  * @brief   PCA9685 I2C servo driver and the servo control task (ARMTask).
  *          ARMTask refreshes PWM channels 0..5 every 20 ms:
  *            CH0 gripper      (RC CH5 switch, PC13 KEY as fallback)
  *            CH1 base yaw     (360 degree servo, RC CH4 left stick X)
  *            CH2..CH5 arm     (4 positions from USART3, BlueTask)
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "Control.h"
#include "main.h"
#include "pca9685.h"
#include "Message.h"
#include "i2c.h"
#include "FreeRTOS.h"
#include "task.h"

/* Private define ------------------------------------------------------------*/
#define ANGLE_QX            100        /* angle unit: 1 LSB = 0.01 degree    */
#define FILTER_Q15          9830       /* 0.3 * 32768                        */
#define FILTER_Q15_INV      22938      /* 32768 - FILTER_Q15                 */
#define ANGLE_MAX_Q         (180 * ANGLE_QX)
#define SERVO_CH_NUM        6
#define GRIPPER_CHANNEL     0
#define YAW_CHANNEL         1
#define TASK_PERIOD_MS      20         /* servo refresh period               */
#define PWM_FREQ_HZ         50.0f      /* PCA9685 output frequency           */
#define SERVO_MIN_PULSE_MS  0.5f       /* pulse width for 0 degree           */
#define SERVO_MAX_PULSE_MS  2.5f       /* pulse width for 180 degree         */
#define REMOTE_MIN_US       500
#define REMOTE_MAX_US       2500
#define DMA_WAIT_MS         5
/* Bounded, so a stuck bus cannot hang the boot sequence forever. */
#define PCA9685_I2C_TIMEOUT 10U

/* RC link (ELRS receiver on USART1, CRSF). CH numbering below is 0 based:
   CH4 (human) = left stick X, CH5 (human) = SA switch. */
#define RC_CH_YAW_INDEX         3U
#define RC_CH_GRIPPER_INDEX     4U
#define RC_TIMEOUT_MS           500U
/* 360 degree continuous servo: 1.5 ms is stop, 1.0 / 2.0 ms full speed. */
#define YAW_STOP_ANGLE_Q        (90 * ANGLE_QX)
#define YAW_MIN_PULSE_US        1000
#define YAW_MAX_PULSE_US        2000
#define YAW_DEADBAND_US         30
#define RC_GRIPPER_OPEN_US      1600U
#define RC_GRIPPER_CLOSE_US     1400U

/* Private variables ---------------------------------------------------------*/
osThreadId_t myARMTaskID = NULL;
volatile uint8_t pca9685_dma_busy = 0;

/* Private function prototypes -----------------------------------------------*/
static void PCA9685_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t data);
static uint8_t PCA9685_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg);
static uint16_t CalculateOffValue(float angle);
static int32_t RemotePulseToAngleQ(uint16_t pulse_us);
static int32_t RcYawToAngleQ(uint16_t pulse_us);

/* PCA9685 low level ---------------------------------------------------------*/
static void PCA9685_WriteReg(I2C_HandleTypeDef *hi2c, uint8_t reg, uint8_t data)
{
  HAL_I2C_Mem_Write(hi2c, PCA9685_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, PCA9685_I2C_TIMEOUT);
}

static uint8_t PCA9685_ReadReg(I2C_HandleTypeDef *hi2c, uint8_t reg)
{
  uint8_t buffer = 0;
  HAL_I2C_Mem_Read(hi2c, PCA9685_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &buffer, 1, PCA9685_I2C_TIMEOUT);
  return buffer;
}

void PCA9685_Init(I2C_HandleTypeDef *hi2c)
{
  /* Enter SLEEP first: the prescaler can only be changed while asleep, and
     this also puts a known value in MODE1 whatever the power-up state was. */
  PCA9685_WriteReg(hi2c, PCA9685_MODE1, 0x10);
  HAL_Delay(5);

  PCA9685_WriteReg(hi2c, PCA9685_MODE2, 0x04);  /* totem pole outputs */

  /* Programs the prescaler, then clears SLEEP and enables auto-increment. */
  PCA9685_SetPWMFreq(hi2c, PWM_FREQ_HZ);
  HAL_Delay(10);
}

void PCA9685_Reset(I2C_HandleTypeDef *hi2c)
{
  /* Keep AI = 1, the 24 byte block write of PCA9685_Set6Servos_DMA needs it. */
  PCA9685_WriteReg(hi2c, PCA9685_MODE1, 0x20);
  HAL_Delay(10);
}

void PCA9685_SetPWMFreq(I2C_HandleTypeDef *hi2c, float freq)
{
  if (freq <= 0.0f)
  {
    return;
  }

  /* prescale = round(25 MHz / (4096 * freq)) - 1, no fudge factor: any
     correction here shifts the real frequency and therefore all pulse
     widths, which makes every servo over-travel by the same ratio. */
  float prescale_val_f = (25000000.0f / 4096.0f / freq) - 1.0f;
  uint32_t prescale_val = (uint32_t)(prescale_val_f + 0.5f);
  if (prescale_val < 3U)
  {
    prescale_val = 3U;
  }
  if (prescale_val > 255U)
  {
    prescale_val = 255U;
  }

  uint8_t old_mode = PCA9685_ReadReg(hi2c, PCA9685_MODE1);

  /* The prescaler may only be written while the oscillator is asleep. */
  PCA9685_WriteReg(hi2c, PCA9685_MODE1, (uint8_t)((old_mode & 0x7FU) | 0x10U));
  PCA9685_WriteReg(hi2c, PCA9685_PRESCALE, (uint8_t)prescale_val);
  /* Clear SLEEP and force AI: the 16 byte block write relies on auto-increment
     even when the MODE1 read above failed. */
  PCA9685_WriteReg(hi2c, PCA9685_MODE1, (uint8_t)(0x20U | (old_mode & 0x0FU)));

  HAL_Delay(10);
}

void SetPWM(I2C_HandleTypeDef *hi2c, uint8_t num, uint16_t on, uint16_t off)
{
  uint8_t reg_base = (uint8_t)(LED0_ON_L + 4 * num);

  PCA9685_WriteReg(hi2c, reg_base,     (uint8_t)(on & 0xFF));
  PCA9685_WriteReg(hi2c, reg_base + 1, (uint8_t)(on >> 8));
  PCA9685_WriteReg(hi2c, reg_base + 2, (uint8_t)(off & 0xFF));
  PCA9685_WriteReg(hi2c, reg_base + 3, (uint8_t)(off >> 8));
}

void PCA9685_Control(I2C_HandleTypeDef *hi2c, uint8_t num, float angle)
{
  SetPWM(hi2c, num, 0, CalculateOffValue(angle));
}

/* 0.5 ms .. 2.5 ms pulse inside the configured period, mapped on 12 bit. */
static uint16_t CalculateOffValue(float angle)
{
  if (angle < 0.0f)
  {
    angle = 0.0f;
  }
  if (angle > 180.0f)
  {
    angle = 180.0f;
  }

  float pulse_ms = SERVO_MIN_PULSE_MS +
                   (angle / 180.0f) * (SERVO_MAX_PULSE_MS - SERVO_MIN_PULSE_MS);
  float period_ms = 1000.0f / PWM_FREQ_HZ;

  float counts = (pulse_ms / period_ms) * 4096.0f;
  if (counts < 0.0f)
  {
    counts = 0.0f;
  }
  if (counts > 4095.0f)
  {
    counts = 4095.0f;
  }

  return (uint16_t)(counts + 0.5f);
}

HAL_StatusTypeDef PCA9685_Set6Servos_DMA(I2C_HandleTypeDef *hi2c,
                                         const float angles[6])
{
  if (pca9685_dma_busy)
  {
    return HAL_BUSY;
  }

  /* LED0_ON_L .. LED5_OFF_H = 24 registers, written with auto increment. */
  static uint8_t data[24];

  for (uint8_t ch = 0; ch < 6U; ch++)
  {
    uint16_t off = CalculateOffValue(angles[ch]);
    uint8_t base = (uint8_t)(4U * ch);

    data[base + 0U] = 0x00;
    data[base + 1U] = 0x00;
    data[base + 2U] = (uint8_t)(off & 0xFFU);
    data[base + 3U] = (uint8_t)(off >> 8);
  }

  pca9685_dma_busy = 1U;

  HAL_StatusTypeDef status = HAL_I2C_Mem_Write_DMA(hi2c, PCA9685_ADDR, LED0_ON_L,
                                                   I2C_MEMADD_SIZE_8BIT, data, 24);

  /* No transfer was started, so no completion callback will ever clear the
     flag: release it here or the next refresh would be blocked forever. */
  if (status != HAL_OK)
  {
    pca9685_dma_busy = 0U;
  }

  return status;
}

/* Helpers -------------------------------------------------------------------*/
static int32_t RemotePulseToAngleQ(uint16_t pulse_us)
{
  if (pulse_us < REMOTE_MIN_US)
  {
    pulse_us = REMOTE_MIN_US;
  }
  if (pulse_us > REMOTE_MAX_US)
  {
    pulse_us = REMOTE_MAX_US;
  }

  return ((int32_t)pulse_us - REMOTE_MIN_US) * ANGLE_MAX_Q /
         (int32_t)(REMOTE_MAX_US - REMOTE_MIN_US);
}

/* RC CH4 -> 360 degree base servo. Only the 1.0 .. 2.0 ms window is used:
   1.0 ms -> 45 deg (full speed), 1.5 ms -> 90 deg (stop), 2.0 ms -> 135 deg. */
static int32_t RcYawToAngleQ(uint16_t pulse_us)
{
  if (pulse_us < YAW_MIN_PULSE_US)
  {
    pulse_us = YAW_MIN_PULSE_US;
  }
  if (pulse_us > YAW_MAX_PULSE_US)
  {
    pulse_us = YAW_MAX_PULSE_US;
  }

  if ((pulse_us >= (1500U - YAW_DEADBAND_US)) && (pulse_us <= (1500U + YAW_DEADBAND_US)))
  {
    return YAW_STOP_ANGLE_Q;
  }

  return (int32_t)(4500 + ((int32_t)pulse_us - YAW_MIN_PULSE_US) * 9);
}

int32_t angle_fliter(int32_t angle_q, int32_t lastangle_q, int32_t alpha_q)
{
  int32_t goal_q = (lastangle_q * FILTER_Q15_INV + angle_q * alpha_q) >> 15;
  int32_t error_q = goal_q - lastangle_q;
  int32_t abs_error_q = (error_q >= 0) ? error_q : -error_q;
  int32_t step_q;

  if (abs_error_q == 0)
  {
    step_q = 0;
  }
  else if (abs_error_q < 200)
  {
    step_q = 100;                                        /* 1 degree  */
  }
  else if (abs_error_q <= 1500)
  {
    step_q = 100 + ((abs_error_q - 200) * 900) / 1300;
  }
  else if (abs_error_q <= 4000)
  {
    step_q = 1000 + ((abs_error_q - 1500) * 2000) / 2500;
  }
  else
  {
    step_q = 3000;                                       /* 30 degree */
  }

  if (error_q > 0)
  {
    lastangle_q += step_q;
    if (lastangle_q > goal_q)
    {
      lastangle_q = goal_q;
    }
  }
  else if (error_q < 0)
  {
    lastangle_q -= step_q;
    if (lastangle_q < goal_q)
    {
      lastangle_q = goal_q;
    }
  }

  return lastangle_q;
}

/* Servo task ----------------------------------------------------------------*/
void ARMTask(void *argument)
{
  SERVOBlue blue = {0};
  int32_t target_q[SERVO_CH_NUM];
  int32_t current_q[SERVO_CH_NUM];
  float angles[SERVO_CH_NUM];
  uint8_t gripper_closed = 0;
  uint8_t rc_sw_last = 0xFFU;
  uint8_t rc_sw_state = 0xFFU;
  uint8_t key_last;
  uint32_t key_edge_ms;
  TickType_t last_wake;
  uint8_t ch;
  uint32_t dbg_ms = HAL_GetTick();
  uint32_t dbg_frames = 0U;

  (void)argument;

  for (ch = 0; ch < SERVO_CH_NUM; ch++)
  {
    target_q[ch] = 90 * ANGLE_QX;
    current_q[ch] = target_q[ch];
  }
  target_q[GRIPPER_CHANNEL] = (int32_t)(GRIPPER_OPEN_ANGLE * ANGLE_QX);
  current_q[GRIPPER_CHANNEL] = target_q[GRIPPER_CHANNEL];

  /* A key already held at boot must not count as a press. */
  key_last = (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == KEY_PRESSED_LEVEL) ? 1U : 0U;
  key_edge_ms = HAL_GetTick();

  myARMTaskID = osThreadGetId();
  last_wake = xTaskGetTickCount();

  for (;;)
  {
    /* CH2..CH5 follow the newest 16 byte frame received on USART3. Draining
       the queue keeps latency low when frames arrive faster than 50 Hz. */
    SERVOBlue fresh;
    uint8_t updated = 0U;

    while (osMessageQueueGet(BlueQueueHandle, &fresh, NULL, 0U) == osOK)
    {
      blue = fresh;
      updated = 1U;
    }

    if (updated != 0U)
    {
      target_q[2] = RemotePulseToAngleQ(blue.servo0);
      target_q[3] = RemotePulseToAngleQ(blue.servo1);
      target_q[4] = RemotePulseToAngleQ(blue.servo2);
      target_q[5] = RemotePulseToAngleQ(blue.servo3);
      dbg_frames++;
    }

    uint32_t now = HAL_GetTick();

    /* Debug: every 500 ms print what the USART3 (HC-05) link delivered. */
    if ((now - dbg_ms) >= 500U)
    {
      char hx[33];
      for (uint32_t i = 0U; i < 16U; i++)
      {
        hx[i * 2U] = "0123456789ABCDEF"[(BlueSample[i] >> 4) & 0x0FU];
        hx[i * 2U + 1U] = "0123456789ABCDEF"[BlueSample[i] & 0x0FU];
      }
      hx[32] = '\0';
      dbg_ms = now;
      printf("up=%u frame=%lu s0=%u s1=%u s2=%u s3=%u cmd=%u idle=%lu bytes=%lu bad=%lu isr=%lu cndtr=%lu raw=%s\r\n",
             (unsigned)(dbg_frames != 0U),
             (unsigned long)dbg_frames,
             (unsigned)blue.servo0, (unsigned)blue.servo1,
             (unsigned)blue.servo2, (unsigned)blue.servo3,
             (unsigned)blue.cmd,
             (unsigned long)BlueIdleCnt,
             (unsigned long)BlueRxByteCnt,
             (unsigned long)BlueBadFrameCnt,
             (unsigned long)BlueIsrCnt,
             (unsigned long)BlueIsrCndtr,
             hx);
      dbg_frames = 0U;
    }

    uint8_t key_down = (HAL_GPIO_ReadPin(KEY_GPIO_Port, KEY_Pin) == KEY_PRESSED_LEVEL) ? 1U : 0U;
    uint8_t key_event = (key_down && !key_last &&
                         ((now - key_edge_ms) >= KEY_DEBOUNCE_MS)) ? 1U : 0U;
    if (key_event != 0U)
    {
      key_edge_ms = now;
    }
    key_last = key_down;

    uint8_t rc_alive = ((RcLastUpdateMs != 0U) &&
                        ((now - RcLastUpdateMs) <= RC_TIMEOUT_MS)) ? 1U : 0U;

    if (rc_alive != 0U)
    {
      /* CH4 (left stick X) drives the 360 degree base servo. */
      target_q[YAW_CHANNEL] = RcYawToAngleQ(RcChannels[RC_CH_YAW_INDEX]);

      /* CH5 (SA) selects gripper open / close, with hysteresis. Only a change
         of the switch position acts, so a bluetooth cmd toggle that arrives
         later is not overwritten every cycle. */
      uint16_t sw = RcChannels[RC_CH_GRIPPER_INDEX];
      if (sw > RC_GRIPPER_OPEN_US)
      {
        rc_sw_state = 0U;
      }
      else if (sw < RC_GRIPPER_CLOSE_US)
      {
        rc_sw_state = 1U;
      }
      if ((rc_sw_state != 0xFFU) && (rc_sw_state != rc_sw_last))
      {
        rc_sw_last = rc_sw_state;
        gripper_closed = rc_sw_state;
      }
    }
    else
    {
      /* RC lost: stop the continuous rotation servo and let the PC13 key
         toggle the gripper as before. */
      target_q[YAW_CHANNEL] = YAW_STOP_ANGLE_Q;

      if (key_event != 0U)
      {
        gripper_closed = gripper_closed ? 0U : 1U;
      }
    }

    /* Bluetooth cmd (USART3 frame byte 13) toggles the gripper regardless of
       the RC state: the last event wins. */
    if ((updated != 0U) && (blue.cmd == 1U))
    {
      gripper_closed = gripper_closed ? 0U : 1U;
    }

    target_q[GRIPPER_CHANNEL] = (int32_t)((gripper_closed ? GRIPPER_CLOSE_ANGLE
                                                         : GRIPPER_OPEN_ANGLE) * ANGLE_QX);

    for (ch = 0; ch < SERVO_CH_NUM; ch++)
    {
      current_q[ch] = angle_fliter(target_q[ch], current_q[ch], FILTER_Q15);
      angles[ch] = current_q[ch] / (float)ANGLE_QX;
    }

    osThreadFlagsClear(DMA_COMPLETE_FLAG);

    osMutexAcquire(ServoControlMutexHandle, osWaitForever);
    HAL_StatusTypeDef status = PCA9685_Set6Servos_DMA(&hi2c1, angles);
    osMutexRelease(ServoControlMutexHandle);

    if (status == HAL_OK)
    {
      uint32_t flags = osThreadFlagsWait(DMA_COMPLETE_FLAG, osFlagsWaitAny, DMA_WAIT_MS);
      if ((flags & osFlagsError) != 0U)
      {
        pca9685_dma_busy = 0;   /* timeout: do not block the next refresh */
      }
    }
    /* HAL_BUSY: previous transfer still running, skip this cycle. */

    vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(TASK_PERIOD_MS));
  }
}

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
