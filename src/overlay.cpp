// language: C++, file: src/overlay.cpp, target: Android arm64
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <unistd.h>
#include <elf.h>
#include "memory.hpp"
#include "offsets.hpp"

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

static uintptr_t resolve_export(GameMem& mem, uintptr_t base, const char* sym) {
    Elf64_Ehdr ehdr = mem.read<Elf64_Ehdr>(base);
    if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) {
        // поиск ELF-заголовка в первых 0x20000
        for (uintptr_t off = 0; off < 0x20000; off += 0x1000) {
            Elf64_Ehdr e = mem.read<Elf64_Ehdr>(base + off);
            if (memcmp(e.e_ident, ELFMAG, SELFMAG) == 0) { base += off; ehdr = e; break; }
        }
        if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) return 0;
    }

    uintptr_t dynsym = 0, dynstr = 0, hash = 0, gnuhash = 0;
    bool found_dyn = false;
    for (int i = 0; i < ehdr.e_phnum; i++) {
        Elf64_Phdr ph = mem.read<Elf64_Phdr>(base + ehdr.e_phoff + i * sizeof(Elf64_Phdr));
        if (ph.p_type != PT_DYNAMIC) continue;
        found_dyn = true;
        uintptr_t d = base + ph.p_vaddr;
        for (;; d += sizeof(Elf64_Dyn)) {
            Elf64_Dyn entry = mem.read<Elf64_Dyn>(d);
            if (entry.d_tag == DT_NULL) break;
            if (entry.d_tag == DT_SYMTAB) dynsym = entry.d_un.d_ptr;
            if (entry.d_tag == DT_STRTAB) dynstr = entry.d_un.d_ptr;
            if (entry.d_tag == DT_HASH)  hash = entry.d_un.d_ptr;
            if (entry.d_tag == DT_GNU_HASH) gnuhash = entry.d_un.d_ptr;
        }
        break;
    }
    if (!found_dyn || !dynsym || !dynstr) return 0;

    // нормализация: если меньше base — смещение
    if (dynsym < base) dynsym += base;
    if (dynstr < base) dynstr += base;
    if (hash && hash < base) hash += base;
    if (gnuhash && gnuhash < base) gnuhash += base;

    uint64_t nsyms = 10000;
    if (hash) nsyms = mem.read<uint32_t>(hash + 4);

    for (uint64_t i = 0; i < nsyms; i++) {
        Elf64_Sym s = mem.read<Elf64_Sym>(dynsym + i * sizeof(Elf64_Sym));
        if (s.st_name == 0) continue;
        char name[256];
        if (!mem.read_buf(dynstr + s.st_name, name, sizeof(name))) continue;
        if (strcmp(name, sym) == 0) return base + s.st_value;
    }
    return 0;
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

    auto domain_get       = (fn_domain_get)resolve_export(mem, mem.il2cpp_base, "il2cpp_domain_get");
    auto domain_asm       = (fn_domain_asm)resolve_export(mem, mem.il2cpp_base, "il2cpp_domain_get_assemblies");
    auto asm_get_image    = (fn_asm_get_image)resolve_export(mem, mem.il2cpp_base, "il2cpp_assembly_get_image");
    auto image_get_name   = (fn_image_get_name)resolve_export(mem, mem.il2cpp_base, "il2cpp_image_get_name");
    auto class_from_name  = (fn_class_from_name)resolve_export(mem, mem.il2cpp_base, "il2cpp_class_from_name");
    auto class_get_method = (fn_class_get_method)resolve_export(mem, mem.il2cpp_base, "il2cpp_class_get_method_from_name");
    auto runtime_invoke   = (fn_runtime_invoke)resolve_export(mem, mem.il2cpp_base, "il2cpp_runtime_invoke");

    LOG("symbols: domain=%p asm=%p img=%p class=%p meth=%p invoke=%p",
        domain_get, domain_asm, asm_get_image, class_from_name, class_get_method, runtime_invoke);

    if (!domain_get || !domain_asm || !asm_get_image || !class_from_name || !class_get_method || !runtime_invoke) {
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
        if (name && strstr(name, "Photon")) {
            LOG("found image: %s", name);
            photon_image = img;
            break;
        }
    }
    if (!photon_image) { LOG("photon image not found"); return 1; }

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
        for (int i = 0; i < len && i < 32; i++) {
            uintptr_t pl = mem.read<uintptr_t>((uintptr_t)arr + 0x20 + i * 8);
            LOG("  player[%d]=%lx", i, pl);
        }
    }

    while (true) usleep(1000000);
    return 0;
}
