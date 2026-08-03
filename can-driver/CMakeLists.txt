cmake_minimum_required(VERSION 3.16)
project(autocore_rt_can_driver C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wno-unused-parameter)

set(FREERTOS_ECU_CORE_DIR ${CMAKE_SOURCE_DIR}/../freertos-ecu-core)

# ---------------------------------------------------------------------------
# Codec de trame CAN partage avec le driver embarque (P1/P2) : reference
# directement le fichier source de freertos-ecu-core/ pour garantir que les
# deux cotes du bus restent strictement en accord sur le format des octets.
# ---------------------------------------------------------------------------
add_library(can_frame_codec STATIC
  ${FREERTOS_ECU_CORE_DIR}/src/can_frame_codec.c
)
target_include_directories(can_frame_codec PUBLIC ${FREERTOS_ECU_CORE_DIR}/include)

# ---------------------------------------------------------------------------
# Recepteur Linux SocketCAN
# ---------------------------------------------------------------------------
add_executable(can_receiver
  src/can_receiver.c
)
target_link_libraries(can_receiver PRIVATE can_frame_codec)

# ---------------------------------------------------------------------------
# Tests unitaires (Unity) sur le codec — dupliques ici volontairement afin
# que can-driver/ reste buildable et testable de facon isolee (cf. CDC,
# "chaque sous-projet doit etre buildable et testable de facon isolee").
# ---------------------------------------------------------------------------
enable_testing()
add_subdirectory(test)
