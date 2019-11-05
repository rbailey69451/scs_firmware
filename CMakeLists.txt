############################################################################################
#READ!!!!
# These are command line commands needed to get the build setup.
# Run them from the directory this CMakeLists.txt file lives in. Ensure that Ninja and GCC are in your PATH
#The first two create a new folder, and jump to it. the next line setups up the cmake.
# mkdir Debug; cd Debug;
# cmake -G Ninja .. -DCMAKE_TOOLCHAIN_FILE=../arm-gcc-toolchain.cmake -DCMAKE_BUILD_TYPE=Debug
# mkdir Debug; cd Release;
# cmake -G Ninja .. -DCMAKE_TOOLCHAIN_FILE=../arm-gcc-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
 
#This was made for and tested with Cmake 3.13.2
cmake_minimum_required(VERSION 3.10)

project(SCS_Proto)
# This sets the name of the file that will be created to be flashed onto a device.
SET(BIN_NAME SCS_Proto)

#c flags that where pulled out.... -funsigned-bitfields  -fshort-enums -fno-jump-tables -g3 -pedantic -Wall -Wextra -c -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -Wstrict-prototypes --save-temps
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS}  -std=c99 -DCPU_S32K144HFT0VLLT -DS32K -DDEV_ERROR_DETECT   -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16")
SET(CMAKE_C_FLAGS_RELEASE " -Os ")
SET(CMAKE_C_FLAGS_DEBUG " -Og -g3")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --entry=Reset_Handler -T \"${CMAKE_SOURCE_DIR}/support/S32K144_64_flash.ld\" -Xlinker --gc-sections -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -specs=nano.specs -specs=nosys.specs ")
#SET(CMAKE_EXE_LINKER_FLAGS_RELEASE " -Wl,--gc-sections")
#############################################################################################
# project source and includes, 
# PLACE/ADD your files here! External packages come later

SET(SRC
	Sources/main.c
	Sources/Valves.c
	Sources/rtos.c
	Sources/CAN1.c
	Sources/osif_freertos.c
	Sources/ADC.c
	Sources/CANMapping.c
	Sources/irq.c
	Sources/FTM_input.c
)

include_directories(
	Sources
)
	
############################################################################################	
#External items

# the SDK will need to be swapped out for the ASIL MCAL
# FreeRTOS will be swapped for SafeRTOS
# This is where adding OSEK will also be added
# there will be a cmakelist file for the bootloader,
#which should be a different project, but share some files

###########################################################################################
#SDK files
SET(SDK_PATH ${CMAKE_SOURCE_DIR}/externals/S32SDK)
SET(GEN_CODE ${SDK_PATH}/Generated_code)
SET(DRIVERS ${SDK_PATH}/drivers/src)

# ASM startup file, This tells cmake to run it through the C compiler as GCC knows what to do
#the .S file is than added to the SRC below.
set_property(SOURCE ${CMAKE_SOURCE_DIR}/support/startup_S32K144.S PROPERTY LANGUAGE C)

include_directories(
	${SDK_PATH}/S32K144
	${GEN_CODE}
	${SDK_PATH}/drivers/inc
	${DRIVERS}/adc
	${DRIVERS}/clock
	${DRIVERS}/clock/S32K1xx
	${DRIVERS}/crc
	${DRIVERS}/edma
	${DRIVERS}/flash
	${DRIVERS}/flexcan
	${DRIVERS}/ftm
	${DRIVERS}/interrupt
	${DRIVERS}/mpu
	${DRIVERS}/pins
	${DRIVERS}/power
	${DRIVERS}/pwm
	${DRIVERS}/wdog
	
	
)

set(SRC
	${SRC}
	${GEN_CODE}/adConv0.c
	${GEN_CODE}/adConv1.c
	${GEN_CODE}/canCom1.c
	${GEN_CODE}/canCom2.c
	${GEN_CODE}/clockMan1.c
	${GEN_CODE}/Cpu.c
	${GEN_CODE}/crc1.c
	${GEN_CODE}/dmaController1.c
	${GEN_CODE}/Flash1.c
	${GEN_CODE}/memProtect1.c
	${GEN_CODE}/pin_mux.c
	${GEN_CODE}/pwrMan1.c
	${GEN_CODE}/pwm_pal1.c
	${GEN_CODE}/watchdog1.c
	${DRIVERS}/adc/adc_driver.c
	${DRIVERS}/clock/S32K1xx/clock_S32K1xx.c
	${DRIVERS}/crc/crc_driver.c
	${DRIVERS}/crc/crc_hw_access.c
	${DRIVERS}/edma/edma_driver.c
	${DRIVERS}/edma/edma_hw_access.c
	${DRIVERS}/edma/edma_irq.c
	${DRIVERS}/flash/flash_driver.c
	${DRIVERS}/flexcan/flexcan_driver.c
	${DRIVERS}/flexcan/flexcan_hw_access.c
	${DRIVERS}/flexcan/flexcan_irq.c
	${DRIVERS}/ftm/ftm_common.c
	${DRIVERS}/ftm/ftm_hw_access.c
	${DRIVERS}/ftm/ftm_pwm_driver.c
	${DRIVERS}/interrupt/interrupt_manager.c
	${DRIVERS}/mpu/mpu_driver.c
	${DRIVERS}/mpu/mpu_hw_access.c
	${DRIVERS}/pins/pins_driver.c
	${DRIVERS}/pins/pins_port_hw_access.c
	${DRIVERS}/power/power_manager.c
	${DRIVERS}/power/power_manager_S32K1xx.c
	${DRIVERS}/power/power_smc_hw_access.c
	${DRIVERS}/pwm/pwm_pal.c
	${DRIVERS}/wdog/wdog_driver.c
	${DRIVERS}/wdog/wdog_hw_access.c
	${SDK_PATH}/S32K144/startup.c
	${SDK_PATH}/S32K144/system_S32K144.c
	${CMAKE_SOURCE_DIR}/support/startup_S32K144.S
	
	
)

###########################################################################################
# Rtos files
# This was setup for FreeRTOS 10.1.1

SET(RTOS_PATH ${CMAKE_SOURCE_DIR}/externals/FreeRTOS/Source)

include_directories(
	${RTOS_PATH}/include
	${RTOS_PATH}/portable/GCC/ARM_CM4F	
)
	
set(SRC
	${SRC}
	${RTOS_PATH}/croutine.c
	${RTOS_PATH}/event_groups.c
	${RTOS_PATH}/list.c
	${RTOS_PATH}/queue.c
	${RTOS_PATH}/stream_buffer.c
	${RTOS_PATH}/tasks.c
	${RTOS_PATH}/timers.c
	${RTOS_PATH}/portable/MemMang/heap_2.c
	${RTOS_PATH}/portable/GCC/ARM_CM4F/port.c
)
############################################################################################
# Run the compiler, linker ,create the bin file

set(APPLICATION_BIN ${BIN_NAME}.axf)

ADD_EXECUTABLE(${APPLICATION_BIN} ${SRC} )
SET_TARGET_PROPERTIES(${APPLICATION_BIN} PROPERTIES LINK_FLAGS "-Xlinker -Map=${BIN_NAME}.map")
#This shows the build size info on the CMD line when build done.
ADD_CUSTOM_COMMAND(TARGET ${APPLICATION_BIN} POST_BUILD COMMAND ${SIZE} ${APPLICATION_BIN})