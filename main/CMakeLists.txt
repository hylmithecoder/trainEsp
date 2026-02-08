idf_component_register(SRCS "main.cpp" "httpService.cpp" "connectWifi.cpp" "fsService.cpp" "checkSpec.cpp"
                       PRIV_REQUIRES esp_wifi spi_flash nvs_flash esp_http_server joltwallet__littlefs
                       INCLUDE_DIRS "")
