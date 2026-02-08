#pragma once
#include "esp_wifi.h"
#include "esp_log.h"
#include "esp_event.h"
#include <stdio.h>
#include "freertos/event_groups.h"
#include <string>
#include <iostream>
#include "debugger.hpp"
#include <vector>

using std::string;
using std::vector;
using std::cout;
using std::endl;

using namespace std;
using namespace Debug;

namespace TrainEsp{
    class ConnectWifi{
        public:
            struct WifiConfig{
                string ssid;
                string password;
            };
            vector<WifiConfig> listWifi;

            void initListWifi();
            void printAllListWifi();
            
            ConnectWifi();
            ~ConnectWifi();
            void waitForConnect();
            static const char *TAG;

        private:
            EventGroupHandle_t wifi_event_group;
            const int WIFI_CONNECTED_BIT = BIT0;
            const int WIFI_FAIL_BIT = BIT1;
            
            esp_event_handler_instance_t instance_any_id = nullptr;
            esp_event_handler_instance_t instance_got_ip = nullptr;
            
            void initWifi();
            void ScanWifi();
            bool connect(const char* ssid, const char* password);
            static void event_handler(void* arg, esp_event_base_t event_base,
                                    int32_t event_id, void* event_data);

    };
}