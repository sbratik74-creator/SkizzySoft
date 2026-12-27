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

// Резолв экспорта по имени из ELF в памяти процесса игры
static uintptr_t resolve_export(GameMem& mem, uintptr_t base, const char* sym) {
    auto ehdr = mem.read<Elf64_Ehdr>(base);
    if (memcmp(ehdr.e_ident, ELFMAG, SELFMAG) != 0) return 0;

    uintptr_t dyn_addr = base + ehdr.e_phoff;
    uintptr_t dynsym = 0, dynstr = 0, symtab_sz = 0, hash = 0;

    for (int i = 0; i < ehdr.e_phnum; i++) {
        Elf64_Phdr ph = mem.read<Elf64_Phdr>(base + ehdr.e_phoff + i * sizeof(Elf64_Phdr));
        if (ph.p_type != PT_DYNAMIC) continue;
        uintptr_t d = base + ph.p_vaddr;
        for (;; d += sizeof(Elf64_Dyn)) {
            Elf64_Dyn entry = mem.read<Elf64_Dyn>(d);
            if (entry.d_tag == DT_NULL) break;
            if (entry.d_tag == DT_SYMTAB) dynsym = base + entry.d_un.d_ptr;
            if (entry.d_tag == DT_STRTAB) dynstr = base + entry.d_un.d_ptr;
            if (entry.d_tag == DT_HASH)  hash = base + entry.d_un.d_ptr;
        }
        break;
    }
    if (!dynsym || !dynstr) return 0;

    // Размер таблицы символов: берём из DT_HASH (nchain) или грубо
    uint64_t nsyms = 0;
    if (hash) {
        uint32_t nchain = mem.read<uint32_t>(hash + 4);
        nsyms = nchain;
    } else {
        nsyms = 10000; // fallback
    }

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
    auto class_from_name  = (fn_class_from_name)resolve_export(mem, mem.il2cpp_base, "il2cpp_class_from_name");
    auto class_get_method = (fn_class_get_method)resolve_export(mem, mem.il2cpp_base, "il2cpp_class_get_method_from_name");
    auto runtime_invoke   = (fn_runtime_invoke)resolve_export(mem, mem.il2cpp_base, "il2cpp_runtime_invoke");

    LOG("symbols: domain=%p asm=%p img=%p class=%p meth=%p invoke=%p",
        domain_get, domain_asm, asm_get_image, class_from_name, class_get_method, runtime_invoke);

    if (!domain_get || !class_from_name || !runtime_invoke) {
        LOG("missing il2cpp symbols");
        return 1;
    }

    while (true) usleep(1000000);
    return 0;
}
