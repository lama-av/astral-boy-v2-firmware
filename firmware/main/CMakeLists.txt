idf_component_register(SRCS "main.cpp" "audio.cpp" "sensores.cpp" "constelacao.cpp" "hora.cpp" "radio.cpp" "caminhada.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES placa nebulosa contratos colecao encontros jornada esp_wifi esp_event telas comportamento ouvidos sons movimento esp_timer esp_app_format freertos nvs_flash)
