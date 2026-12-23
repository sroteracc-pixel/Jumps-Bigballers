#pragma once
// ============================================================
//  IL2CPP runtime helpers — resolve classes, fields, methods
//  at runtime from libil2cpp.so exports.
// ============================================================

#include <cstdint>
#include <string>
#include <dlfcn.h>
#include <android/log.h>

#define LOG_TAG "JxmpsMenu"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)

// IL2CPP types (opaque pointers)
typedef void  Il2CppDomain;
typedef void  Il2CppAssembly;
typedef void  Il2CppImage;
typedef void  Il2CppClass;
typedef void  Il2CppMethodInfo;
typedef void  Il2CppFieldInfo;
typedef void  Il2CppObject;
typedef void  Il2CppString;
typedef void  Il2CppArray;
typedef void  Il2CppType;
typedef void  Il2CppThread;

// IL2CPP function pointer types
typedef Il2CppDomain*    (*il2cpp_domain_get_t)();
typedef Il2CppThread*    (*il2cpp_thread_attach_t)(Il2CppDomain*);
typedef void             (*il2cpp_thread_detach_t)(Il2CppThread*);
typedef const Il2CppAssembly** (*il2cpp_domain_get_assemblies_t)(Il2CppDomain*, size_t*);
typedef Il2CppImage*     (*il2cpp_assembly_get_image_t)(const Il2CppAssembly*);
typedef Il2CppClass*     (*il2cpp_class_from_name_t)(Il2CppImage*, const char*, const char*);
typedef const Il2CppMethodInfo* (*il2cpp_class_get_method_from_name_t)(Il2CppClass*, const char*, int);
typedef Il2CppFieldInfo* (*il2cpp_class_get_field_from_name_t)(Il2CppClass*, const char*);
typedef void*            (*il2cpp_field_get_value_t)(Il2CppObject*, Il2CppFieldInfo*, void*);
typedef void             (*il2cpp_field_set_value_t)(Il2CppObject*, Il2CppFieldInfo*, void*);
typedef void*            (*il2cpp_field_get_value_object_t)(Il2CppFieldInfo*, Il2CppObject*);
typedef void*            (*il2cpp_class_get_static_field_data_t)(Il2CppClass*);
typedef Il2CppString*    (*il2cpp_string_new_t)(const char*);
typedef char*            (*il2cpp_string_chars_t)(Il2CppString*);
typedef Il2CppObject*    (*il2cpp_runtime_invoke_t)(const Il2CppMethodInfo*, void*, void**, void**);
typedef Il2CppClass*     (*il2cpp_object_get_class_t)(Il2CppObject*);
typedef const char*      (*il2cpp_class_get_name_t)(Il2CppClass*);
typedef Il2CppType*      (*il2cpp_class_get_type_t)(Il2CppClass*);
typedef Il2CppClass*     (*il2cpp_type_get_class_or_element_class_t)(Il2CppType*);
typedef Il2CppArray*     (*il2cpp_array_new_t)(Il2CppClass*, size_t);
typedef size_t           (*il2cpp_array_length_t)(Il2CppArray*);
typedef void*            (*il2cpp_resolve_icall_t)(const char*);
typedef size_t           (*il2cpp_field_get_offset_t)(Il2CppFieldInfo*);
typedef const Il2CppMethodInfo* (*il2cpp_class_get_methods_t)(Il2CppClass*, void**);
typedef const char*      (*il2cpp_method_get_name_t)(const Il2CppMethodInfo*);
typedef uint8_t          (*il2cpp_method_get_param_count_t)(const Il2CppMethodInfo*);

struct Il2CppAPI {
    il2cpp_domain_get_t                      domain_get;
    il2cpp_thread_attach_t                   thread_attach;
    il2cpp_thread_detach_t                   thread_detach;
    il2cpp_domain_get_assemblies_t           domain_get_assemblies;
    il2cpp_assembly_get_image_t              assembly_get_image;
    il2cpp_class_from_name_t                 class_from_name;
    il2cpp_class_get_method_from_name_t      class_get_method_from_name;
    il2cpp_class_get_field_from_name_t       class_get_field_from_name;
    il2cpp_field_get_value_t                 field_get_value;
    il2cpp_field_set_value_t                 field_set_value;
    il2cpp_field_get_value_object_t          field_get_value_object;
    il2cpp_class_get_static_field_data_t     class_get_static_field_data;
    il2cpp_string_new_t                      string_new;
    il2cpp_string_chars_t                    string_chars;
    il2cpp_runtime_invoke_t                  runtime_invoke;
    il2cpp_object_get_class_t                object_get_class;
    il2cpp_class_get_name_t                  class_get_name;
    il2cpp_class_get_type_t                  class_get_type;
    il2cpp_type_get_class_or_element_class_t type_get_class;
    il2cpp_array_new_t                       array_new;
    il2cpp_array_length_t                    array_length;
    il2cpp_resolve_icall_t                   resolve_icall;
    il2cpp_field_get_offset_t                field_get_offset;
    il2cpp_class_get_methods_t               class_get_methods;
    il2cpp_method_get_name_t                 method_get_name;
    il2cpp_method_get_param_count_t          method_get_param_count;

