# AutoCore RT — P1 FreeRTOS ECU Core
# Toolchain CMake pour la cross-compilation vers QEMU `mps2-an385`
# (ARM Cortex-M3). Usage :
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=../qemu/arm-none-eabi.cmake

set( CMAKE_SYSTEM_NAME Generic )
set( CMAKE_SYSTEM_PROCESSOR arm )

set( CMAKE_C_COMPILER arm-none-eabi-gcc )
set( CMAKE_ASM_COMPILER arm-none-eabi-gcc )
set( CMAKE_OBJCOPY arm-none-eabi-objcopy )
set( CMAKE_SIZE arm-none-eabi-size )

# Pas de firmware complet disponible au moment ou CMake teste le
# compilateur : on se contente de verifier qu'il sait produire une
# bibliotheque statique (pas d'edition de liens necessitant un linker
# script / startup a cette etape).
set( CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY )

set( CPU_FLAGS "-mcpu=cortex-m3 -mthumb" )
set( CMAKE_C_FLAGS_INIT "${CPU_FLAGS} -ffunction-sections -fdata-sections" )
set( CMAKE_EXE_LINKER_FLAGS_INIT "${CPU_FLAGS} -specs=nosys.specs -Wl,--gc-sections -nostartfiles" )

set( CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER )
set( CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY )
set( CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY )
