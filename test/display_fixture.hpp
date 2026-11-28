#ifndef DISPLAY_FIXTURE_HPP
#define DISPLAY_FIXTURE_HPP
#include "athdvlib.hpp"
#include <cstdio>
#include <cstring>
#if TARGET_PLATFORM_WIN32
#include <windows.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_DARWIN
#include <CoreGraphics/CoreGraphics.h>
#undef TRUE
#undef FALSE
#elif TARGET_PLATFORM_LINUX
#include <dirent.h>
#include <limits.h>
#endif

/* Acquire a native display independently of Aether. Linux accepts an explicit
 * connector path; otherwise prefer a connector whose EDID attribute is nonempty. */
struct DisplayFixture {
#if TARGET_PLATFORM_WIN32
    HMONITOR value;
#elif TARGET_PLATFORM_DARWIN
    CGDirectDisplayID value;
#elif TARGET_PLATFORM_LINUX
    char value[PATH_MAX];
#else
    CATALYST_BYTE value;
#endif
    CATMMLIB_POINTER data;
    CATALYST_NUINT size;
    DisplayFixture() : data(0), size(0) {}
    bool init(const char* path = 0) {
        (void) path;
#if TARGET_PLATFORM_WIN32
        POINT origin = {0, 0};
        value = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
        if (!value) return false;
#elif TARGET_PLATFORM_DARWIN
        value = CGMainDisplayID();
        if (!value) return false;
#elif TARGET_PLATFORM_LINUX
        if (path) {
            if (std::strlen(path) >= sizeof(value)) return false;
            std::strcpy(value, path);
        } else {
            DIR* dir = opendir("/sys/class/drm");
            if (!dir) return false;
            value[0] = 0;
            struct dirent* entry;
            while ((entry = readdir(dir)) != 0) {
                if (std::strlen(entry->d_name) + 21 >= sizeof(value)) continue;
                char candidate[PATH_MAX];
                std::strcpy(candidate, "/sys/class/drm/");
                std::strcat(candidate, entry->d_name);
                std::strcat(candidate, "/edid");
                FILE* file = std::fopen(candidate, "rb");
                if (!file) continue;
                int first = std::fgetc(file);
                std::fclose(file);
                candidate[std::strlen(candidate) - 5] = 0;
                if (!value[0] || first != EOF) std::strcpy(value, candidate);
                if (first != EOF) break;
            }
            closedir(dir);
            if (!value[0]) return false;
        }
        data = value; size = (CATALYST_NUINT) (std::strlen(value) + 1);
        return true;
#else
        return false;
#endif
        data = &value; size = sizeof(value);
        return true;
    }
};
#endif
