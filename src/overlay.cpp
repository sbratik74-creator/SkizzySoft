// language: C++, file: src/overlay.cpp, target: Android arm64
#include <android/log.h>
#include <unistd.h>
#include "memory.hpp"
#include "offsets.hpp"
#include "esp.hpp"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "cfesp", __VA_ARGS__)

int main() {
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
