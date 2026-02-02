#pragma once
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_event.h"
#include <stdio.h>
#include "freertos/event_groups.h"

class ConnectWifi{
    public:
        ConnectWifi();
        ~ConnectWifi();
        void waitForConnect();
        static const char *TAG;

    private:
        EventGroupHandle_t wifi_event_group;
        const int WIFI_CONNECTED_BIT = BIT0;
        void ScanWifi();
        void connect();
        static void event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data);

};
