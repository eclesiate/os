#include "main.h"
#include <stdio.h>
#include "common.h"
#include "k_task.h"
#include "k_mem.h"
#include <stdlib.h> //for testing
#include "string.h" //for testing



int main(void)
{

 /* MCU Configuration: Don't change this or the whole chip won't work!*/

 /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
 HAL_Init();
 /* Configure the system clock */
 SystemClock_Config();

 /* Initialize all configured peripherals */
 MX_GPIO_Init();
 MX_USART2_UART_Init();
 /* MCU Configuration is now complete. Start writing your code below this line */


 while (1);
}
