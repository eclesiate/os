/*
 * k_mem.h
 *
 *  Created on: Jan 5, 2024
 *      Author: nexususer
 *
 *      NOTE: any C functions you write must go into a corresponding c file that you create in the Core->Src folder
 */

#ifndef INC_K_MEM_H_
#define INC_K_MEM_H_

#include <stdio.h>
#include <stdint.h>


extern uint32_t _img_end;
extern uint32_t _Min_Stack_Size;
extern uint32_t _estack;

int k_mem_init();
void* k_mem_alloc(size_t size);
int k_mem_dealloc(void* ptr);
int k_mem_count_extfrag(size_t size);

void switch_ownership(uint32_t* start_address, uint32_t old_tid, uint32_t new_tid);

#define RAM_START_SIZE 0x2000000
#define SIZE_OFFSET 0x200

#define FREE 0
#define ALLOCATED 1

#define METADATA_SIZE 28

//DONT ADD/REMOVE STRUCT VARIABLES WITHOUT CHANGING METADATA_SIZE ^
typedef struct mem_block{
    struct mem_block* next;
    struct mem_block* previous;
    int allocated; // 0 = free, 1 = allocated
    uint32_t length; // Length of block
    uint32_t *start_address;
    uint32_t *end_address;
    int tid; // ID to the task
} mem_block;

void coalescence(mem_block* block);

#endif /* INC_K_MEM_H_ */
