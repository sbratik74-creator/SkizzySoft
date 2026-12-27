// language: C++, file: src/overlay.cpp, target: Android arm64
#include <cstdio>
#include <cstdarg>
#include <unistd.h>
#include "memory.hpp"
#include "offsets.hpp"
#include "esp.hpp"

static FILE* g_log = nullptr;
static void LOG(const char* fmt, ...) {
    if (!g_log) g_log = fopen("/data/local/tmp/cfesp.log", "a");
    if (!g_log) return;
    va_list ap; va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    fprintf(g_log, "\n");
    fflush(g_log);
    va_end(ap);
}

// Вызов статического метода без аргументов по RVA
using fn_void_ptr = void*(*)();

int main() {
    LOG("=== grid_esp start ===");
    GameMem mem;
    if (!mem.attach("com.ScarletWork.CounterFlame")) {
        LOG("attach failed");
        return 1;
    }
    LOG("attached pid=%d il2cpp=%lx", mem.pid, mem.il2cpp_base);

    // 1. Вызываем PhotonNetwork.get_PlayerList()
    auto get_player_list = (fn_void_ptr)(mem.il2cpp_base + cf::off::M_GET_PLAYERLIST);
    void* players_arr = nullptr;
    __builtin___clear_cache((char*)get_player_list, (char*)get_player_list + 32);
    players_arr = get_player_list();
    LOG("PlayerList ptr=%p", players_arr);
    if (!mem.ok((uintptr_t)players_arr)) {
        LOG("PlayerList null");
    } else {
        // Il2CppArray: 0x00 klass, 0x08 monitor, 0x10 bounds, 0x18 max_length, 0x20 elements
        int len = mem.read<int>((uintptr_t)players_arr + 0x18);
        LOG("PlayerList len=%d", len);
        uintptr_t elems = (uintptr_t)players_arr + 0x20;
        for (int i = 0; i < len && i < 16; i++) {
            uintptr_t pl = mem.read<uintptr_t>(elems + i * 8);
            LOG("  player[%d] = %lx", i, pl);
        }
    }

    while (true) usleep(1000000);
    return 0;
}
