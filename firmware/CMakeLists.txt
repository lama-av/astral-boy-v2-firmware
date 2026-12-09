# Astral Boy v2 — firmware (ESP-IDF)
# Etapa 1: projeto vazio, placa dev240, círculo de borda lisa na tela.
cmake_minimum_required(VERSION 3.16)

# A pasta da placa entra como componente. Na Waveshare, troca para placas/ws146c.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/placas/dev240")

# Versão do firmware (0.ETAPA.CORRECAO). Única fonte; ver docs/PROCESSO.md.
set(PROJECT_VER "0.1.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(astral_boy_v2)
