# Astral Boy v2 — firmware (ESP-IDF)
# Etapa 8: port para a Waveshare 1.46C (placas/ws146c), sem perder a dev240.
cmake_minimum_required(VERSION 3.16)

# A placa entra como o componente "placa". Escolha na compilação:
#   dev240 (padrão):  idf.py build
#   Waveshare 1.46C:  idf.py -B build-ws146c -DPLACA=ws146c -DSDKCONFIG=sdkconfig.ws146c build
if(NOT DEFINED PLACA)
    set(PLACA dev240)
endif()
message(STATUS "Placa: ${PLACA}")
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/placas/${PLACA}/placa"
    "${CMAKE_CURRENT_LIST_DIR}/nebulosa"
    "${CMAKE_CURRENT_LIST_DIR}/contratos"
    "${CMAKE_CURRENT_LIST_DIR}/colecao"
    "${CMAKE_CURRENT_LIST_DIR}/encontros"
    "${CMAKE_CURRENT_LIST_DIR}/jornada"
    "${CMAKE_CURRENT_LIST_DIR}/telas"
    "${CMAKE_CURRENT_LIST_DIR}/comportamento"
    "${CMAKE_CURRENT_LIST_DIR}/ouvidos"
    "${CMAKE_CURRENT_LIST_DIR}/sons"
    "${CMAKE_CURRENT_LIST_DIR}/movimento")

# Versão do firmware (2.0.0-etapa.N até o lançamento; correção: .1, .2...). Única fonte; ver docs/PROCESSO.md.
# 0.7.1 = 2.0.0-etapa.7.1 na numeração nova (Bíblia de 09/12/2026).
set(PROJECT_VER "2.0.0-etapa.11.1")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(astral_boy_v2)
