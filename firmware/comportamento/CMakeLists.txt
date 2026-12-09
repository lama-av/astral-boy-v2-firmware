# Comportamento do bichinho: C++ puro, sem nada de placa (roda igual no PC, em testes/pc).
idf_component_register(SRCS "comportamento.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES nebulosa sons)
