add_library(unity STATIC
  ${CMAKE_SOURCE_DIR}/Unity/src/unity.c
)
target_include_directories(unity PUBLIC ${CMAKE_SOURCE_DIR}/Unity/src)

add_executable(test_sensor_sim
  test_sensor_sim.c
)
target_link_libraries(test_sensor_sim PRIVATE unity sensor_sim)

add_test(NAME sensor_sim COMMAND test_sensor_sim)

add_executable(test_telemetry_stats
  test_telemetry_stats.c
)
target_link_libraries(test_telemetry_stats PRIVATE unity telemetry_stats)

add_test(NAME telemetry_stats COMMAND test_telemetry_stats)
