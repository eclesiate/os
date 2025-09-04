//#include "main.h"
//#include <stdio.h>
//#include "common.h"
//#include "k_task.h"
//#include "k_mem.h"
//#include <stdlib.h> //for testing
//#include "string.h" //for testing
//
//int i_test = 0;
//
//int i_test2 = 0;
//
//
//void Task1(void *) {
//      printf("First\r\n");
//      osTaskExit();
//}
//
//void Task2(void *) {
//	printf("second\r\n");
//	osTaskExit();
//}
//
//void Task3(void *) {
//	printf("third\r\n");
//	osTaskExit();
//}
//
//void Task4(void *) {
//	printf("fourth\r\n");
//	osTaskExit();
//}
//
//
//int main(void)
//{
//
//  /* MCU Configuration: Don't change this or the whole chip won't work!*/
//
//  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
//  HAL_Init();
//  /* Configure the system clock */
//  SystemClock_Config();
//
//  /* Initialize all configured peripherals */
//  MX_GPIO_Init();
//  MX_USART2_UART_Init();
//  /* MCU Configuration is now complete. Start writing your code below this line */
//
//  osKernelInit();
//  k_mem_init();
//
//  TCB st_mytask;
//  st_mytask.stack_size = STACK_SIZE;
//  st_mytask.ptask = &Task1;
//  osCreateDeadlineTask(4, &st_mytask);
//
//  st_mytask.ptask = &Task2;
//  osCreateDeadlineTask(5, &st_mytask);
//
//  st_mytask.ptask = &Task3;
//  osCreateDeadlineTask(6, &st_mytask);
//
//  st_mytask.ptask = &Task4;
//  osCreateDeadlineTask(7, &st_mytask);
//
//  osKernelStart();
//
//  while (1);
// }
