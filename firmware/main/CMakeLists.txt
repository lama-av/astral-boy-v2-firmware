idf_component_register(SRCS "main.cpp" "audio.cpp" "sensores.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES dev240 nebulosa comportamento ouvidos sons movimento esp_timer esp_app_format freertos nvs_flash)
