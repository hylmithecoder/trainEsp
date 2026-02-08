#ifndef FS_SERVICE_HPP
#define FS_SERVICE_HPP

#include "esp_err.h"
#include <string>
#include <vector>

struct FileInfo {
    std::string name;
    size_t size;
};

namespace TrainEsp {
    class FsService {
        public:
            FsService();
            ~FsService();

            esp_err_t mount();
            esp_err_t format();
            
            std::string readFile(const std::string& path);
            esp_err_t writeFile(const std::string& path, const std::string& data);
            std::vector<FileInfo> listFiles();
            
            // Helper to get total/used space
            size_t getTotalSpace();
            size_t getUsedSpace();
        };

}
#endif // FS_SERVICE_HPP
