#pragma once

class WebServer
{
public:

    void begin();

    void update();

private:

    void setupRoutes();

};

extern WebServer webServer;