#pragma once
// ============================================================
//  Inline hook engine for arm64 — trampoline-based
//  Overwrites first 16 bytes with LDR X17, [PC+8]; BR X17
//  followed by the 8-byte absolute target address.
//  Original bytes are saved into an RWX trampoline page.
// ============================================================

#include <cstdint>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <android/log.h>

#define HOOK_TAG "JxmpsHook"

struct HookInfo {
    uintptr_t target;
    uintptr_t replacement;
    uintptr_t trampoline;
    uint8_t   originalBytes[16];
    bool      installed;
};

class HookManager {
public:
    static constexpr int MAX_HOOKS = 64;
    static constexpr size_t TRAMPOLINE_SIZE = 48; // 16 original + 16 jump back + padding

    HookManager() {
        trampolinePage_ = reinterpret_cast<uint8_t*>(
            mmap(nullptr, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
        if (trampolinePage_ == MAP_FAILED) {
            __android_log_print(ANDROID_LOG_ERROR, HOOK_TAG, "Failed to allocate trampoline page");
            trampolinePage_ = nullptr;
        }
    }

    ~HookManager() {
        unhookAll();
        if (trampolinePage_) {
            munmap(trampolinePage_, 4096);
        }
    }

    // Install an inline hook. Returns pointer to trampoline (original function).
    template<typename T>
    bool hook(uintptr_t target, T replacement, T* original) {
        if (!trampolinePage_ || hookCount_ >= MAX_HOOKS) return false;

        HookInfo& h = hooks_[hookCount_];
        h.target = target;
        h.replacement = reinterpret_cast<uintptr_t>(replacement);
        h.installed = false;

        // Allocate trampoline slot
        uint8_t* tramp = trampolinePage_ + (hookCount_ * TRAMPOLINE_SIZE);
        h.trampoline = reinterpret_cast<uintptr_t>(tramp);

        // Save original bytes
        memcpy(h.originalBytes, reinterpret_cast<void*>(target), 16);

        // Build trampoline: original 16 bytes + jump back to target+16
        memcpy(tramp, h.originalBytes, 16);
        // LDR X17, [PC, #8]
        uint32_t ldr = 0x58000051; // LDR X17, #+8
        uint32_t br  = 0xD61F0220; // BR X17
        memcpy(tramp + 16, &ldr, 4);
        memcpy(tramp + 20, &br, 4);
        uintptr_t jumpBack = target + 16;
        memcpy(tramp + 24, &jumpBack, 8);

        // Set original function pointer
        *original = reinterpret_cast<T>(tramp);

        // Make target writable
        uintptr_t pageStart = target & ~(uintptr_t)(getpagesize() - 1);
        size_t len = (target + 16) - pageStart + getpagesize();
        if (mprotect(reinterpret_cast<void*>(pageStart), len,
                     PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
            __android_log_print(ANDROID_LOG_ERROR, HOOK_TAG,
                "mprotect failed for 0x%lX", target);
            return false;
        }

        // Write hook: LDR X17, [PC, #8]; BR X17; <address>
        uint8_t hookCode[16];
        memcpy(hookCode, &ldr, 4);
        memcpy(hookCode + 4, &br, 4);
        memcpy(hookCode + 8, &h.replacement, 8);
        memcpy(reinterpret_cast<void*>(target), hookCode, 16);

        // Clear instruction cache
        __builtin___clear_cache(reinterpret_cast<char*>(target),
                                reinterpret_cast<char*>(target + 16));
        __builtin___clear_cache(reinterpret_cast<char*>(tramp),
                                reinterpret_cast<char*>(tramp + 32));

        h.installed = true;
        hookCount_++;

        __android_log_print(ANDROID_LOG_INFO, HOOK_TAG,
            "Hook installed at 0x%lX -> 0x%lX (trampoline 0x%lX)",
            target, h.replacement, h.trampoline);
        return true;
    }

    void unhookAll() {
        for (int i = hookCount_ - 1; i >= 0; i--) {
            if (!hooks_[i].installed) continue;
            uintptr_t pageStart = hooks_[i].target & ~(uintptr_t)(getpagesize() - 1);
            mprotect(reinterpret_cast<void*>(pageStart),
                     getpagesize() * 2, PROT_READ | PROT_WRITE | PROT_EXEC);
            memcpy(reinterpret_cast<void*>(hooks_[i].target),
                   hooks_[i].originalBytes, 16);
            __builtin___clear_cache(
                reinterpret_cast<char*>(hooks_[i].target),
                reinterpret_cast<char*>(hooks_[i].target + 16));
            hooks_[i].installed = false;
        }
    }

private:
    HookInfo hooks_[MAX_HOOKS];
    int hookCount_ = 0;
    uint8_t* trampolinePage_ = nullptr;
};

extern HookManager g_hooks;
