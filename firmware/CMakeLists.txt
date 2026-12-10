# Astral Boy v2 â€” firmware (ESP-IDF)
# Etapa 7: o bichinho sente o movimento (MPU6050): olhos que escorregam, tonto, susto na queda, emburrado de cabeÃ§a para baixo.
cmake_minimum_required(VERSION 3.16)

# A pasta da placa entra como componente. Na Waveshare, troca para placas/ws146c.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/placas/dev240"
    "${CMAKE_CURRENT_LIST_DIR}/nebulosa"
    "${CMAKE_CURRENT_LIST_DIR}/comportamento"
    "${CMAKE_CURRENT_LIST_DIR}/ouvidos"
    "${CMAKE_CURRENT_LIST_DIR}/sons"
    "${CMAKE_CURRENT_LIST_DIR}/movimento")

# VersÃ£o do firmware (2.0.0-etapa.N atÃ© o lanÃ§amento; correÃ§Ã£o: .1, .2...). Ãšnica fonte; ver docs/PROCESSO.md.
# 0.7.1 = 2.0.0-etapa.7.1 na numeraÃ§Ã£o nova (BÃ­blia de 09/12/2026).
set(PROJECT_VER "2.0.0-etapa.7.5")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(astral_boy_v2)
