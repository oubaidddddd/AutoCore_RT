cmake_minimum_required(VERSION 3.16)
project(autocore_rt_p1 C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wno-unused-parameter)

# ---------------------------------------------------------------------------
# FreeRTOS kernel — port POSIX (host, cmake normal) ou port ARM_CM3 (cible
# QEMU mps2-an385, quand configuré avec -DCMAKE_TOOLCHAIN_FILE=qemu/arm-none-eabi.cmake).
# Un seul port actif par dossier de build : utiliser deux dossiers de build
# distincts (build/ et build-qemu/) pour avoir les deux en parallèle.
# ---------------------------------------------------------------------------
add_library(freertos_config INTERFACE)
target_compile_definitions(freertos_config INTERFACE projCOVERAGE_TEST=0)

if(CMAKE_CROSSCOMPILING)
  set(FREERTOS_PORT "GCC_ARM_CM3" CACHE STRING "" FORCE)
  target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_SOURCE_DIR}/qemu)
else()
  set(FREERTOS_PORT "GCC_POSIX" CACHE STRING "" FORCE)
  target_include_directories(freertos_config SYSTEM INTERFACE ${CMAKE_SOURCE_DIR}/posix)
endif()
set(FREERTOS_HEAP "4" CACHE STRING "" FORCE)

add_subdirectory(FreeRTOS-Kernel)

# ---------------------------------------------------------------------------
# Bibliotheques pures (sans lien FreeRTOS), testables de facon isolee
# (voir test/) : simulateur de capteurs et compteurs de supervision.
# ---------------------------------------------------------------------------
add_library(sensor_sim STATIC
  src/sensor_sim.c
)
target_include_directories(sensor_sim PUBLIC include)
target_link_libraries(sensor_sim PUBLIC m)

add_library(telemetry_stats STATIC
  src/telemetry_stats.c
)
target_include_directories(telemetry_stats PUBLIC include)

add_library(can_frame_codec STATIC
  src/can_frame_codec.c
)
target_include_directories(can_frame_codec PUBLIC include)

if(CMAKE_CROSSCOMPILING)
  # -------------------------------------------------------------------------
  # Application AutoCore RT P1/P2 — cible QEMU mps2-an385 (ARM Cortex-M3)
  # Pas de controleur CAN modelise sur cette carte : can_driver_task se
  # limite au log console (voir can_driver_task_qemu_stub.c).
  # -------------------------------------------------------------------------
  add_executable(autocore_p1_qemu
    src/main.c
    src/engine_task.c
    src/battery_task.c
    src/can_driver_task_qemu_stub.c
    src/supervisor_task.c
    qemu/startup_mps2.c
    qemu/syscalls_semihosting.c
  )
  target_include_directories(autocore_p1_qemu PRIVATE qemu include)
  target_link_libraries(autocore_p1_qemu PRIVATE freertos_kernel sensor_sim telemetry_stats can_frame_codec)
  target_link_options(autocore_p1_qemu PRIVATE
    -T${CMAKE_SOURCE_DIR}/qemu/mps2_an385.ld
    -Wl,-Map=${CMAKE_BINARY_DIR}/autocore_p1_qemu.map
  )

  add_custom_command(TARGET autocore_p1_qemu POST_BUILD
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:autocore_p1_qemu>
  )

  # Pas de tests Unity ici : ils tournent sur l'hôte, pas sous QEMU.
  # `ctest` reste disponible dans le dossier de build POSIX (build/).
else()
  # -------------------------------------------------------------------------
  # Application AutoCore RT P1/P2 (firmware simule, port POSIX)
  # can_driver_task_posix.c emet de vraies trames SocketCAN sur vcan0 (ou
  # l'interface CAN_DRIVER_IFACE), voir can-driver/README.md.
  # -------------------------------------------------------------------------
  add_executable(autocore_p1
    src/main.c
    src/engine_task.c
    src/battery_task.c
    src/can_driver_task_posix.c
    src/supervisor_task.c
  )
  target_include_directories(autocore_p1 PRIVATE include)
  target_link_libraries(autocore_p1 PRIVATE freertos_kernel sensor_sim telemetry_stats can_frame_codec pthread)

  # ---------------------------------------------------------------------------
  # Tests unitaires (Unity) — ne dependent que de sensor_sim, pas de FreeRTOS
  # ---------------------------------------------------------------------------
  enable_testing()
  add_subdirectory(test)
endif()
