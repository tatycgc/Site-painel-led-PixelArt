#pragma once

class FileSystem
{
public:

    bool begin();

    void update();

    bool ready();

private:

    bool mounted = false;
};

extern FileSystem fileSystem;