#include "../include/httpService.hpp"

using namespace TrainEsp;

HttpService::HttpService()
{
    HelloWorldFromHttp();
    startServer();
    runForever();
}
HttpService::~HttpService(){}

void HttpService::HelloWorldFromHttp(){
    printf("Hello World from HTTP\n");
}

void HttpService::anotherHttpLoop(int count){
    for(int i = 0; i < count; i++){
        std::cout << i << " Test Pakai ESP-IDF Nih " << std::endl;
    }
}

void HttpService::runForever(){
    esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    esp_netif_ip_info_t ip_info;

    while(true){
        if (netif) {
            esp_netif_get_ip_info(netif, &ip_info);
            // printf("IP Address: " IPSTR "\n", IP2STR(&ip_info.ip));
        } else {
             netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        }
        
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

esp_err_t HttpService::root_get_handler(httpd_req_t *req)
{
    const char* resp_str = "<h1>Hello from ESP32!</h1>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

#include <sys/param.h>

// File Handlers

esp_err_t HttpService::upload_post_handler(httpd_req_t *req) {
    char filepath[256];
    // Skip leading slash
    snprintf(filepath, sizeof(filepath), "/%s", req->uri + 8); // "/upload/" len is 8
    
    // We assume filename is passed as path param e.g. /upload/filename.txt
    
    // Check if filename is present
    if (strlen(req->uri) <= 8) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename missing");
        return ESP_FAIL;
    }
    
    // Read content
    char *buf = (char*) malloc(req->content_len + 1);
    if (!buf) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Allocation failed");
        return ESP_FAIL;
    }
    
    int ret = httpd_req_recv(req, buf, req->content_len);
    if (ret <= 0) {
        free(buf);
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Receive failed");
        return ESP_FAIL;
    }
    buf[ret] = '\0';
    
    // Save to LittleFS
    HttpService* service = (HttpService*) req->user_ctx;
    
    // Filename: remove "/upload" prefix
    std::string fname(req->uri + 7); // include slash? /upload/file -> /file
    
    if (service->fs.writeFile(fname, std::string(buf, ret)) != ESP_OK) {
         free(buf);
         httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Write failed");
         return ESP_FAIL;
    }
    
    free(buf);
    httpd_resp_send(req, "File uploaded successfully", HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t HttpService::file_list_get_handler(httpd_req_t *req) {
    HttpService* service = (HttpService*) req->user_ctx;
    auto files = service->fs.listFiles();
    
    std::string html = "<h1>File List</h1><ul>";
    for(const auto& f : files) {
        html += "<li><a href=\"/files/" + f.name + "\">" + f.name + "</a> (" + std::to_string(f.size) + " bytes)</li>";
    }
    html += "</ul>";
    
    // Add upload form
    html += "<h2>Upload File</h2>";
    html += "<p>Use curl -X POST --data-binary @file http://IP/upload/filename</p>";
    
    httpd_resp_send(req, html.c_str(), HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t HttpService::file_download_handler(httpd_req_t *req) {
     HttpService* service = (HttpService*) req->user_ctx;
     // URI is /files/filename
     
     // /files/ is 7 chars.
     if (strlen(req->uri) <= 7) return ESP_FAIL;
     
     std::string content = service->fs.readFile("/" + std::string(req->uri + 7));
     if (content.empty()) {
          httpd_resp_send_404(req);
          return ESP_FAIL;
     }
     
     httpd_resp_send(req, content.c_str(), content.length());
     return ESP_OK;
}


void HttpService::startServer()
{
    // Mount FS
    fs.mount();

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.uri_match_fn = httpd_uri_match_wildcard;

    // Start the httpd server
    ESP_LOGI("http_server", "Starting server on port: '%d'", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        // Set URI handlers
        ESP_LOGI("http_server", "Registering URI handlers");
        httpd_uri_t root = {
            .uri       = "/",
            .method    = HTTP_GET,
            .handler   = root_get_handler,
            .user_ctx  = this
        };
        httpd_register_uri_handler(server, &root);
        
        httpd_uri_t file_list = {
            .uri       = "/files",
            .method    = HTTP_GET,
            .handler   = file_list_get_handler,
            .user_ctx  = this
        };
        httpd_register_uri_handler(server, &file_list);

        // Handler for individual file download
        httpd_uri_t file_download = {
            .uri       = "/files/*",
            .method    = HTTP_GET,
            .handler   = file_download_handler,
            .user_ctx  = this
        };
        httpd_register_uri_handler(server, &file_download);

        httpd_uri_t upload = {
            .uri       = "/upload/*", 
            .method    = HTTP_POST,
            .handler   = upload_post_handler,
            .user_ctx  = this
        };
        httpd_register_uri_handler(server, &upload);
        
        printf("Server started on port %s\n", getCurrentIp());
    } else {
        ESP_LOGI("http_server", "Error starting server!");
    }
}

void HttpService::restartEsp(){
    for (int i = 10; i >= 0; i--) {
        printf("Restarting in %d seconds...\n", i);
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    printf("Restarting now.\n");
    fflush(stdout);
    esp_restart();
}
