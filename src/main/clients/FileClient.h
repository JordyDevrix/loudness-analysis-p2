#pragma once
#include <cstdio>
#include <string>

class FileClient {
public:
    static FILE* getFilePointer(const std::string& filepath) {
        return fopen(filepath.c_str(), "rb");
    }
};

