#pragma once
// ============================================================
//  Unity engine type structs for reading game data
// ============================================================

#include <cstdint>
#include <cmath>

struct Vector3 {
    float x, y, z;
    Vector3() : x(0), y(0), z(0) {}
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}

    Vector3 operator+(const Vector3& o) const { return {x+o.x, y+o.y, z+o.z}; }
    Vector3 operator-(const Vector3& o) const { return {x-o.x, y-o.y, z-o.z}; }
    Vector3 operator*(float s) const { return {x*s, y*s, z*s}; }
    float magnitude() const { return std::sqrt(x*x + y*y + z*z); }
    float sqrMagnitude() const { return x*x + y*y + z*z; }
    Vector3 normalized() const {
        float m = magnitude();
        if (m < 0.0001f) return {0,0,0};
        return {x/m, y/m, z/m};
    }

    static float Distance(const Vector3& a, const Vector3& b) {
        return (a - b).magnitude();
    }
};

struct Quaternion {
    float x, y, z, w;
    Quaternion() : x(0), y(0), z(0), w(1) {}
    Quaternion(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}

    static Quaternion identity() { return {0, 0, 0, 1}; }
};

struct Color {
    float r, g, b, a;
    Color() : r(1), g(1), b(1), a(1) {}
    Color(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
};

struct Matrix4x4 {
    float m[16];
};

// IL2CPP object header (16 bytes on 64-bit)
struct Il2CppObjectHeader {
    void* klass;
    void* monitor;
};

// IL2CPP string layout
struct Il2CppStringLayout {
    Il2CppObjectHeader header;
    int32_t length;
    char16_t chars[1]; // variable length
};

// IL2CPP array layout
struct Il2CppArrayLayout {
    Il2CppObjectHeader header;
    void* bounds;
    uintptr_t max_length;
    // elements follow
};

// Read element from IL2CPP array
template<typename T>
inline T* il2cpp_array_get(void* arr, int index) {
    if (!arr) return nullptr;
    auto* a = reinterpret_cast<Il2CppArrayLayout*>(arr);
    if (index < 0 || (uintptr_t)index >= a->max_length) return nullptr;
    return &reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(arr) + 32)[index];
}

// Get array element as pointer (for reference types)
inline void* il2cpp_array_get_ref(void* arr, int index) {
    if (!arr) return nullptr;
    auto* a = reinterpret_cast<Il2CppArrayLayout*>(arr);
    if (index < 0 || (uintptr_t)index >= a->max_length) return nullptr;
    return reinterpret_cast<void**>(reinterpret_cast<uintptr_t>(arr) + 32)[index];
}

inline int il2cpp_array_len(void* arr) {
    if (!arr) return 0;
    return (int)reinterpret_cast<Il2CppArrayLayout*>(arr)->max_length;
}

// Read UTF-16 string to std::string
inline std::string il2cpp_string_to_utf8(void* str) {
    if (!str) return "";
    auto* s = reinterpret_cast<Il2CppStringLayout*>(str);
    std::string result;
    result.reserve(s->length);
    for (int i = 0; i < s->length; i++) {
        char16_t c = s->chars[i];
        if (c < 0x80) result += (char)c;
        else result += '?';
    }
    return result;
}

// Check if a Unity object is not null (op_Implicit equivalent)
inline bool isUnityObjectValid(void* obj) {
    if (!obj) return false;
    // Check the m_CachedPtr field at offset 0x10 (after Il2CppObject header)
    uintptr_t cachedPtr = *reinterpret_cast<uintptr_t*>(
        reinterpret_cast<uintptr_t>(obj) + 0x10);
    return cachedPtr != 0;
}
