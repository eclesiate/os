#include "common.h"
#include <stdio.h>

void print_continuously(void){
	while(1){
		printf("Thread!\r\n");
	}
}

// void setupStack(void){
// 	*(--stackptr) = 1 << 24; // This is xPSR, should be Thumb mode
// 	// *(--stackptr) = (uint32_t)print_continuously; //the function name

// 	for (int i=0; i<14; i++){
// 		*(--stackptr) = 0xA;
// 	}
// }

 void triggerPendSV(void) {
     SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk; // Request PendSV execution
 }

void SVC_Handler_Main(unsigned int *svc_args) {
    unsigned int svc_number;
    svc_number = ((char *)svc_args[6])[-2];
    // printf("SVC Number: %d\r\n", svc_number);

    switch (svc_number) {
//        case 69:
//            // setupStack();
//            thread_handler1();
//            break;
        case 88:
            thread_handler1();
            break;
        case 100:
            triggerPendSV();
            break;
            //PendSV_Handler();
        default:
            break;
    }
}
