INCLUDE(CMakeForceCompiler)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ARM)

find_program( ARM_GCC arm-none-eabi-gcc )
find_program( ARM_G++ arm-none-eabi-g++ )
CMAKE_FORCE_C_COMPILER( ${ARM_GCC} GNU )
CMAKE_FORCE_CXX_COMPILER( ${ARM_G++} GNU )
find_program( SIZE arm-none-eabi-size )
find_program( OBJCOPY arm-none-eabi-objcopy )

SET(CMAKE_RANLIB ${SIZE})



