#ifndef HTTP_SERVICE_HPP
#define HTTP_SERVICE_HPP

#include <stdio.h>

class HttpService
{
public:
    HttpService();
    ~HttpService();

    void HelloWorldFromHttp();

    void anotherHttpLoop(int count);
};

#endif