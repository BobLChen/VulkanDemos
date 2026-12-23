#include "Common/Common.h"
#include "Common/Log.h"
#include "Launch/Launch.h"

#include "Application/Windows/WinWindow.h"

#include <stdio.h>
#include <string>
#include <vector>

#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
    g_HInstance = hInstance;

    std::vector<std::string> cmdLine;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) {
        return 1;
    }
    for (int i = 0; i < argc; ++i)
    {
        const int size = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        if (!size) {
            LocalFree(argv);
            return 1;
        }
        std::string value(size, '\0');
        WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, &value[0], size, nullptr, nullptr);
        value.pop_back();
        cmdLine.push_back(value);
    }
    LocalFree(argv);
    return GuardedMain(cmdLine);
}
