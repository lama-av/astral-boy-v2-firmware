# Astral Boy v2 — firmware (ESP-IDF)
# Etapa 4: o bichinho animado (Nebulosa) reagindo a toque, BOOT e comandos, na placa dev240.
cmake_minimum_required(VERSION 3.16)

# A pasta da placa entra como componente. Na Waveshare, troca para placas/ws146c.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/placas/dev240"
    "${CMAKE_CURRENT_LIST_DIR}/nebulosa"
    "${CMAKE_CURRENT_LIST_DIR}/comportamento")

# Versão do firmware (0.ETAPA.CORRECAO). Única fonte; ver docs/PROCESSO.md.
set(PROJECT_VER "0.4.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(astral_boy_v2)
