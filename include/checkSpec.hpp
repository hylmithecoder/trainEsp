#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include <iostream>
#include "sdkconfig.h"
#include <stdio.h>
#include "esp_system.h"

using std::cout;
using std::endl;
using namespace std;

namespace TrainEsp {
    class CheckSpec {
        public:
            CheckSpec(){ checkChip();};
            void testLooping(int count);
            ~CheckSpec(){ printf("Close check");};
        private:
            void checkChip();
    };
}