#include <stdio.h>
#include "common.h"
#include "kernel.h"
#include "main.h"
#include "k_task.h"

volatile uint8_t osKernelStarted = 0;

kernel_task_t kernel_task = {.initialize=UNINITIALIZED};

uint32_t* null_stack;
TCB null_tcb = {
    .ptask = null_task,
    .tid = TID_NULL,
    .state = READY,
    .stack_size = STACK_SIZE,
	.deadline = DEFAULT_DEADLINE,
	.timeslice_length = DEFAULT_DEADLINE
};

uint32_t* stackptr = 0x20018000 - MAIN_STACK_SIZE;
void init_pendsv(void) {
    SCB_SHPR3 |= (PENDSV_PRIORITY << 16); // Set PendSV priority to lowest
}

void osKernelInit(void){

	 __disable_irq();
	SysTick->VAL = 0;
	//SysTick->LOAD = (SystemCoreClock / 1000UL) - 1;
	//SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	//DWT->CYCCNT = 0;

    //Setting interrupt priority
    SHPR3 = (SHPR3 & ~(0xFFU << 24)) | (0xF0U << 24);//SysTick is lowest priority (highest number)
    SHPR3 = (SHPR3 & ~(0xFFU << 16)) | (0xE0U << 16);//PendSV is in the middle
    SHPR2 = (SHPR2 & ~(0xFFU << 24)) | (0xD0U << 24);//SVC is highest priority (lowest number)

	init_pendsv();
	queue_init();
    if (kernel_task.initialize == INITIALIZED){
        return;
    }
    kernel_task.task_count = 0;
    kernel_task.running_task = TASK_NOT_RUNNING;
    kernel_task.current_tid = TID_NULL;
    kernel_task.kernel_allocated_list = NULL;
    kernel_task.total_stack_size = (uint32_t)MSP_INIT_VAL - MAIN_STACK_SIZE;
    for (int i=0; i<MAX_TASKS; i++){
        kernel_task.tcb_array[i].state = DORMANT;
        kernel_task.tcb_array[i].tid = i;
        kernel_task.tcb_array[i].stack_size = TID_NULL;
        kernel_task.tcb_array[i].stack_high = 0;
        kernel_task.tcb_array[i].task_allocated_list = NULL;
    }
    kernel_task.initialize = INITIALIZED;

}

int osTaskRun(TCB task) {
	stackptr = task.stack_high;
	*(--stackptr) = 1 << 24;
	*(--stackptr) = (uint32_t) task.ptask;
	for (int i=0; i<14; i++){
		*(--stackptr) = 0xA;
	}
    task.ptask_curr = stackptr;
	__set_PSP(stackptr);

	__asm("SVC #88");
}


int osCreateTask(TCB* task){
	if (task == NULL || kernel_task.task_count >= MAX_TASKS || kernel_task.total_stack_size < task->stack_size
        || task->stack_size >= MAX_STACK_SIZE){
	        return RTX_ERR;
	    }
    
    // Assign TID to new task
    int tid = -1;
    for (int i=0; i<MAX_TASKS-1; i++){
        if (kernel_task.tcb_array[i].state == DORMANT){
            tid = i+1; // TID will be [1,15] range
            break;
        }
    }
    
    if (tid == -1){ // If TID is not assigned
        return RTX_ERR;
    }

    TCB* new_task = &kernel_task.tcb_array[tid-1];
    *new_task = *task;
    new_task->tid = tid;
    new_task->state = READY; // set the state to be ready

    // Stack setup
    new_task->stack_size = THREAD_STACK_SIZE;
    //uint32_t *stackptr1 = (uint32_t)MSP_INIT_VAL - MAIN_STACK_SIZE - ((tid-1)*THREAD_STACK_SIZE);
    uint32_t *stackptr1 = (U32*)k_mem_alloc(new_task->stack_size);
    switch_ownership(stackptr1, kernel_task.current_tid, new_task->tid);
    stackptr1 += (new_task->stack_size/4);
    new_task->stack_high = (uint32_t)stackptr1; //Set stack address to end of block (because stack is from high address to low address)
    *(--stackptr1) = 1 << 24;
    *(--stackptr1) = (uint32_t)new_task->ptask;
    for (int i=0; i<14; i++){
        *(--stackptr1) = 0xA;
    }
    new_task->ptask_curr = NULL;
    //new_task->task_allocated_list = NULL;
    new_task->timeslice_length = DEFAULT_DEADLINE;
    new_task->deadline = DEFAULT_DEADLINE;
    kernel_task.total_stack_size -= new_task->stack_size;
    kernel_task.task_count++; // Update counter of tasks
    *task = *new_task;
    queue_push(new_task);

    //Must context switch when this new deadline is less than current
    if(kernel_task.current_tid > 0) {
        if(new_task->deadline < kernel_task.tcb_array[kernel_task.current_tid - 1].timeslice_length){
            osYield();
        }
    }

    return RTX_OK;
}


int osKernelStart(void){
    if (kernel_task.initialize == UNINITIALIZED || kernel_task.running_task == TASK_RUNNING){
        return RTX_ERR;
    }

    null_stack = (U32*)k_mem_alloc(STACK_SIZE) + STACK_SIZE/4;
    null_tcb.stack_high = (uint32_t)((uint8_t*)null_stack);

    TCB* scheduled_task = peek();

    scheduled_task->state = RUNNING;
    kernel_task.current_tid = scheduled_task->tid;
    kernel_task.running_task = TASK_RUNNING;

    set_currentTCB(scheduled_task);
    osKernelStarted = 1;
    __enable_irq();

    SysTick->VAL = 0;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    //DWT->CYCCNT = 0;

    osTaskRun(*scheduled_task);
    return RTX_OK;
}

