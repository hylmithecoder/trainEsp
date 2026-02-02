#include "../include/connectWifi.hpp"
#include <cstdio>
#include <cstring>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define WIFI_SSID      "SamsungA12"
#define WIFI_PASS      "ndaktautanyasaya"
#define MAXIMUM_RETRY  5
#define DEFAULT_SCAN_LIST_SIZE 10

const char *ConnectWifi::TAG = "scan_connect";

static int s_retry_num = 0;

ConnectWifi::ConnectWifi() {
    wifi_event_group = xEventGroupCreate();
    printf("Connect To a wifi now\n");
    connect();
}

ConnectWifi::~ConnectWifi() {
    vEventGroupDelete(wifi_event_group);
}

void ConnectWifi::waitForConnect(){
    xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    ESP_LOGI(TAG, "Connected to Wifi, starting application...");
}

void ConnectWifi::event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    const char* TAG = "wifi_event";
    // Retrieve instance pointer to access members if needed, 
    // but here we used arg or need to pass it.
    // However, event_handler is static. We need access to wifi_event_group.
    // Standard ESP-IDF way for passing user_data is via register.
    // Alternatively, make wifi_event_group static or global?
    // Or pass 'this' as arg.
    
    // Let's assume passed 'this' as arg.
    ConnectWifi* self = (ConnectWifi*) arg;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (self) xEventGroupClearBits(self->wifi_event_group, self->WIFI_CONNECTED_BIT);
        
        if (s_retry_num < MAXIMUM_RETRY) {
            esp_wifi_connect();
            s_retry_num++;
            ESP_LOGI(TAG, "retry to connect to the AP");
        } else {
            ESP_LOGI(TAG, "connect to the AP fail");
        }
        ESP_LOGI(TAG,"connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "got ip:" IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        if (self) xEventGroupSetBits(self->wifi_event_group, self->WIFI_CONNECTED_BIT);
    }
}

void ConnectWifi::ScanWifi(){
    ESP_LOGI(TAG, "Starting WiFi Scan...");
    uint16_t number = DEFAULT_SCAN_LIST_SIZE;
    wifi_ap_record_t ap_info[DEFAULT_SCAN_LIST_SIZE];
    uint16_t ap_count = 0;
    memset(ap_info, 0, sizeof(ap_info));

    esp_wifi_scan_start(NULL, true);
    
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&number, ap_info));
    ESP_LOGI(TAG, "Total APs scanned = %u", ap_count);
    for (int i = 0; i < number; i++) {
        ESP_LOGI(TAG, "SSID \t\t%s", ap_info[i].ssid);
        ESP_LOGI(TAG, "RSSI \t\t%d", ap_info[i].rssi);
    }
    ESP_LOGI(TAG, "Scan done.");
}

void ConnectWifi::connect() {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &event_handler,
                                                        this,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &event_handler,
                                                        this,
                                                        &instance_got_ip));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    
    wifi_config_t empty_config = {};
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &empty_config));

    ESP_ERROR_CHECK(esp_wifi_start());

    ScanWifi();

    wifi_config_t wifi_config = {};
    strcpy((char*)wifi_config.sta.ssid, WIFI_SSID);
    strcpy((char*)wifi_config.sta.password, WIFI_PASS);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    
    ESP_LOGI(TAG, "Connecting to %s...", WIFI_SSID);
    ESP_ERROR_CHECK(esp_wifi_connect());
}