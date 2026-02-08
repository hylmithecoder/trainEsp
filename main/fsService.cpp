#include "../include/fsService.hpp"
#include "esp_littlefs.h"
#include "esp_log.h"
#include <sys/unistd.h>
#include <sys/stat.h>
#include <fstream>
#include <sstream>
#include <dirent.h>

static const char *TAG = "fs_service";

using namespace TrainEsp;

FsService::FsService() {}
FsService::~FsService() {}

esp_err_t FsService::mount() {
    ESP_LOGI(TAG, "Initializing LittleFS");

    esp_vfs_littlefs_conf_t conf = {
        .base_path = "/storage",
        .partition_label = "storage",
        .partition = NULL,
        .format_if_mount_failed = true,
        .read_only = false,
        .dont_mount = false,
        .grow_on_mount = false
    };

    esp_err_t ret = esp_vfs_littlefs_register(&conf);

    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount or format filesystem");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Failed to find LittleFS partition");
        } else {
            ESP_LOGE(TAG, "Failed to initialize LittleFS (%s)", esp_err_to_name(ret));
        }
        return ret;
    }

    size_t total = 0, used = 0;
    ret = esp_littlefs_info(conf.partition_label, &total, &used);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to get LittleFS partition information (%s)", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "Partition size: total: %d, used: %d", total, used);
    }
    return ESP_OK;
}

std::string FsService::readFile(const std::string& path) {
    std::string fullPath = "/storage" + path;
    std::ifstream file(fullPath);
    if (!file.is_open()) {
        ESP_LOGE(TAG, "Failed to open file for reading: %s", fullPath.c_str());
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

esp_err_t FsService::writeFile(const std::string& path, const std::string& data) {
    std::string fullPath = "/storage" + path;
    std::ofstream file(fullPath);
    if (!file.is_open()) {
        ESP_LOGE(TAG, "Failed to open file for writing: %s", fullPath.c_str());
        return ESP_FAIL;
    }
    file << data;
    file.close();
    return ESP_OK;
}

std::vector<FileInfo> FsService::listFiles() {
    std::vector<FileInfo> files;
    DIR* dir = opendir("/storage");
    if (dir == NULL) {
        ESP_LOGE(TAG, "Failed to open directory /storage");
        return files;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        FileInfo info;
        info.name = entry->d_name;
        
        struct stat st;
        std::string fullPath = "/storage/" + std::string(entry->d_name);
        if (stat(fullPath.c_str(), &st) == 0) {
            info.size = st.st_size;
        } else {
            info.size = 0;
        }
        files.push_back(info);
    }
    closedir(dir);
    return files;
}
