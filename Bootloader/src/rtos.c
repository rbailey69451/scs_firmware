/**********************************************************************************
 *
 * Edited by R. Bailey
 * 3/21/19
 * 3/29/19	removed test code and vestigial remains of example code
 *
 *
**********************************************************************************/


/* Kernel includes. */
#include "../../Shared/ConfigSettings.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "UdsFlashProgramming.h"

/* SDK includes. */
#include "interrupt_manager.h"
#include "clock_manager.h"
#include "clockMan1.h"
#include "pin_mux.h"
#include "pwrMan1.h"
#include "BoardDefines.h"
#include "CAN1.h"
#include "CAN2.h"
#include "ADC.h"
#include "CANMapping.h"
#include "flexcan_driver.h"
#include "ECP_UDS.h"
#include "pFlashStorage.h"
#include "BootManager.h"
#include "securityAccess.h"
#include "FlashAccess.h"
#include "bootloaderSeedKey.h"

#include "SEGGER_SYSVIEW.h"
#include "SEGGER_RTT.h"

/***  ADDED TEST CODE ****/
void TestTask_main(void * argument);
/*** End  ADDED TEST CODE ****/


/* The number of items the queue can hold.  This is 1 as the receive task
will remove items as they are added, meaning the send task should always find
the queue empty. */
#define mainQUEUE_LENGTH					( 20 )

/*
 * Global variables - task handles
 */

TaskHandle_t	can1_send = NULL;
TaskHandle_t	can1_rec = NULL;
TaskHandle_t	can2_send = NULL;
TaskHandle_t	can2_rec = NULL;
TaskHandle_t	UdsFlashProgram = NULL;
TaskHandle_t	ECP_UDS1 = NULL;

uint8_t sleep_flag;

/**********************************************************************************************
 	 	 	 	 	 	 	 	 NXP Hardware set up

***********************************************************************************************/
static void prvSetupHardware( void );

/*-----------------------------------------------------------*/

/* The queue used by both tasks. */

static QueueHandle_t xQueue1 = NULL;
SemaphoreHandle_t xAdcMutex = NULL;

/*-----------------------------------------------------------*/
/**********************************************************************************************
 	 	 	 	 	 	 	 	 Queue Set up /Chris Nee 2/1/19

 	 	 	 	 	 	 	 This needs some work but this structures the queue

***********************************************************************************************/

void rtos_start( void )
{
	int ret;
	/******************************************************
	 *     Initialization required for BootManager        *
	 ******************************************************/

	/* Configure the NVIC, LED outputs and button inputs. */
	prvSetupHardware();
	// setup segger rtt here so we can have debug output & tracing early on
	SEGGER_SYSVIEW_Conf();
	SEGGER_RTT_Init();
	/* Initialize the Flash hardware settings */
	FlashAccess_Init();
	/* Initialize access to logical block info */
    pFlashStorage_init();
	/* Initialize the Settings from the EEPROM */
	ret = ConfigSettings_init();
	if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
		}
	}

	/******************************************************
	 *                   Run BootManager                  *
	 ******************************************************/
	BootManager_main();

	/******************************************************
	 *     Initialization required for FlashLoader        *
	 ******************************************************/
    CAN1_Init();
    CAN2_Init();
    ADC_init();
    initVEPS();
    securityAccess_Init(); //Requires ConfigSettings
    BootloaderSeedKey_Init();
    isotpInit();

	sleep_flag=AWAKE;
    /* set up power mode initialization */
    POWER_SYS_Init(&powerConfigsArr, POWER_MANAGER_CONFIG_CNT, &powerStaticCallbacksConfigsArr, POWER_MANAGER_CALLBACK_CNT);

    /******************************************************
	 *                   Initialize Tasks                 *
	 ******************************************************/
    //TODO: Confirm this is correct
    //From the FlashLoader we will not be sending status messages, we want to keep
    //the CAN line as clean as possible.
	//xTaskCreate(CAN1_SendStatus, "CAN1_SendStatus", 256, NULL, 2, &can1_send);
    xAdcMutex = xSemaphoreCreateMutex();
	xTaskCreate(UdsFlashProgramming_main, "Flash programming Main Task", 256, NULL, 3, &UdsFlashProgram);
	xTaskCreate(CAN1_RecieveMessage, "CAN1 receive Task", 256, ( void * ) xQueue1, 1, &can1_rec);
	xTaskCreate(CAN2_RecieveMessage, "CAN2 receive Task", 256, NULL, 1, &can2_rec);
	xTaskCreate(IMI_UDS, "ECP UDS task", 256, NULL, 2, &ECP_UDS1);

    /******************************************************
	 *              Start Freertos & Tasks                *
	 ******************************************************/
	vTaskStartScheduler();

	/* If all is well, the scheduler will now be running, and the following line
	will never be reached.  If the following line does execute, then there was
	insufficient FreeRTOS heap memory available for the idle and/or timer tasks
	to be created.  See the memory management section on the FreeRTOS web site
	for more details. */
	for( ;; );
}
/*-----------------------------------------------------------*/




