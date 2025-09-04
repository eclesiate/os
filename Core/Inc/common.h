/*
 * common.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: If you feel that there are common
 *      C functions corresponding to this
 *      header, then any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_COMMON_H_
#define INC_COMMON_H_

#include "k_mem.h"

#include <stdint.h>
#include "stm32f4xx.h"

#define TID_NULL 0 //predefined Task ID for the NULL task
#define MAX_TASKS 16 //maximum number of tasks in the system
#define STACK_SIZE 0x200 //min. size of each task’s stack
#define DORMANT 0 //state of terminated task
#define READY 1 //state of task that can be scheduled but is not running
#define RUNNING 2 //state of running task
#define SLEEPING 3  

// For kernel_task_t initialize
#define UNINITIALIZED 0
#define INITIALIZED 1

// For kernel_task_t running_task
#define TASK_NOT_RUNNING -1
#define TASK_RUNNING 1

#define MAX_STACK_SIZE 0x4000
#define MAIN_STACK_SIZE 0x400
#define THREAD_STACK_SIZE 0x400
#define MSP_INIT_VAL *(uint32_t**)0x0 // 0x20018000

#define RTX_ERR 0
#define RTX_OK 1



//Pendsv
#define SCB_SHPR3  (*((volatile uint32_t*)0xE000ED20)) // System Handler Priority Register 3
#define PENDSV_PRIORITY 0xFF  // Lowest priority
#define SCB_ICSR   (*((volatile uint32_t*)0xE000ED04)) // System Control Block ICSR

typedef unsigned int U32;
typedef unsigned short U16;
typedef char U8;
typedef unsigned int task_t;

typedef struct task_control_block{
	volatile uint32_t* ptask_curr; //current address
	void (*ptask)(void* args); //entry address
	U32 stack_high; //starting address of stack (high address)
	task_t tid; //task ID
	U8 state; //task's state
	U16 stack_size; //stack size. Must be a multiple of 8
	mem_block* task_allocated_list;
	U32 timeslice_length; // in ms (time to deadline)
	U32 deadline; // in ms
	
	//your own fields at the end
} TCB;

typedef struct kernel_task {
	TCB tcb_array[MAX_TASKS];
	int running_task; // -1 if no task is running, set 1 to start
	int initialize; // 0 if not initialized, 1 if initialized
	unsigned int task_count;
	int current_tid;
	uint32_t total_stack_size;
	mem_block* free_list;
	mem_block* kernel_allocated_list;
} kernel_task_t;

extern kernel_task_t kernel_task;


void print_continuously(void);
void setupStack(void);
void thread_handler();

//Scheduler
#define SCH_EMPTY 0
typedef struct scheduler {
    int size;
    int front;
    int back;
    TCB* queue[MAX_TASKS];
} scheduler_t;

//priority queue scheduler for EDF scheduler
typedef struct scheduler_pq {
    int size;
    TCB* queue[MAX_TASKS];
} scheduler_pq_t;

extern scheduler_pq_t* scheduler;

int queue_init();
void swap(TCB** task1, TCB** task2);
void heapify_up(int index);
int queue_push(TCB* task);
void heapify_down(int index);
TCB* queue_pop();
TCB* peek();
int scheduler_add_tasks(kernel_task_t* kernel_task);
void context_switch();
void SVC_Handler_Main(unsigned int *svc_args);
void setCurrentTid(task_t tid);

//Lab_3
#define TIMESLICE_LENGTH 5
#define DEFAULT_DEADLINE 5

extern volatile uint8_t osKernelStarted;

#endif /* INC_COMMON_H_ */


