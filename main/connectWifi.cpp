#include "../include/connectWifi.hpp"
#include <cstdio>
#include <cstring>
#include <iostream>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define MAXIMUM_RETRY  5
#define DEFAULT_SCAN_LIST_SIZE 5
#define WIFI_CONNECT_TIMEOUT_MS 10000

using namespace TrainEsp;

const char *ConnectWifi::TAG = "wifi";

static int s_retry_num = 0;
static bool s_wifi_initialized = false;

ConnectWifi::ConnectWifi() {
    initListWifi();
    wifi_event_group = xEventGroupCreate();
    
    // Initialize WiFi stack only once
    initWifi();
    printAllListWifi();
    
    cout << "Connecting to WiFi..." << endl;
    bool isConnected = false;
    
    for (int i = 0; i < listWifi.size(); i++) {
        s_retry_num = 0;  // Reset retry counter for each network
        isConnected = connect(listWifi[i].ssid.c_str(), listWifi[i].password.c_str());
        
        if (isConnected) {
            DEBUG_LOGF("Successfully connected to: %s", LogLevel::SUCCESS, listWifi[i].ssid.c_str());
            break;
        } else {
            DEBUG_LOGF("Failed to connect to: %s, trying next...", LogLevel::ERROR, listWifi[i].ssid.c_str());
        }
    }
    
    if (!isConnected) {
        DEBUG_LOGF("Could not connect to any WiFi network", LogLevel::ERROR);
    }
}

ConnectWifi::~ConnectWifi() {
    if (wifi_event_group) {
        vEventGroupDelete(wifi_event_group);
    }
}

void ConnectWifi::initListWifi(){
    listWifi.push_back({"Al-Haqq Engineering", "12345678"});
    listWifi.push_back({"SamsungA12", "ndaktautanyasaya"});
    listWifi.push_back({"Ged KI Lantai 3 set 1", "polmed2025"});
}

void ConnectWifi::printAllListWifi(){
    for (auto &wifi : listWifi) {
        DEBUG_LOGF("SSID: %s, Password: %s", LogLevel::INFO, wifi.ssid.c_str(), wifi.password.c_str());
    }
}

void ConnectWifi::initWifi() {
    if (s_wifi_initialized) {
        return;
    }
    
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handlers
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &event_handler,
        this,
        &instance_any_id));
        
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &event_handler,
        this,
        &instance_got_ip));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    s_wifi_initialized = true;
    ESP_LOGI(TAG, "WiFi initialized");
}

void ConnectWifi::waitForConnect(){
    xEventGroupWaitBits(wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
    ESP_LOGI(TAG, "Connected to WiFi, starting application...");
}

void ConnectWifi::event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data)
{
    ConnectWifi* self = static_cast<ConnectWifi*>(arg);
    if (!self) return;

    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(self->TAG, "WiFi station started");
                // Don't auto-connect here, let connect() handle it
                break;
                
            case WIFI_EVENT_STA_DISCONNECTED: {
                xEventGroupClearBits(self->wifi_event_group, self->WIFI_CONNECTED_BIT);
                
                if (s_retry_num < MAXIMUM_RETRY) {
                    s_retry_num++;
                    ESP_LOGI(self->TAG, "Retry %d/%d to connect...", s_retry_num, MAXIMUM_RETRY);
                    esp_wifi_connect();
                } else {
                    // Max retries reached, signal failure and stop retrying
                    ESP_LOGE(self->TAG, "Failed to connect after %d retries", MAXIMUM_RETRY);
                    xEventGroupSetBits(self->wifi_event_group, self->WIFI_FAIL_BIT);
                }
                break;
            }
            default:
                break;
        }
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = static_cast<ip_event_got_ip_t*>(event_data);
        ESP_LOGI(self->TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        s_retry_num = 0;
        xEventGroupSetBits(self->wifi_event_group, self->WIFI_CONNECTED_BIT);
    }
}

void ConnectWifi::ScanWifi(){
    ESP_LOGI(TAG, "Starting WiFi Scan...");
    
    // Use smaller buffer to reduce stack usage
    uint16_t number = DEFAULT_SCAN_LIST_SIZE;
    uint16_t ap_count = 0;
    
    esp_wifi_scan_start(NULL, true);
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
    
    // Allocate on heap instead of stack to prevent overflow
    wifi_ap_record_t* ap_info = new wifi_ap_record_t[number];
    memset(ap_info, 0, sizeof(wifi_ap_record_t) * number);
    
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&number, ap_info));
    ESP_LOGI(TAG, "Found %u access points", ap_count);
    
    for (int i = 0; i < number && i < ap_count; i++) {
        DEBUG_LOGF("  SSID: %-32s  RSSI: %d", LogLevel::INFO, ap_info[i].ssid, ap_info[i].rssi);
    }
    
    delete[] ap_info;
    DEBUG_LOG("Scan complete");
}

bool ConnectWifi::connect(const char* ssid, const char* password) {
    ESP_LOGI(TAG, "Attempting to connect to: %s", ssid);
    
    // Disconnect from any previous connection first
    esp_wifi_disconnect();
    vTaskDelay(pdMS_TO_TICKS(100)); // Small delay to ensure disconnect is processed
    
    // Reset retry counter and clear previous connection state
    s_retry_num = 0;
    xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);
    
    // Configure WiFi with new credentials
    wifi_config_t wifi_config = {};
    strncpy(reinterpret_cast<char*>(wifi_config.sta.ssid), ssid, sizeof(wifi_config.sta.ssid) - 1);
    strncpy(reinterpret_cast<char*>(wifi_config.sta.password), password, sizeof(wifi_config.sta.password) - 1);
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    
    esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_set_config failed: %s", esp_err_to_name(err));
        return false;
    }
    
    // Initiate connection
    err = esp_wifi_connect();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_wifi_connect failed: %s", esp_err_to_name(err));
        return false;
    }
    
    // Wait for connection result with timeout
    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        pdMS_TO_TICKS(WIFI_CONNECT_TIMEOUT_MS)
    );
    
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to %s", ssid);
        return true;
    } else {
        ESP_LOGE(TAG, "Failed to connect to %s", ssid);
        // Disconnect to clean up state before trying next network
        esp_wifi_disconnect();
        return false;
    }
}