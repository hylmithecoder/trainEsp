#ifndef HTTP_SERVICE_HPP
#define HTTP_SERVICE_HPP

#include <iostream>
#include "esp_http_server.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "fsService.hpp"
#include <string>
using std::cout;
using std::endl;
using std::string;

namespace TrainEsp{
    class HttpService
    {
    public:
        HttpService();
        ~HttpService();

        void HelloWorldFromHttp();

        void anotherHttpLoop(int count);
        void runForever();
        void startServer();
        void restartEsp();
        
        httpd_handle_t server = NULL;
        static esp_err_t root_get_handler(httpd_req_t *req);
        
        // File Handlers
        static esp_err_t upload_post_handler(httpd_req_t *req);
        static esp_err_t file_list_get_handler(httpd_req_t *req);
        static esp_err_t file_download_handler(httpd_req_t *req);

        FsService fs;

    private:
        const char* getCurrentIp()
        {
            static char ip_str[16];

            esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
            if (!netif) return nullptr;

            esp_netif_ip_info_t ip_info{};
            if (esp_netif_get_ip_info(netif, &ip_info) != ESP_OK)
                return nullptr;

            esp_ip4addr_ntoa(&ip_info.ip, ip_str, sizeof(ip_str));
            return ip_str;
        }

    };
}
#endif