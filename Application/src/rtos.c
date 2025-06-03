/**********************************************************************************
 *
 * Edited by R. Bailey
 * 3/21/19
 * 3/29/19	removed test code and vestigial remains of example code
 *
 *
**********************************************************************************/


/* Kernel includes. */
#include "../../Shared/control.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"

/* SDK includes. */
#include "interrupt_manager.h"
#include "clock_manager.h"
#include "clockMan1.h"
#include "pin_mux.h"
#include "pwrMan1.h"
#include "pwm_pal1.h"

//Specific to the ECP project

#include "BoardDefines.h"
#include "CAN1.h"
#include "ADC.h"
#include "CANMapping.h"
#include "flexcan_driver.h"
#include "Valves.h"
#include "CAN2.h"
#include "pwm_pal.h"
#include "ECP_UDS.h"
#include "IMI_NM.h"
#include "ConfigSettings.h"
#include "FlashAccess.h"
#include "pFlashStorage.h"
#include "securityAccess.h"
//#include "UDS_DTC.h"
#include "flexcan_hw_access.h"
#include "height.h"
#include "pwm_input.h"
#include "control.h"

#include "SEGGER_SYSVIEW.h"
#include "SEGGER_RTT.h"

#include "J1939_DTC.h"


// The number of items the queue can hold.
#define mainQUEUE_LENGTH					( 20 )


/*
 * Global variables - task handles
 */

TaskHandle_t	can1_send = NULL;
TaskHandle_t	can1_rec = NULL;
TaskHandle_t	can2_rec = NULL;
TaskHandle_t	convert_acd = NULL;
TaskHandle_t	valve_tran = NULL;

TaskHandle_t	ECP_UDS1 = NULL;
TaskHandle_t	control_State = NULL;
TaskHandle_t	height_filter = NULL;

uint8_t sleep_flag = AWAKE;

/**********************************************************************************************
 	 	 	 	 	 	 	 	 NXP Hardware set up

***********************************************************************************************/
static void prvSetupHardware( void );

/*-----------------------------------------------------------*/

/* The queue used by both tasks. */

static QueueHandle_t xQueue1 = NULL;
SemaphoreHandle_t xAdcMutex = NULL;

void rtos_start( void )
{

	/* Configure the NVIC, LED outputs and button inputs. */
	prvSetupHardware();
	// setup segger rtt here so we can have debug output & tracing early on
	SEGGER_SYSVIEW_Conf();
	SEGGER_RTT_Init();

	FlashAccess_Init(); //Intialize the Flash hardware including EEPROM
    int ret = ConfigSettings_init();
	if(ret != STATUS_SUCCESS)
	{
		while(1)
		{
		//Major error with EEPROM
		}
	}
    pFlashStorage_init();
    CAN1_Init();
//  CAN2_Init();
//	IMI_NM_Init();
    ADC_init();
    initVEPS();
    valveInit();
    isotpInit();
    securityAccess_Init(); //Requires ConfigSettings
    J1939_DTC_Init();
//    FTM1_init();
/*
 * set up power mode initialization
 */
    POWER_SYS_Init(&powerConfigsArr, POWER_MANAGER_CONFIG_CNT, &powerStaticCallbacksConfigsArr, POWER_MANAGER_CALLBACK_CNT);


    //Create the valve command queue
	xQueue1 = xQueueCreate( mainQUEUE_LENGTH, sizeof(valveStartParam) );
	xAdcMutex = xSemaphoreCreateMutex();


//	taskENTER_CRITICAL();

	xTaskCreate(runADC_convert, "runADC_convert", 256, NULL, 4, &convert_acd);

//	xTaskCreate(CAN1_RecieveMessage, "CAN1 receive", 256, ( void * ) xQueue1, 1, &can1_rec);

//	xTaskCreate(CAN2_RecieveMessage, "CAN2 receive", 256, ( void * ) xQueue1, 1, &can2_rec);

	xTaskCreate(valveTransition, "valve control", 256, ( void * ) xQueue1, 4, &valve_tran);

//	xTaskCreate(CAN1_SendStatus, "CAN1_SendStatus", 256, NULL, 2, &can1_send);

//	xTaskCreate(IMI_UDS, "ECP UDS task", 256, NULL, 2, &ECP_UDS1);

	xTaskCreate(stateControl, "State control", 256, ( void * ) xQueue1, 3,&control_State);

//	xTaskCreate(heightFilter, "Height Filter", 256, NULL, 2,&height_filter);

//	taskEXIT_CRITICAL();

	//Do a valve test?
	valveStartParam testMessage;
	testMessage.Valve= VALVE_NONE;
	testMessage.ValveDir = VALVE_UNKNOWN;
//	xQueueSend( xQueue1, &testMessage, 0 );

// Clear desired pressure to zero on reset.  This is to fix axle deploymennt after programming

	setDesiredHeight(0.0, 0.0, 0.0 );
	LiftAxel1Cmd = TakeNoAction;
	LiftAxel2Cmd = TakeNoAction;
	LiftAxel3Cmd = TakeNoAction;

	/* Start the tasks and timer running. */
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



    //Setup the PWM This is being used for testing
    PWM_Init(&pwm_pal1Instance,&pwm_pal1Configs);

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
//	SEGGER_SYSVIEW_OnIdle();
	if(sleep_flag == GO_TO_SLEEP)
	{
		sleep_flag=SLEEPING;
		GoToSleep();

//Once the interrupt is received, the processor wakes up and returns from the above call.
//	We verify that the processor is running in the correct power mode by setting the system to "RUN"
		retV = POWER_SYS_SetMode(RUN, POWER_MANAGER_POLICY_AGREEMENT);

// Kill the interrupt  - getting ready to reinstall the CAN device
		PINS_DRV_SetPinIntSel(PORTE, 4, PORT_DMA_INT_DISABLED);
		INT_SYS_DisableIRQ(PORTE_IRQn);
		PINS_DRV_ClearPortIntFlagCmd(PORTE);

		PINS_DRV_SetPinIntSel(PORTA, 12, PORT_DMA_INT_DISABLED);
		INT_SYS_DisableIRQ(PORTA_IRQn);
		PINS_DRV_ClearPortIntFlagCmd(PORTA);
		//Turn the systick back on so RTOS does stuff

		/* Configure SysTick to interrupt at the requested rate. */
			S32_SysTick->RVR = ( configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;
			S32_SysTick->CSR = ( ( 1UL << 2UL ) | ( 1UL << 1UL ) | ( 1UL << 0UL ) );


// enable and initialize the CAN interface
		MCALstatus = FLEXCAN_DRV_Init(CAN_INST_1, &canCom1_State, &canCom1_InitConfig0);
		CAN1_Rec_Init();

//		MCALstatus = FLEXCAN_DRV_Init(CAN_INST_2, &canCom2_State, &canCom2_InitConfig0);
//		CAN2_Rec_Init();


// and finally resume the receive CAN task
		taskENTER_CRITICAL();

//		vTaskResume(can1_send);
		vTaskResume(can1_rec);
//		vTaskResume(can2_rec);

		taskEXIT_CRITICAL();
	}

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
