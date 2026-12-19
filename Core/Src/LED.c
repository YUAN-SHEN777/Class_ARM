#include <LED.h>
#include <main.h>
#include "usart.h"

void StartLightTask(void *argument)
{
	for(;;)
	{
		HAL_GPIO_TogglePin(LED_GPIO_Port,LED_Pin);
		osDelay(1000);
	}
}
