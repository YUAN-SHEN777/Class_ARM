#include <main.h>
#include <SendBlue.h>
#include "freertos.h"
#include "usart.h"
#include "string.h"
#include "Control.h"
#include "task.h"
#include "main.h"

void uint16_to_ascii_4digits(uint16_t value, uint8_t* buffer);
	
void StartSendTask(void *argument)
{
    TickType_t xLasttimeWakeTime=xTaskGetTickCount();
	const TickType_t xFrequency=pdMS_TO_TICKS(20);
	uint8_t tx_cmd_0[] ="#000PRAD!\r\n";
    uint8_t tx_cmd_1[] ="#001PRAD!\r\n";
    uint8_t tx_cmd_2[] = "#002PRAD!\r\n";
	uint8_t tx_cmd_3[] ="#003PRAD!\r\n";
    //uint8_t tx_cmd_4[] ="#004PRAD!\r\n";
    uint8_t bluecmd[16] = {0};
     // 1. 构造包头
        bluecmd[0] = '#';
        
        // 2. 设置命令
       bluecmd[1] = 0;  // 根据你的协议设置命令字符，比如'0'
        
 
    bluecmd[15]='!';
    osSemaphoreAcquire(SendSERBinarySem01Handle, 0);

    for(;;)
    {
	    //printf("开\r\n");
        HAL_UART_Transmit_DMA(&huart2,tx_cmd_0,sizeof(tx_cmd_0)-1);
        osSemaphoreAcquire(SendSERBinarySem01Handle,100);
        HAL_UART_Transmit_DMA(&huart2,tx_cmd_1,sizeof(tx_cmd_1)-1);
        osSemaphoreAcquire(SendSERBinarySem01Handle,100);
        HAL_UART_Transmit_DMA(&huart2,tx_cmd_2,sizeof(tx_cmd_2)-1);
        osSemaphoreAcquire(SendSERBinarySem01Handle,100);
        HAL_UART_Transmit_DMA(&huart2,tx_cmd_3,sizeof(tx_cmd_3)-1);
        osSemaphoreAcquire(SendSERBinarySem01Handle,100);
        //HAL_UART_Transmit_DMA(&huart2,tx_cmd_4,sizeof(tx_cmd_4)-1);
        //osSemaphoreAcquire(SendSERBinarySem01Handle,100);
	    uint8_t cmd=0;
        osMessageQueueGet(myMessageQueue01Handle,&cmd,NULL,0);
	    if(cmd==1)
	    {
		  bluecmd[13]=1;
	    }
	    else
	    {
		  bluecmd[13]=0;
	    }
	    
		memcpy(&bluecmd[1],&re_show.Servo0,2);
		memcpy(&bluecmd[3],&re_show.Servo1,2);
		memcpy(&bluecmd[5],&re_show.Servo2,2);
		memcpy(&bluecmd[7],&re_show.Servo3,2);
	       uint32_t current_time=HAL_GetTick();
		memcpy(&bluecmd[9],&current_time,4);
        

        uint8_t checksum = 0;
        for (uint8_t i = 0; i < 14; i++)
        {
            checksum = (uint8_t)(checksum + bluecmd[i]);
        }
        // 只取低8位
        checksum &= 0xFF;
        bluecmd[14]=checksum;

HAL_UART_Transmit_DMA(&huart1,bluecmd,sizeof(bluecmd));
	    
	  HAL_UART_Transmit_DMA(&huart3,bluecmd,sizeof(bluecmd));
	 HAL_GPIO_TogglePin(GPIOC,GPIO_PIN_13);
	 //osDelay(1000);
        vTaskDelayUntil(&xLasttimeWakeTime,xFrequency);
    }
}

void uint16_to_ascii_4digits(uint16_t value, uint8_t* buffer)
{
    if (value > 9999) value = 9999;
    
    buffer[0] = (value / 1000) + '0';
    buffer[1] = ((value % 1000) / 100) + '0';
    buffer[2] = ((value % 100) / 10) + '0';
    buffer[3] = (value % 10) + '0';
}
