#pragma once

#include <android/log.h>
#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace android_demo
{
    // Some retail devices restrict logcat. Retain a per-run trace in app-private storage.
    inline std::mutex& TraceMutex()
    {
        static std::mutex mutex;
        return mutex;
    }

    inline FILE*& TraceFile()
    {
        static FILE* file = nullptr;
        return file;
    }

    inline void SetTrace(const char* path)
    {
        std::lock_guard<std::mutex> lock(TraceMutex());
        if (TraceFile()) {
            std::fclose(TraceFile());
        }
        TraceFile() = path ? std::fopen(path, "w") : nullptr;
    }

    inline void Log(int priority, const char* format, ...) __attribute__((format(printf, 2, 3)));
    inline void Log(int priority, const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        __android_log_vprint(priority, "VulkanDemos", format, args);
        va_end(args);
#if MONKEY_DEBUG
        std::lock_guard<std::mutex> lock(TraceMutex());
        if (FILE* file = TraceFile()) {
            va_start(args, format);
            std::vfprintf(file, format, args);
            va_end(args);
            std::fputc('\n', file);
            std::fflush(file);
        }
#endif
    }
}
