// ============================================================
//  Jxmps Big Ballers Menu — lib entry point
//  Loaded via libmain.so → dlopen from patched APK
// ============================================================

#include <jni.h>
#include <pthread.h>
#include <unistd.h>
#include <dlfcn.h>
#include <android/log.h>
#include <EGL/egl.h>

#include "il2cpp_helpers.h"
#include "hook_manager.h"
#include "menu_state.h"
#include "unity_types.h"

// Forward declarations
void initHooks();
void initMenuRenderer();
void menuUpdateLoop();

// Globals
Il2CppAPI g_il2cpp;
HookManager g_hooks;
MenuState g_menu;

bool g_initialized = false;
static pthread_t g_mainThread;

// Wait for libil2cpp.so to be loaded and initialized
static bool waitForIl2Cpp(int timeoutSeconds = 30) {
    for (int i = 0; i < timeoutSeconds * 10; i++) {
        void* handle = dlopen("libil2cpp.so", RTLD_LAZY | RTLD_NOLOAD);
        if (handle) {
            // Check if il2cpp_init is resolved (means runtime is up)
            void* initSym = dlsym(handle, "il2cpp_domain_get");
            dlclose(handle);
            if (initSym) {
                // Also check domain is valid
                auto domainGet = reinterpret_cast<Il2CppDomain*(*)()>(initSym);
                if (domainGet()) {
                    LOGI("IL2CPP runtime is ready");
                    return true;
                }
            }
        }
        usleep(100000); // 100ms
    }
    LOGE("Timed out waiting for IL2CPP");
    return false;
}

// Wait for the game to be in a usable state
static bool waitForGameReady() {
    // Wait for HandManager.Instance to be non-null
    // This means the game scene is loaded
    auto handManagerClass = g_il2cpp.findClass("", "HandManager");
    if (!handManagerClass) {
        LOGW("HandManager class not found, proceeding anyway");
        return true;
    }

    for (int i = 0; i < 300; i++) { // 30 seconds
        auto instance = g_il2cpp.getStaticField<void*>(handManagerClass, "Instance");
        if (instance && isUnityObjectValid(instance)) {
            LOGI("HandManager.Instance is ready");
            return true;
        }
        usleep(100000);
    }
    LOGW("Timed out waiting for HandManager, proceeding");
    return true;
}

// Main menu thread
static void* menuThread(void* /*arg*/) {
    LOGI("===========================================");
    LOGI("  Jxmps Big Ballers Menu v1.0");
    LOGI("  JOIN /jxmp FOR MODS");
    LOGI("===========================================");

    // Wait for IL2CPP to be ready
    if (!waitForIl2Cpp()) {
        LOGE("IL2CPP never loaded, aborting");
        return nullptr;
    }

    // Initialize IL2CPP API
    if (!g_il2cpp.init()) {
        LOGE("Failed to initialize IL2CPP API");
        return nullptr;
    }

    // Attach to IL2CPP thread
    auto domain = g_il2cpp.domain_get();
    auto thread = g_il2cpp.thread_attach(domain);

    // Wait for game scene to load
    waitForGameReady();

    // Initialize menu state
    g_menu.init();
    LOGI("Menu state initialized (%d mods, %zu sounds)",
         NUM_MODS, g_menu.sounds.size());

    // Install game hooks
    initHooks();
    LOGI("Game hooks installed");

    // Initialize ImGui renderer
    initMenuRenderer();
    LOGI("Menu renderer initialized");

    // Main update loop
    g_initialized = true;
    LOGI("Menu is LIVE. Press B to open.");

    while (g_initialized) {
        menuUpdateLoop();
        usleep(16666); // ~60fps
    }

    // Cleanup
    g_hooks.unhookAll();
    if (thread) {
        g_il2cpp.thread_detach(thread);
    }

    LOGI("Menu thread exiting");
    return nullptr;
}

// Called when lib is loaded
__attribute__((constructor))
static void libInit() {
    LOGI("libjxmps_menu.so loaded");
    pthread_create(&g_mainThread, nullptr, menuThread, nullptr);
    pthread_detach(g_mainThread);
}

// JNI_OnLoad — called by Java VM if loaded via System.loadLibrary
extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* /*reserved*/) {
    LOGI("JNI_OnLoad called");
    return JNI_VERSION_1_6;
}
