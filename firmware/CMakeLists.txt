# Astral Boy v2 — firmware (ESP-IDF)
# Etapa 2: desenhador da Nebulosa e o rosto padrão do editor, parado, na placa dev240.
cmake_minimum_required(VERSION 3.16)

# A pasta da placa entra como componente. Na Waveshare, troca para placas/ws146c.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/placas/dev240"
    "${CMAKE_CURRENT_LIST_DIR}/nebulosa")

# Versão do firmware (0.ETAPA.CORRECAO). Única fonte; ver docs/PROCESSO.md.
set(PROJECT_VER "0.3.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(astral_boy_v2)