    void* il2cppHandle = nullptr;
    uintptr_t il2cppBase = 0;
    bool initialized = false;

    bool init() {
        il2cppHandle = dlopen("libil2cpp.so", RTLD_LAZY);
        if (!il2cppHandle) {
            LOGE("Failed to open libil2cpp.so: %s", dlerror());
            return false;
        }

        // Get base address
        Dl_info info;
        if (dladdr(dlsym(il2cppHandle, "il2cpp_init"), &info)) {
            il2cppBase = reinterpret_cast<uintptr_t>(info.dli_fbase);
        }

#define LOAD_SYM(name) \
        name = reinterpret_cast<il2cpp_##name##_t>(dlsym(il2cppHandle, "il2cpp_" #name)); \
        if (!name) LOGW("Missing il2cpp_%s", #name);

        LOAD_SYM(domain_get)
        LOAD_SYM(thread_attach)
        LOAD_SYM(thread_detach)
        LOAD_SYM(domain_get_assemblies)
        LOAD_SYM(assembly_get_image)
        LOAD_SYM(class_from_name)
        LOAD_SYM(class_get_method_from_name)
        LOAD_SYM(class_get_field_from_name)
        LOAD_SYM(field_get_value)
        LOAD_SYM(field_set_value)
        LOAD_SYM(field_get_value_object)
        LOAD_SYM(class_get_static_field_data)
        LOAD_SYM(string_new)
        LOAD_SYM(string_chars)
        LOAD_SYM(runtime_invoke)
        LOAD_SYM(object_get_class)
        LOAD_SYM(class_get_name)
        LOAD_SYM(class_get_type)
        LOAD_SYM(resolve_icall)
        LOAD_SYM(field_get_offset)
        LOAD_SYM(class_get_methods)
        LOAD_SYM(method_get_name)
        LOAD_SYM(method_get_param_count)

        // These might have different export names
        type_get_class = reinterpret_cast<il2cpp_type_get_class_or_element_class_t>(
            dlsym(il2cppHandle, "il2cpp_type_get_class_or_element_class"));
        array_new = reinterpret_cast<il2cpp_array_new_t>(
            dlsym(il2cppHandle, "il2cpp_array_new"));
        array_length = reinterpret_cast<il2cpp_array_length_t>(
            dlsym(il2cppHandle, "il2cpp_array_length"));

#undef LOAD_SYM

        initialized = true;
        LOGI("IL2CPP API initialized. Base: 0x%lX", il2cppBase);
        return true;
    }

    // Resolve an RVA to a function pointer
    template<typename T>
    T resolve(uintptr_t rva) {
        if (rva == 0 || rva == 0xDEAD) return nullptr;
        return reinterpret_cast<T>(il2cppBase + rva);
    }

    // Find an image by assembly name
    Il2CppImage* findImage(const char* assemblyName) {
        auto domain = domain_get();
        if (!domain) return nullptr;
        size_t count = 0;
        auto assemblies = domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; i++) {
            auto image = assembly_get_image(assemblies[i]);
            if (!image) continue;
            // Compare name — the image stores the assembly name
            // We use class_from_name to test if a known class exists
            // as a proxy for finding the right image
        }
        return nullptr; // Caller should use class_from_name with known namespace
    }

    // Get a class from assembly
    Il2CppClass* findClass(const char* namespaze, const char* className) {
        auto domain = domain_get();
        if (!domain) return nullptr;
        size_t count = 0;
        auto assemblies = domain_get_assemblies(domain, &count);
        for (size_t i = 0; i < count; i++) {
            auto image = assembly_get_image(assemblies[i]);
            if (!image) continue;
            auto klass = class_from_name(image, namespaze, className);
            if (klass) return klass;
        }
        LOGW("Class not found: %s.%s", namespaze, className);
        return nullptr;
    }

    // Get static instance field value
    template<typename T>
    T getStaticField(Il2CppClass* klass, const char* fieldName) {
        if (!klass) return nullptr;
        auto field = class_get_field_from_name(klass, fieldName);
        if (!field) return nullptr;
        auto staticData = class_get_static_field_data(klass);
        if (!staticData) return nullptr;
        auto offset = field_get_offset(field);
        return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(staticData) + offset);
    }

    // Read a field from an object
    template<typename T>
    T readField(void* obj, uintptr_t offset) {
        if (!obj || offset == 0xDEAD) return T{};
        return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(obj) + offset);
    }

    // Write a field on an object
    template<typename T>
    void writeField(void* obj, uintptr_t offset, T value) {
        if (!obj || offset == 0xDEAD) return;
        *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(obj) + offset) = value;
    }

    // Invoke a method with no args
    Il2CppObject* invoke(const Il2CppMethodInfo* method, void* obj) {
        if (!method) return nullptr;
        Il2CppObject* exc = nullptr;
        return runtime_invoke(method, obj, nullptr, &exc);
    }

    // Invoke with args
    Il2CppObject* invoke(const Il2CppMethodInfo* method, void* obj, void** args) {
        if (!method) return nullptr;
        Il2CppObject* exc = nullptr;
        return runtime_invoke(method, obj, args, &exc);
    }
};

// Global API instance
extern Il2CppAPI g_il2cpp;
