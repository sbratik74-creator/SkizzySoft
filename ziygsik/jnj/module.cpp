// language: C++, file: ziigsk/jni/module.cpp, target: Android arm64
// Self-contained Zygisk module (no external zygisk.hpp needed)
#include <jni.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>

// --- Zygisk ABI (from Dr-TSNG/ZygiskNext, public ABI v4/v5 compatible) ---
namespace zygisk {
struct Api;
struct ModuleBase {
    virtual void onLoad(Api* api, JNIEnv* env) = 0;
    virtual void preAppSpecialize(void* args) {}
    virtual void postAppSpecialize(const void* args) {}
    virtual void preNativeForkAndSpecialize(void* args) {}
    virtual void postNativeForkAndSpecialize() {}
    virtual void preServerSpecialize(void* args) {}
    virtual void postServerSpecialize(const void* args) {}
    virtual ~ModuleBase() = default;
};

struct AppSpecializeArgs {
    jstring nice_name;
    jstring app_data_dir;
    jint uid;
    jint gid;
    jintArray gids;
    jint runtime_flags;
    jobjectArray rlimits;
    jint mount_external;
    jstring se_info;
    jstring nice_name_raw;
    jstring instruction_set;
    jstring app_data_dir_raw;
    jint is_top_app;
};

struct Api {
    void (*setOption)(Api*, int);
    void (*hookJniNativeMethods)(Api*, const char*, JNINativeMethod*, int);
    void (*pltHookRegister)(Api*, const char*, const char*, void*, void**);
    void (*pltHookCommit)(Api*);
    int (*connectCompanion)(Api*);
    void (*setCompanionSocket)(Api*, int);
    int (*getModuleDir)(Api*);
    void (*setOptionCompat)(Api*, int);
    void (*getModuleDirCompat)(Api*, ...);
};
} // namespace zygisk

static void log_msg(const char* fmt, ...) {
    FILE* f = fopen("/data/local/tmp/zygisk_test.log", "a");
    if (!f) return;
    va_list ap; va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    fprintf(f, "\n");
    fflush(f);
    va_end(ap);
    fclose(f);
}

class CfModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api* api, JNIEnv* env) override {
        this->api = api;
        this->env = env;
    }

    void postAppSpecialize(const void* args_raw) override {
        auto* args = (const zygisk::AppSpecializeArgs*)args_raw;
        const char* pkg = env->GetStringUTFChars(args->nice_name, nullptr);
        log_msg("postAppSpecialize pkg=%s", pkg ? pkg : "(null)");
        if (pkg && strcmp(pkg, "com.ScarletWork.CounterFlame") == 0) {
            log_msg("=== CounterFlame detected, injecting ===");
            void* h = dlopen("libil2cpp.so", RTLD_NOW);
            log_msg("dlopen libil2cpp.so = %p (err=%s)", h, h ? "ok" : dlerror());
            if (h) {
                void* p = dlsym(h, "il2cpp_domain_get");
                log_msg("il2cpp_domain_get = %p", p);
                void* p2 = dlsym(h, "il2cpp_class_from_name");
                log_msg("il2cpp_class_from_name = %p", p2);
                void* p3 = dlsym(h, "il2cpp_runtime_invoke");
                log_msg("il2cpp_runtime_invoke = %p", p3);
            }
        }
        if (pkg) env->ReleaseStringUTFChars(args->nice_name, pkg);
    }

private:
    zygisk::Api* api = nullptr;
    JNIEnv* env = nullptr;
};

// Zygisk module registration (companion/entry exported by symbol)
extern "C" __attribute__((visibility("default")))
void zygisk_module_entry(zygisk::Api* api, JNIEnv* env) {
    static CfModule mod;
    mod.onLoad(api, env);
}
