idf_component_register(SRCS "placa.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES esp_lcd esp_driver_spi esp_driver_gpio esp_driver_uart esp_driver_usb_serial_jtag esp_driver_i2s esp_driver_i2c esp_timer)
