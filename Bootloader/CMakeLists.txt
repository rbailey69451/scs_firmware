############################################################################################
#READ!!!!
# These are command line commands needed to get the build setup.
# Run them from the directory this CMakeLists.txt file lives in. Ensure that Ninja and GCC are in your PATH
#The first two create a new folder, and jump to it. the next line setups up the cmake.
# mkdir Debug; cd Debug;
# cmake -G Ninja ..  -DCMAKE_BUILD_TYPE=Debug
# //An error will appear talking about not using FORCE. Ignore this error/warning
# //run the following command afterwards:
# ninja
# mkdir Release; cd Release;
# cmake -G Ninja ..  -DCMAKE_BUILD_TYPE=Release

#This was made for and tested with Cmake 3.13.2
cmake_minimum_required(VERSION 3.9)


if ( USE_IAR )
	INCLUDE(iar-toolchain.cmake)
else (USE_IAR )
	INCLUDE(arm-gcc-toolchain.cmake)
endif ( USE_IAR )


project(ECP_C_sample)
# This sets the name of the file that will be created to be flashed onto a device.
SET(BIN_NAME ECP_C_sample)

#c flags that where pulled out.... -funsigned-bitfields  -fshort-enums -fno-jump-tables -g3 -pedantic -Wall -Wextra -c -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -Wstrict-prototypes --save-temps
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS}  -std=c99 -DCPU_S32K144HFT0VLLT -DS32K -DDEV_ERROR_DETECT -DFLASHLOADER -DFEATURE_CRC_DRIVER_HARD_POLYNOMIAL -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Wall") 
SET(CMAKE_C_FLAGS_RELEASE " -Os ")
SET(CMAKE_C_FLAGS_DEBUG "-DDEBUG -Og -g3 ")
SET(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --entry=Reset_Handler -T \"${CMAKE_SOURCE_DIR}/S32K144_64_flash.ld\" -Xlinker --gc-sections -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -specs=nano.specs -specs=nosys.specs ")
#SET(CMAKE_EXE_LINKER_FLAGS_RELEASE " -Wl,--gc-sections")
#############################################################################################
# project source and includes,
# PLACE/ADD your files here! External packages come later!

SET(SRC
	src/main.c
	src/rtos.c
	src/osif_freertos.c
	src/UdsFlashProgramming.c
    src/bootloaderSeedKey.c
    src/BootManager.c
    src/MD5.c
    src/HMAC.c
    src/crc_util.c
)

include_directories(
	src
)

################################################################################
#SHARED items

#This is for items shared between the bootloader and the Application that
#must be %100 identical to allow them to both functions
SET(SHRD "../Shared")

SET(SRC
	${SRC}
	${SHRD}/CAN1.c
	${SHRD}/CAN2.c
	${SHRD}/CANMapping.c
	${SHRD}/ECP_UDS.c
	${SHRD}/IMI_NM.c
	${SHRD}/irq.c
    ${SHRD}/ConfigSettings.c
    ${SHRD}/FlashAccess.c
    ${SHRD}/pFlashStorage.c
    ${SHRD}/S32K144_Functions.c
    ${SHRD}/securityAccess.c
    ${SHRD}/utilities.c
    ${SHRD}/ADC.c
    ${SHRD}/isotp_link.c
    ${SHRD}/UDS_DTC.c
	)

