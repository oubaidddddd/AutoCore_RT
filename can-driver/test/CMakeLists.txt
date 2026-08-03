add_library(unity STATIC
  ${FREERTOS_ECU_CORE_DIR}/Unity/src/unity.c
)
target_include_directories(unity PUBLIC ${FREERTOS_ECU_CORE_DIR}/Unity/src)

# Reutilise directement le fichier de test de freertos-ecu-core/ (meme
# codec, meme suite de tests) plutot que d'en dupliquer le contenu.
add_executable(test_can_frame_codec
  ${FREERTOS_ECU_CORE_DIR}/test/test_can_frame_codec.c
)
target_link_libraries(test_can_frame_codec PRIVATE unity can_frame_codec)

add_test(NAME can_frame_codec COMMAND test_can_frame_codec)
