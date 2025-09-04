  .syntax unified
  .cpu cortex-m4
  .fpu softvfp
  .thumb
  .thumb_func

.global SVC_Handler
.global stackptr
.global currentTCB
.global next_stackptr
.global thread_handler1
.global PendSV_Handler
.type PendSV_Handler, %function

SVC_Handler:
    TST lr, #4
    ITE EQ
    MRSEQ r0, MSP
    MRSNE r0, PSP
    BLX SVC_Handler_Main 

thread_handler1:
    MRS r0, PSP
    LDMIA r0!, {r4-r11}
    MSR PSP, r0
    MOV LR, #0xFFFFFFFD
    BX LR


PendSV_Handler:
  //Disbale intterupts
  //CPSID   I

  //Save current conext to stack
  MRS R0, PSP
  ISB
  //LDMIA R0!, {R1-R8}
  //SUB R0, R0, #28
  LDR R3, =currentTCB
  LDR R2, [R3]
  STMDB R0!, {r4-r11} 
  STR R0, [R2]
  STMDB sp!, {R3, R14}
  //MSR PSP, R0
  MOV R0, #0
  msr basepri, r0

  BL context_switch


  MOV R0, #0
  MSR basepri, R0

  //Pop next context to regs
  LDMIA sp!, {R3, R14}
  LDR R1, [R3]
  LDR R0, [R1]
  LDMIA R0!, {r4-r11} 
  MSR PSP, R0 

  //Check PC in stack that will be popped
  //LDMIA R0!, {R1-R8}

  //Enable Interrupts and branch out
  //CPSIE   I
  ISB
  MOV R14, #0xFFFFFFFD
  BX R14


