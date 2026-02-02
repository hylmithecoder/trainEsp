#include "../include/httpService.hpp"

HttpService::HttpService(){}
HttpService::~HttpService(){}

void HttpService::HelloWorldFromHttp(){
    printf("Hello World from HTTP\n");
}

void HttpService::anotherHttpLoop(int count){
    for(int i = 0; i < count; i++){
        printf("%d Test Pakai ESP-IDF Nih\n", i);
    }
}