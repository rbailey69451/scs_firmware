//Header file for default IRQ's that aren't defined by a driver
//This is used to catch when there are issues.
//Levi Danzer
//2019-1-12


#include "irq.h"

// sticking this array in its own section of ram that doesn't get zeroed on startup
//__attribute__ ((section(".assertion")))
 uint32_t reboot_cause;
//__attribute__ ((section(".assertion")))
 uint32_t crash_array[CRASH_SIZE];
//__attribute__ ((section(".assertion")))
 uint32_t crash_count;


//This is a function used to out put data for the fault handlers mainly used for now
void crash_func(void)
{
	DISABLE_INTERRUPTS();

		//cortex M4 "ICSR" Interrupt Control and State Register
		add_to_crash_array(*((uint32_t*)0xE000ED04));
		//coretex m4 "SHCRS" System Handler Control and State Register
		add_to_crash_array(*((uint32_t*)0xE000ED24));
		//Fault status register CFSR contains MMSR BFSR and UFSR
		add_to_crash_array(*((uint32_t*)0xE000ED28));
		//Hard fault stauts reg HFSR
		add_to_crash_array(*((uint32_t*)0xE000ED2C));
		//mem faultregister MMAR
		add_to_crash_array(*((uint32_t*)0xE000ED34));
		//busfault register
		add_to_crash_array(*((uint32_t*)0xE000ED38));

		//pull the stack pointer, and any none stacked regs into C variables
			volatile uint32_t stackpointer = 0;
			volatile uint32_t r7_value = 0;
			__asm volatile
			(
				"mov %[stack], SP		\n\t"
				"mov %[rseven], r7		\n\t"
					: [stack] "=r" (stackpointer),
					  [rseven] "=r" (r7_value)
			);
			//send the stack pointer
			add_to_crash_array(stackpointer);
			//send registers not stacked
			add_to_crash_array(r7_value);


}

//*****************************************************************************
// Default exception handlers. Override the ones here by defining your own
// handler routines in your application code.
//*****************************************************************************

void NMI_Handler(void)
{
	add_to_crash_array(0xBEEF0001);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}

void HardFault_Handler(void)
{
	add_to_crash_array(0xBEEF0002);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}

void MemManage_Handler(void)
{
	add_to_crash_array(0xBEEF0003);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}

void BusFault_Handler(void)
{
	add_to_crash_array(0xBEEF0004);
	crash_func();
    while(1)
    {
    }
}

void UsageFault_Handler(void)
{
	add_to_crash_array(0xBEEF0005);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}
/*
void SVC_Handler(void)
{
	add_to_crash_array(0xBEEF0006);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}
*/

void DebugMon_Handler(void)
{
	add_to_crash_array(0xBEEF0007);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}

/*
void PendSV_Handler(void)
{
	add_to_crash_array(0xBEEF0008);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}
*/

/*
void SysTick_Handler(void)
{
	add_to_crash_array(0xBEEF0009);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}
*/

//*****************************************************************************
//
// Processor ends up here if an unexpected interrupt occurs or a specific
// handler is not present in the application code.
//
//*****************************************************************************
//__attribute__ ((section(".after_vectors")))
void DefaultISR(void)
{
	add_to_crash_array(0xBEEF000A);
	crash_func();
    while(1)
    {
    	volatile int i =0;
    	    	i++;
    	    	i++;
    }
}





//
// blocking serial data output for debug purposes
// basically unidirectional spi
// PB4.12 data
// PB4.13 clock
//


void add_to_crash_array(uint32_t data_to_save)
{
	crash_array[crash_count] = data_to_save;
	crash_count++;
	if (crash_count == CRASH_SIZE)
	{
		crash_count = 0;
	}
}
void reset_crash_data()
{
	reboot_cause = 0;
	for (uint16_t i = 0; i< CRASH_SIZE; i++)
	{
		crash_array[i] = 0;
	}
	crash_count = 0;
}
void copy_crash_data(void *buffer)
{
	__builtin_memcpy((uint32_t*) buffer, (uint32_t*)crash_array, CRASH_SIZE );

}
uint32_t get_reboot_cause()
{
	//SI32_RSTSRC_A_RESETFLAG_Struct
	return *((volatile uint32_t*)0x4002C010);
}



