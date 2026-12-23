#include "Common/Log.h"

#include "Engine.h"
#include "FileManager.h"

#if PLATFORM_WINDOWS

#elif PLATFORM_MAC

#elif PLATFORM_IOS

#elif PLATFORM_LINUX

#elif PLATFORM_ANDROID
    #include "Application/Android/AndroidWindow.h"
#endif

static std::string shaderRoot;

void FileManager::SetShaderRoot(const std::string& root)
{
    shaderRoot = root;
}

std::string FileManager::GetFilePath(const std::string& filepath)
{
    static const std::string prefix = "assets/shaders/";
    if (!shaderRoot.empty() && filepath.compare(0, prefix.size(), prefix) == 0) {
        return shaderRoot + "/" + filepath.substr(prefix.size());
    }
#if defined (DEMO_RES_PATH)
    return DEMO_RES_PATH + filepath;
#else
    return Engine::Get()->GetAppPath() + filepath;
#endif
}

bool FileManager::ReadFile(const std::string& filepath, uint8*& dataPtr, uint32& dataSize)
{
    std::string finalPath = FileManager::GetFilePath(filepath);

#if PLATFORM_ANDROID

    // AGP's GLSL compiler and packaged precompiled shaders share the shaders/ directory.
    if (finalPath.compare(0, 15, "assets/shaders/") == 0) {
        finalPath.erase(0, 7);
    }
    AAsset* asset = AAssetManager_open(g_AndroidApp->activity->assetManager, finalPath.c_str(), AASSET_MODE_STREAMING);
    dataSize = 0;
    dataPtr = nullptr;
    if (!asset) {
        MLOGE("Missing APK asset: %s", finalPath.c_str());
        return false;
    }
    const off64_t size = AAsset_getLength64(asset);
    if (size <= 0 || size > INT32_MAX) {
        AAsset_close(asset);
        return false;
    }
    dataPtr = new uint8[static_cast<size_t>(size)];
    while (dataSize < size) {
        const int count = AAsset_read(asset, dataPtr + dataSize, size - dataSize);
        if (count <= 0) {
            AAsset_close(asset);
            delete[] dataPtr;
            dataPtr = nullptr;
            dataSize = 0;
            return false;
        }
        dataSize += static_cast<uint32>(count);
    }
    AAsset_close(asset);

#else

    FILE* file = fopen(finalPath.c_str(), "rb");
    if (!file)
    {
        MLOGE("File not found :%s", filepath.c_str());
        return false;
    }

    fseek(file, 0, SEEK_END);
    dataSize = (uint32)ftell(file);
    fseek(file, 0, SEEK_SET);

    if (dataSize <= 0)
    {
        fclose(file);
        MLOGE("File has no data :%s", filepath.c_str());
        return false;
    }

    dataPtr = new uint8[dataSize];
    fread(dataPtr, 1, dataSize, file);
    fclose(file);

#endif

    return true;
}
