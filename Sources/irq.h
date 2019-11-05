//Header file for default IRQ's that aren't defined by a driver
//This is used to catch when there are issues.
//Levi Danzer
//2019-1-12


#ifndef IRQ_H
#define IRQ_H


#include <stdint.h>
#include "s32_core_CM4.h"

//this sets the size of the crash register
#define CRASH_SIZE 128

void add_to_crash_array(uint32_t data_to_save);
void reset_crash_data();
void copy_crash_data(void *buffer);
void crash_func(void);




#endif
