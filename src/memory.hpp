// language: C++, file: src/memory.hpp, target: Android arm64
#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

struct Vec3 { float x, y, z; };

class GameMem {
public:
    int fd = -1;
    pid_t pid = 0;
    uintptr_t il2cpp_base = 0;

    bool attach(const char* pkg) {
        pid = find_pid(pkg);
        if (!pid) return false;
        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/mem", pid);
        fd = open(path, O_RDWR);
        if (fd < 0) return false;
        il2cpp_base = find_module("libil2cpp.so");
        return il2cpp_base != 0;
    }

    template<typename T>
    T read(uintptr_t a) {
        T v{};
        if (a < 0x1000) return v;
        pread64(fd, &v, sizeof(T), a);
        return v;
    }

    bool read_buf(uintptr_t a, void* out, size_t n) {
        if (a < 0x1000) return false;
        return pread64(fd, out, n, a) == (ssize_t)n;
    }

    bool ok(uintptr_t a) { return a > 0x1000 && a < 0x8000000000ULL; }

private:
    static pid_t find_pid(const char* pkg) {
        for (int p = 1; p < 65535; p++) {
            char path[64];
            snprintf(path, sizeof(path), "/proc/%d/cmdline", p);
            FILE* f = fopen(path, "r");
            if (!f) continue;
            char buf[256]{};
            fread(buf, 1, sizeof(buf) - 1, f);
            fclose(f);
            if (strstr(buf, pkg)) return p;
        }
        return 0;
    }

    uintptr_t find_module(const char* name) {
        char path[64];
        snprintf(path, sizeof(path), "/proc/%d/maps", pid);
        FILE* f = fopen(path, "r");
        if (!f) return 0;
        char line[512];
        uintptr_t base = 0;
        // берём САМЫЙ ПЕРВЫЙ маппинг — это r--p с ELF-заголовком
        while (fgets(line, sizeof(line), f)) {
            if (!strstr(line, name)) continue;
            sscanf(line, "%lx-", &base);
            break;
        }
        fclose(f);
        return base;
    }
};
