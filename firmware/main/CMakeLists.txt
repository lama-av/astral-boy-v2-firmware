idf_component_register(SRCS "main.cpp" "audio.cpp" "sensores.cpp" "constelacao.cpp" "hora.cpp" "vida.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES placa nebulosa contratos colecao telas comportamento ouvidos sons movimento esp_timer esp_app_format freertos nvs_flash)
