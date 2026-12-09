idf_component_register(SRCS "main.cpp" "audio.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES dev240 nebulosa comportamento ouvidos sons esp_timer esp_app_format freertos)
