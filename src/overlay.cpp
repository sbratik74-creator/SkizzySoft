// language: C++, file: src/overlay.cpp, target: Android arm64
#include <cstdio>
#include <cstdarg>
#include <unistd.h>
#include <dlfcn.h>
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

using fn_domain_get       = void*(*)();
using fn_domain_asm       = void*(*)(void*, size_t*);
using fn_asm_get_image    = void*(*)(void*);
using fn_image_get_name   = const char*(*)(void*);
using fn_class_from_name  = void*(*)(void*, const char*, const char*);
using fn_class_get_method = void*(*)(void*, const char*, int);
using fn_runtime_invoke   = void*(*)(void*, void*, void**, void**);

int main() {
    LOG("=== grid_esp start ===");
    GameMem mem;
    if (!mem.attach("com.ScarletWork.CounterFlame")) {
        LOG("attach failed");
        return 1;
    }
    LOG("attached pid=%d il2cpp=%lx", mem.pid, mem.il2cpp_base);

    // Разрешаем символы из libil2cpp.so
    void* h = dlopen("libil2cpp.so", RTLD_NOW);
    if (!h) { LOG("dlopen failed: %s", dlerror()); return 1; }

    auto domain_get       = (fn_domain_get)dlsym(h, "il2cpp_domain_get");
    auto domain_asm       = (fn_domain_asm)dlsym(h, "il2cpp_domain_get_assemblies");
    auto asm_get_image    = (fn_asm_get_image)dlsym(h, "il2cpp_assembly_get_image");
    auto image_get_name   = (fn_image_get_name)dlsym(h, "il2cpp_image_get_name");
    auto class_from_name  = (fn_class_from_name)dlsym(h, "il2cpp_class_from_name");
    auto class_get_method = (fn_class_get_method)dlsym(h, "il2cpp_class_get_method_from_name");
    auto runtime_invoke   = (fn_runtime_invoke)dlsym(h, "il2cpp_runtime_invoke");

    LOG("symbols: domain=%p class=%p invoke=%p", domain_get, class_from_name, runtime_invoke);
    if (!domain_get || !class_from_name || !runtime_invoke) {
        LOG("missing il2cpp symbols");
        return 1;
    }

    void* domain = domain_get();
    size_t n = 0;
    void** assemblies = (void**)domain_asm(domain, &n);
    LOG("assemblies=%zu", n);

    void* photon_image = nullptr;
    for (size_t i = 0; i < n; i++) {
        void* img = asm_get_image(assemblies[i]);
        const char* name = image_get_name ? image_get_name(img) : "";
        if (name && (strstr(name, "PhotonUnity") || strstr(name, "Photon"))) {
            LOG("found image: %s", name);
            photon_image = img;
            break;
        }
    }
    if (!photon_image) {
        LOG("photon image not found");
        return 1;
    }

    void* photon_network = class_from_name(photon_image, "Photon.Pun", "PhotonNetwork");
    LOG("PhotonNetwork class=%p", photon_network);
    if (!photon_network) return 1;

    void* get_player_list = class_get_method(photon_network, "get_PlayerList", 0);
    LOG("get_PlayerList method=%p", get_player_list);
    if (!get_player_list) return 1;

    void* exc = nullptr;
    void* arr = runtime_invoke(get_player_list, nullptr, nullptr, &exc);
    LOG("PlayerList arr=%p exc=%p", arr, exc);
    if (arr) {
        int len = mem.read<int>((uintptr_t)arr + 0x18);
        LOG("PlayerList len=%d", len);
        for (int i = 0; i < len && i < 16; i++) {
            uintptr_t pl = mem.read<uintptr_t>((uintptr_t)arr + 0x20 + i * 8);
            LOG("  player[%d]=%lx", i, pl);
        }
    }

    while (true) usleep(1000000);
    return 0;
}
