#pragma once

#include "Common/Common.h"

#include <string>

class FileManager
{
public:
    static bool ReadFile(const std::string& filepath, uint8*& dataPtr, uint32& dataSize);

    static void SetShaderRoot(const std::string& root);

    static std::string GetFilePath(const std::string& filepath);

};