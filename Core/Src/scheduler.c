#include "common.h"
#include <stdio.h>
#include <stdint.h>
#include "main.h"
#include "kernel.h"

// scheduler_t scheduler_instance = {.back=0, .front=0, .size=0};
// scheduler_t* scheduler = &scheduler_instance;

scheduler_pq_t scheduler_instance = {.size=0};
scheduler_pq_t* scheduler = &scheduler_instance;

TCB* currentTCB;

TCB* get_currentTCB(){
	return currentTCB;
}

void set_currentTCB(TCB* task){
	currentTCB = task;
}

int queue_init() {
	for(int i=0; i<MAX_TASKS; i++){
        scheduler->queue[i] = NULL;
    }
    return RTX_OK;
}

// int queue_push(TCB* task) {
//     if (task == NULL || scheduler->size >= MAX_TASKS) {
//         return RTX_ERR;
//     }
//     scheduler->queue[scheduler->back] = task;
//     scheduler->back = (scheduler->back + 1) % MAX_TASKS;
//     scheduler->size++;
//     return RTX_OK;
// }

// TCB* queue_pop() {
//     if (scheduler->size == 0) {
//         return NULL;
//     }
//     TCB* task = scheduler->queue[scheduler->front];
//     scheduler->front = (scheduler->front + 1) % MAX_TASKS;
//     scheduler->size--;
//     return task;
// }

// TCB* peek(){
//     if (scheduler->size == 0){
//         return NULL;
//     }
//     return scheduler->queue[scheduler->front];
// }

void swap(TCB** task1, TCB** task2){
    TCB* temp_tcb = *task1;
    *task1 = *task2;
    *task2 = temp_tcb;
}

void heapify_up(int index){
    if(index != 0) {
        if (scheduler->queue[(index-1)/2]->timeslice_length > scheduler->queue[index]->timeslice_length){
            swap(&scheduler->queue[(index-1)/2], &scheduler->queue[index]);
            heapify_up((index-1)/2);
        } else if(scheduler->queue[(index-1)/2]->timeslice_length == scheduler->queue[index]->timeslice_length){
        	if(scheduler->queue[(index-1)/2]->tid > scheduler->queue[index]->tid){
                swap(&scheduler->queue[(index-1)/2], &scheduler->queue[index]);
                heapify_up((index-1)/2);
            }
        }
    }
}

int queue_push(TCB* task){
    if (task == NULL || scheduler->size >= MAX_TASKS) {
        return RTX_ERR;
    }

    scheduler->queue[scheduler->size++] = task;
    heapify_up(scheduler->size-1);
}

void heapify_down(int index){
    int smallest = index;
    int left = 2*index + 1;
    int right = 2*index + 2;

    if(left < scheduler->size){
        if(scheduler->queue[left]->timeslice_length < scheduler->queue[smallest]->timeslice_length){
            smallest = left;
        } else if(scheduler->queue[left]->timeslice_length == scheduler->queue[smallest]->timeslice_length){
            if(scheduler->queue[left]->tid < scheduler->queue[smallest]->tid){
                smallest = left;
            }
        }
    }

    if(right < scheduler->size){
        if(scheduler->queue[right]->timeslice_length < scheduler->queue[smallest]->timeslice_length){
            smallest = right;
        }  else if(scheduler->queue[right]->timeslice_length == scheduler->queue[smallest]->timeslice_length){
            if(scheduler->queue[right]->tid < scheduler->queue[smallest]->tid){
                smallest = right;
            }
        }
    }

    if(smallest != index){
        swap(&scheduler->queue[index], &scheduler->queue[smallest]);
        heapify_down(smallest);
    }
}

TCB* queue_pop() {
    if (scheduler->size == 0) {
        return NULL;
    }
    TCB* task = scheduler->queue[0];
    scheduler->queue[0] = scheduler->queue[--scheduler->size];
    heapify_down(0);
    return task;
}

TCB* peek(){
    if (scheduler->size == 0){
        return NULL;
    }
    return scheduler->queue[0];
}

int scheduler_add_tasks(kernel_task_t *kernel_task){
    queue_init();
    currentTCB = &(kernel_task->tcb_array[0]);
    return RTX_OK;
}


void context_switch() {
    if (scheduler->size == 0) {
        return SCH_EMPTY;
    }
    TCB* current_task;
    current_task = queue_pop();


    if(!(current_task->state == SLEEPING || current_task->state == DORMANT) && current_task->tid != TID_NULL){
    	current_task->state = READY;
    	current_task->timeslice_length = current_task->deadline;
		queue_push(current_task);
    }

    if(scheduler->size == 0){
    	queue_push(&null_tcb);
    }

    currentTCB = peek();
    //CONSIDER CASE WHERE ROOT HAS ALREADY PASSED ITS DEADLINE (DEADLINE MISSED)
    //printf("currenttid: %d\r\n", currentTCB->tid);
    while(currentTCB->timeslice_length <= 0){
    	currentTCB = queue_pop();
    	currentTCB->timeslice_length = currentTCB->deadline;
    	queue_push(currentTCB);
    	currentTCB = peek();
    }
    currentTCB->state = RUNNING;
    setCurrentTid(currentTCB->tid);
       if (currentTCB->ptask_curr == NULL) {
           uint32_t *stack = (uint32_t*) currentTCB->stack_high;
            // Drake stack setup
           *(--stack) = 0x01000000;
           *(--stack) = (uint32_t) currentTCB->ptask;
           *(--stack) = 0xFFFFFFFD;
           for (int i=0; i<5; i++){
                *(--stack) = 0;
           }
           for (int i = 0; i < 8; i++) {
               *(--stack) = 0xAAAAAAAA; 
           }
           currentTCB->ptask_curr = stack;
       }
}



