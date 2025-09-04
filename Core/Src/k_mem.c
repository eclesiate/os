#include "k_mem.h"
#include "common.h"


mem_block* head = (mem_block*)((char*)&_img_end +SIZE_OFFSET);
int initialized = 0;

int k_mem_init(){
	if(initialized){
		return RTX_ERR;
	}
    head->start_address = (char*)&_img_end +SIZE_OFFSET+METADATA_SIZE;
    head->end_address = (char*)&_estack - (char*)&_Min_Stack_Size;
    head->length = (uint32_t)head->end_address - (uint32_t)head->start_address + 1;
    head->tid = TID_NULL;
    head->allocated = FREE;
    head->next = NULL;
    head->previous = NULL;
    kernel_task.free_list = head;
    initialized = 1;	
    return RTX_OK;
}

void* k_mem_alloc(size_t size){
	/*
	 * Memory allocation function using first-fit allocation algorithm and 4-byte aligned request sizes
	 * BASIC CODE STRUCTURE DONE
	 * BYTE ALIGNMENT DONE
	 * Edge cases:
	 * - free list is empty
	 * - free list has only one element (head)
	 * - requested size is exactly the size of the free list head (when list length is 1 and otherwise)
	 */
	mem_block* curr_block = kernel_task.free_list;
	uint32_t* allocated_block = NULL;

	// k_mem_init not called yet, invalid req size, or free_list is empty
	if (!initialized || size <= 0 || !curr_block) {
		return NULL;
	}

	// RESERVING MEMORY SIZE IN 4-BYTE ALIGNED BLOCKS i.e.
	// if requesting for 7 bytes then look for a block at least 8 bytes
	if (size%4 != 0) {
		size = 4 * ((size/4) + 1);
	}

	// iterate over free list until the first block with adequate length is found.
	// use do-while loop for edge case of first alloc() call when only one node in list.
	while(curr_block != NULL){
		if(curr_block->length >= size) {
			// We can only split the current block for allocation if the size is not equal to the block length
			// AND the remaining balance size is greater than or equal to 32B, since free list blocks need to
			// have at least a TOTAL length of at least 28B for metadata PLUS a usable length of 4B.
			uint32_t balance_size = curr_block->length - size;
			if ( curr_block->length != size && (balance_size >= 32) ) {
				mem_block* balance = (mem_block*)((char*)curr_block->start_address + size);
				balance->start_address = ((char*)balance + METADATA_SIZE);
				balance->length = curr_block->length - size - METADATA_SIZE;
				balance->end_address = curr_block->end_address;
				balance->tid = TID_NULL;
				balance->allocated = FREE;
				balance->next = curr_block->next;
				balance->previous = curr_block->previous;

				// since doubly-linked list, only set the previous->next when free list length > 1
				if (curr_block->previous) {
				    curr_block->previous->next = balance;
				} else {
				    // curr_block was the head of the free list
				    kernel_task.free_list = balance;
				}
				if (curr_block->next) {
				    curr_block->next->previous = balance;
				}

				// Edit node attributes of the allocated/current block
				curr_block->length = size;
				// start_address remains the same
				curr_block->end_address = ((char*)curr_block->start_address + size - 1);

			// if the curr block length is equal to requested size, update prev and next in free_list
			} else {
				if (curr_block->next && curr_block->previous) { // In between nodes
					curr_block->next->previous = curr_block->previous;
					curr_block->previous->next = curr_block->next;
				} else if (!curr_block->previous && curr_block->next){ // HEAD
					kernel_task.free_list = curr_block->next;
					curr_block->next->previous = NULL;
				} else if (!curr_block->next && curr_block->previous) { // TAIL
					curr_block->previous->next = NULL;
				} else { // only one node in list
					kernel_task.free_list = NULL;
				}
			}

			curr_block->allocated = ALLOCATED;

			mem_block **list_ptr = NULL;

			if (kernel_task.running_task == 1) {
			    curr_block->tid = kernel_task.current_tid;
			    list_ptr = &kernel_task.tcb_array[kernel_task.current_tid-1].task_allocated_list;
			} else {
			    curr_block->tid = 0;
			    list_ptr = &kernel_task.kernel_allocated_list;
			}

			if (*list_ptr == NULL) {
			    curr_block->next = NULL;
			    curr_block->previous = NULL;
			} else {
			    curr_block->next = *list_ptr;
			    curr_block->previous = NULL;
			    (*list_ptr)->previous = curr_block;
			}

			*list_ptr = curr_block;

			allocated_block = curr_block->start_address; // return usable memory address
			break;
		}
		curr_block = curr_block->next;
	}

	return allocated_block; // either NULL if never allocated or some address
}

