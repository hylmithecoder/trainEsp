/*
 * SPDX-FileCopyrightText: 2010-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <stdio.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "../include/httpService.hpp"
#include "nvs_flash.h"
#include "../include/connectWifi.hpp"
#include "../include/checkSpec.hpp"

using namespace TrainEsp;

extern "C" void app_main(void)
{
    // check env
    CheckSpec* check = new CheckSpec();
    check->testLooping(10);
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ConnectWifi* wifi = new ConnectWifi();
    wifi->waitForConnect();
    
    HttpService* service = new HttpService();   
}
