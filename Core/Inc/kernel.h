#ifndef KERNEL_H
#define KERNEL_H

#include "common.h"

extern uint32_t* stackptr;

void osKernelInit(void);
int osCreateTask(TCB* task);
int osKernelStart(void);
void osYield(void);
int osTaskInfo(task_t TID, TCB* task_copy);
task_t osGetTID (void);
int osTaskExit(void);

void null_task();

void osSleep(int timeInMs);
void osPeriodYield();
int osSetDeadline(int deadline, task_t TID);
int osCreateDeadlineTask(int deadline, TCB* task);


#define TID_NULL 0

extern uint32_t* null_stack;

extern TCB null_tcb;

#endif