int k_mem_dealloc(void* ptr){
	if(ptr == NULL){
		return RTX_OK;
	}

	//Take it out of allocated list and verify (Need to look for it and check that it is in right ptr)
	int current_tid = kernel_task.current_tid;
	int task_running =  kernel_task.running_task;
	//Check if tid is NULL
	mem_block* curr_block;
	mem_block* prev_block;
	if(task_running == 1){
		TCB current_TCB = kernel_task.tcb_array[current_tid-1];
		curr_block = current_TCB.task_allocated_list;
		prev_block = NULL;
	}else{
		curr_block = kernel_task.kernel_allocated_list;
		prev_block = NULL;
	}
	//Check if list is empty
	if(curr_block == NULL){
		return RTX_ERR;
	}
	int found = 0;
	while(curr_block != NULL){
		if(curr_block->start_address == ptr){
			found = 1;
			break;
		}
		prev_block = curr_block;
		curr_block = curr_block->next;

	}
	//CHECK IF PTR IS VALID
	if(!found){
		return RTX_ERR;
	}
	//Consider edge cases (if at the end of the list)
	//Remove node
	if (prev_block == NULL) {
        // Removing the head of the list
        if (task_running == 1) {
            kernel_task.tcb_array[current_tid - 1].task_allocated_list = curr_block->next;
        } else {
            kernel_task.kernel_allocated_list = curr_block->next;
        }
    } else {
        // Not the head, so just stitch the previous pointer
        prev_block->next = curr_block->next;
    }
    if (curr_block->next != NULL) {
        curr_block->next->previous = prev_block;
    }
    curr_block->next = NULL;
    curr_block->previous = NULL;



	//Look through free list and place it there
	mem_block* meta_data = curr_block;
//	if(meta_data->allocated != ALLOCATED){
//		return RTX_ERR;
//	}
    if (kernel_task.free_list == NULL) {
        // The free list is empty
        kernel_task.free_list = meta_data;
        meta_data->next = NULL;
        meta_data->previous = NULL;
    } else {
        // Insert in sorted order
        curr_block = kernel_task.free_list;
        prev_block = NULL;
        while (curr_block != NULL && curr_block->start_address < meta_data->start_address) {
            prev_block = curr_block;
            curr_block = curr_block->next;
        }
        // Now we want to insert between prev_block and curr_block
        if (prev_block == NULL) {
            // Insert at head
            meta_data->next = kernel_task.free_list;
            kernel_task.free_list->previous = meta_data;
            kernel_task.free_list = meta_data;
            meta_data->previous = NULL;
        } else {
            // Insert after prev_block
            prev_block->next = meta_data;
            meta_data->previous = prev_block;
            meta_data->next = curr_block;
            if (curr_block != NULL) {
                curr_block->previous = meta_data;
            }
        }
    }



	//Run colensence
    coalescence(meta_data);
	//Update metadata
    meta_data->allocated = FREE;
    meta_data->tid = 0;
    return RTX_OK;

}

int k_mem_count_extfrag(size_t size){
    if (!initialized){
        return RTX_ERR;
    }
    mem_block* current = kernel_task.free_list;
    int count = 0;
    while (current != NULL){
        if (current->length < size){
            count++;
        }
        current = current->next;
    }
    return count;
}

void coalescence(mem_block* block){
    if (block == NULL){
        return;
    }
    // Compare current with previous
    if (block->previous && ((char*)block->previous->end_address + 1) == (char*)block){
		mem_block* temp = block->previous;
    	temp->length += block->length + METADATA_SIZE;
		temp->end_address = block->end_address;
        temp->next = block->next;
		if (block->next) {
			block->next->previous = temp;
		}
		block = temp;
	}
    // Compare current with next
    if (block->next && ((char*) block->end_address + 1) == (char*) block->next){
        mem_block *temp = block->next;
        block->length += temp->length + METADATA_SIZE;
        block->end_address = temp->end_address;
        block->next = temp->next;
		if (temp->next) { // if temp->next is NOT tail
			temp->next->previous = block;
		}
    }
    return;
}

void switch_ownership(uint32_t* start_address, uint32_t old_tid, uint32_t new_tid){
	mem_block* block_metadata = (mem_block*)((char*)start_address - (char*)METADATA_SIZE);
	block_metadata->tid = new_tid;

	mem_block* curr_block;
	if(old_tid == 0){
		curr_block = kernel_task.kernel_allocated_list;
		kernel_task.kernel_allocated_list = curr_block->next;
	}else {
		TCB* old_TCB = &(kernel_task.tcb_array[old_tid-1]);
		curr_block = old_TCB->task_allocated_list;
		old_TCB->task_allocated_list = curr_block->next;
	}
	curr_block->next->previous = NULL;
	curr_block->next = NULL;


	TCB* new_TCB = &(kernel_task.tcb_array[new_tid-1]);
	new_TCB->task_allocated_list = curr_block;
}