void osYield(void){
    //Call Pendsv
	triggerPendSV();
}

int osTaskInfo(task_t TID, TCB* task_copy){
    if (kernel_task.tcb_array[TID-1].state == DORMANT){
        return RTX_ERR;
    }
    task_copy->state = kernel_task.tcb_array[TID-1].state;
    task_copy->stack_high = kernel_task.tcb_array[TID-1].stack_high;
    task_copy->stack_size = kernel_task.tcb_array[TID-1].stack_size;
    task_copy->state = kernel_task.tcb_array[TID-1].state;
    task_copy->tid = kernel_task.tcb_array[TID-1].tid;
    task_copy->ptask = kernel_task.tcb_array[TID-1].ptask;
    task_copy->timeslice_length = kernel_task.tcb_array[TID-1].timeslice_length;
    task_copy->deadline = kernel_task.tcb_array[TID-1].deadline;
    return RTX_OK;
}


task_t osGetTID (void){
    if (kernel_task.running_task == TASK_NOT_RUNNING){
        return TID_NULL;
    }
    return kernel_task.current_tid;
}

int osTaskExit(void) {
	TCB* currentTCB = get_currentTCB();
	currentTCB->state = DORMANT;
	kernel_task.task_count--;
	kernel_task.total_stack_size += currentTCB->stack_size;

	k_mem_dealloc(currentTCB->stack_high - currentTCB->stack_size);

	triggerPendSV();
}

void setCurrentTid(task_t tid){
    kernel_task.current_tid = tid;
}


void null_task() {
	while(1){
		__WFI();
	}
}

void osSleep(int timeInMs){
	kernel_task.tcb_array[kernel_task.current_tid-1].state = SLEEPING;
	kernel_task.tcb_array[kernel_task.current_tid-1].timeslice_length = timeInMs;
	osYield();
}

void osPeriodYield(){
	kernel_task.tcb_array[kernel_task.current_tid-1].state = SLEEPING;
	osYield();
}

int osSetDeadline(int deadline, task_t TID){
	//NEED TO BLOCK (TURN OFF INTERRUPTS)
	__disable_irq();
    int yielded = 0;
	if(kernel_task.current_tid == TID || deadline <= 0){ // CANNOT SET ITS OWN DEADLINE
		return RTX_ERR;
        __enable_irq();
	}
    if (kernel_task.tcb_array[TID-1].tid == TID_NULL || kernel_task.tcb_array[TID-1].state != READY){
        return RTX_ERR;
        __enable_irq();
    }
	kernel_task.tcb_array[TID-1].deadline = deadline;
	kernel_task.tcb_array[TID-1].timeslice_length = deadline;

	if(kernel_task.current_tid > 0){
		if(deadline < kernel_task.tcb_array[kernel_task.current_tid-1].deadline){
            yielded = 1;
            __enable_irq();
			osYield();
		}
	} else {
        return RTX_ERR;
        __enable_irq();
    }
    if(!yielded) {
        __enable_irq();
    }

	return RTX_OK;
}

int osCreateDeadlineTask(int deadline, TCB* task){
	__disable_irq();
	if (task == NULL || kernel_task.task_count >= MAX_TASKS || kernel_task.total_stack_size < task->stack_size
		|| task->stack_size >= MAX_STACK_SIZE){
			return RTX_ERR;
		}

	if (deadline <= 0 || task->stack_size < STACK_SIZE){
		return RTX_ERR;
	}

	// Assign TID to new task
	int tid = -1;
	for (int i=0; i<MAX_TASKS-1; i++){
		if (kernel_task.tcb_array[i].state == DORMANT){
			tid = i+1; // TID will be [1,15] range
			break;
		}
	}

	if (tid == -1){ // If TID is not assigned
		return RTX_ERR;
	}

	uint32_t *stackptr1 = (U32*)k_mem_alloc(task->stack_size);
	if(stackptr1 == NULL){return RTX_ERR;} // CHECK IF MEM ALLOC IS SUCCESSFUL
	/////////////////////I AM NOT SURE IF WE ARE CHECKING IF ENOUGH MEM IS AVAILABLE

	TCB* new_task = &kernel_task.tcb_array[tid-1];
	*new_task = *task;
	new_task->tid = tid;
	new_task->state = READY; // set the state to be ready

	// Stack setup
	new_task->stack_size = task->stack_size;
	//uint32_t *stackptr1 = (uint32_t)MSP_INIT_VAL - MAIN_STACK_SIZE - ((tid-1)*THREAD_STACK_SIZE);

	switch_ownership(stackptr1, kernel_task.current_tid, new_task->tid);
	stackptr1 += (new_task->stack_size/4);
	new_task->stack_high = (uint32_t)stackptr1; //Set stack address to end of block (because stack is from high address to low address)
	*(--stackptr1) = 1 << 24;
	*(--stackptr1) = (uint32_t)new_task->ptask;
	for (int i=0; i<14; i++){
		*(--stackptr1) = 0xA;
	}
	new_task->ptask_curr = NULL;
	//new_task->task_allocated_list = NULL;
	new_task->timeslice_length = deadline;
	new_task->deadline = deadline;
	kernel_task.total_stack_size -= new_task->stack_size;
	kernel_task.task_count++; // Update counter of tasks
	*task = *new_task;
	queue_push(new_task);

	//Must context switch when this new deadline is less than current
	if(kernel_task.current_tid > 0) {
		if(new_task->deadline < kernel_task.tcb_array[kernel_task.current_tid - 1].timeslice_length){
			osYield();
		}
	}
	__enable_irq();
	return RTX_OK;
}