include_directories(
	${SHRD}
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
#This is for the NXP SDK only, Other Externals should have their own sections below
SET(SDK_PATH "../Externals/S32SDK_S32K1xx_RTM_3.0.0")
SET(GEN_CODE ${SDK_PATH}/Generated_code)
SET(DRIVERS ${SDK_PATH}/drivers/src)


# ASM startup file, This tells cmake to run it through the C compiler as GCC knows what to do
#the .S file is than added to the SRC below.
set_property(SOURCE ${CMAKE_SOURCE_DIR}/startup_S32K144.S PROPERTY LANGUAGE C)

include_directories(
	${SDK_PATH}/S32K144
	${GEN_CODE}
	${SDK_PATH}/drivers/inc

	${DRIVERS}/clock
	${DRIVERS}/clock/S32K1xx
	${DRIVERS}/crc
	${DRIVERS}/edma
	${DRIVERS}/flash
	${DRIVERS}/flexcan

	${DRIVERS}/interrupt
	${DRIVERS}/mpu
	${DRIVERS}/pins
	${DRIVERS}/power

	${DRIVERS}/wdog


)

set(SRC
	${SRC}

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

	${DRIVERS}/interrupt/interrupt_manager.c
	${DRIVERS}/mpu/mpu_driver.c
	${DRIVERS}/mpu/mpu_hw_access.c
	${DRIVERS}/pdb/pdb_driver.c
	${DRIVERS}/pdb/pdb_hw_access.c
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
	${CMAKE_SOURCE_DIR}/startup_S32K144.S
)

#This is for the segger rtt sysview files. starting with NOoS version otherwise it changes files in the RTOS....
#



SET(SEGGER_DIR "../Externals/segger/SystemView_Src_V303/SEGGER")
INCLUDE_DIRECTORIES(${SEGGER_DIR})
INCLUDE_DIRECTORIES(${SEGGER_DIR}/../Config)
INCLUDE_DIRECTORIES(${SEGGER_DIR}/../Sample/FreeRTOSV10)

# ASM file for optimizing sysview on the ARM coretex platform
set_property(SOURCE  ${SEGGER_DIR}/SEGGER_RTT_ASM_ARMv7M.S PROPERTY LANGUAGE C)

SET(SEGGER_SRC
    ${SEGGER_DIR}/SEGGER_RTT.c
    ${SEGGER_DIR}/SEGGER_RTT_printf.c
    ${SEGGER_DIR}/SEGGER_SYSVIEW.c
    ${SEGGER_DIR}/../Sample/FreeRTOSV10/SEGGER_SYSVIEW_FreeRTOS.c
    ${SEGGER_DIR}/../SEGGER_SYSVIEW_Config_FreeRTOS.c
    ${SEGGER_DIR}/SEGGER_RTT_ASM_ARMv7M.S
)

######################################################################################################################################################################################
# Rtos files
# This was setup for FreeRTOS 10.1.1

SET(RTOS_PATH "../Externals/FreeRTOS_10.1.1/Source")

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
#ISO-TP files

SET(ISO-TP_PATH "../Externals/ISO-TP")

include_directories(
	${ISO-TP_PATH}
)

set(SRC
	${SRC}
	${ISO-TP_PATH}/isotp.c
)



############################################################################################
# Run the compiler, linker ,create the bin file

set(APPLICATION_BIN ${BIN_NAME}.axf)

ADD_EXECUTABLE(${APPLICATION_BIN} ${SRC} ${SEGGER_SRC} )
SET_TARGET_PROPERTIES(${APPLICATION_BIN} PROPERTIES LINK_FLAGS "-Xlinker -Map=${BIN_NAME}.map")
#This shows the build size info on the CMD line when build done.
ADD_CUSTOM_COMMAND(TARGET ${APPLICATION_BIN} POST_BUILD COMMAND ${SIZE} ${APPLICATION_BIN})
ADD_CUSTOM_COMMAND(TARGET ${APPLICATION_BIN} POST_BUILD COMMAND ${OBJCOPY} ARGS -O srec ${APPLICATION_BIN} ${BIN_NAME}.srec)
############################################################################################
# Add CRC to Srecord file
# command usage srec_cat ECP_C_sample.srec -exclude 0x410 0x418 -crc32-l-e 0x410 -fill 0x00 0x414 0x418 -output ECP_C_sample_CRC.srec -line-length=46
#  srec_cat						- srecord utility used for calculating the CRC and inserting it into Srecord file
#  ECP_C_sample.srec			- input file
#  -exclude 0x410 0x418 		- Exclude the memory location that will hold the CRC value from the CRC calculation
#  -crc32-l-e  0x410			- Use CRC32 little endian format and place CRC in location 0x40410
#  -fill 0x00 0x414 0x418		- fill rest memory reserved for CRC with zeros  
#  -output ECP_C_sample_CRC.srec	- output file
#  -line-length=46				- limit output lines to 46 characters to match input
#
# Notes: 
#   *  8 bytes are reserved for CRC as that is the smallest programmable flash size
#   *  There is an expected warning about a hole in the CRC due to excluding the CRC memory location
#        This is handled in the code that computes the CRC 
   
ADD_CUSTOM_COMMAND(TARGET ${APPLICATION_BIN} 
       COMMAND ../../tools/Srecord/srec_cat ECP_C_sample.srec -exclude 0x410 0x418 -crc32-l-e 0x410 -fill 0x00 0x414 0x418 -output ECP_C_sample_CRC.srec -line-length=46
       COMMENT "Adding CRC32 to Srec file\nIgnore expected warning 5333 about a hole in the data for the CRC. This is expected and handled"
       VERBATIM
       )
       
############################################################################################
# Combine Bootloader and application into one srec file
# Note: application Srec file is pulled from application Release dir. Build that first

ADD_CUSTOM_COMMAND(TARGET ${APPLICATION_BIN} 
       COMMAND ../../tools/Srecord/srec_cat ECP_C_sample_CRC.srec ../../Application/release/ECP_C_sample_CRC.srec -output ECP_C_AllInOne.srec -line-length=46
       COMMENT "Combine the SREC from bootloader and application"
       VERBATIM
       )