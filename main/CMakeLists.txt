idf_component_register(SRCS "main.cpp" "httpService.cpp" "connectWifi.cpp"
                       PRIV_REQUIRES esp_wifi spi_flash nvs_flash
                       INCLUDE_DIRS "")
