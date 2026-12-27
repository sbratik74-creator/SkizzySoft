// language: C++, file: src/overlay.cpp, target: Android arm64
#include <cstdio>
#include <cstdarg>
#include <unistd.h>
#include "memory.hpp"
#include "offsets.hpp"
#include "esp.hpp"

static FILE* g_log = nullptr;

static void LOG(const char* fmt, ...) {
    if (!g_log) {
        g_log = fopen("/data/local/tmp/cfesp.log", "a");
        if (!g_log) return;
    }
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    fprintf(g_log, "\n");
    fflush(g_log);
    va_end(ap);
}

int main() {
    LOG("=== grid_esp start ===");
    GameMem mem;
    if (!mem.attach("com.ScarletWork.CounterFlame")) {
        LOG("attach failed");
        return 1;
    }
    LOG("attached pid=%d il2cpp=%lx", mem.pid, mem.il2cpp_base);
    while (true) {
        usleep(1000000);
    }
    return 0;
}