static void prvSetupHardware( void )
{

    /* Initialize and configure clocks
     *  -   Setup system clocks, dividers
     *  -   see clock manager component for more details
     */
    CLOCK_SYS_Init(g_clockManConfigsArr, CLOCK_MANAGER_CONFIG_CNT,
                   g_clockManCallbacksArr, CLOCK_MANAGER_CALLBACK_CNT);
    CLOCK_SYS_UpdateConfiguration(0U, CLOCK_MANAGER_POLICY_FORCIBLE);

    //boardSetup();
    /* Initialize pins
     *  -   Init FlexCAN, LPSPI and GPIO pins
     *  -   See PinSettings component for more info
     */
    PINS_DRV_Init(NUM_OF_CONFIGURED_PINS, g_pin_mux_InitConfigArr);



}
/*-----------------------------------------------------------*/

void vApplicationMallocFailedHook( void )
{
	/* Called if a call to pvPortMalloc() fails because there is insufficient
	free memory available in the FreeRTOS heap.  pvPortMalloc() is called
	internally by FreeRTOS API functions that create tasks, queues, software
	timers, and semaphores.  The size of the FreeRTOS heap is set by the
	configTOTAL_HEAP_SIZE configuration constant in FreeRTOSConfig.h. */
	taskDISABLE_INTERRUPTS();
	for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationStackOverflowHook( TaskHandle_t pxTask, char *pcTaskName )
{
	( void ) pcTaskName;
	( void ) pxTask;

	/* Run time stack overflow checking is performed if
	configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2.  This hook
	function is called if a stack overflow is detected. */
	taskDISABLE_INTERRUPTS();
	for( ;; );
}
/*-----------------------------------------------------------*/

void vApplicationIdleHook( void )
{
    volatile size_t xFreeHeapSpace;

	/* This function is called on each cycle of the idle task.  In this case it
	does nothing useful, other than report the amount of FreeRTOS heap that
	remains unallocated. */
	xFreeHeapSpace = xPortGetFreeHeapSize();

	if( xFreeHeapSpace > 100 )
	{
		/* By now, the kernel has allocated everything it is going to, so
		if there is a lot of heap remaining unallocated then
		the value of configTOTAL_HEAP_SIZE in FreeRTOSConfig.h can be
		reduced accordingly. */
	}

}
/*-----------------------------------------------------------*/

/* The Blinky build configuration does not include run time stats gathering,
however, the Full and Blinky build configurations share a FreeRTOSConfig.h
file.  Therefore, dummy run time stats functions need to be defined to keep the
linker happy. */
void vMainConfigureTimerForRunTimeStats( void ) {}
unsigned long ulMainGetRunTimeCounterValue( void ) { return 0UL; }

/* A tick hook is used by the "Full" build configuration.  The Full and blinky
build configurations share a FreeRTOSConfig.h header file, so this simple build
configuration also has to define a tick hook - even though it does not actually
use it for anything. */
void vApplicationTickHook( void ) {}

/*-----------------------------------------------------------*/
