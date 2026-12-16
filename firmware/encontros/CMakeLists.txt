# Encontros entre toys: C++ puro, sem rádio. Quem fala pelo ESP-NOW é main/radio.cpp.
idf_component_register(SRCS "encontros.cpp" "brincadeira.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES contratos colecao)
