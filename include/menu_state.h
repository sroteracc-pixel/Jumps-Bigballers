#pragma once
// ============================================================
//  Menu state — toggles, sliders, tabs, favorites, colors
// ============================================================

#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <array>

struct AccentColor {
    const char* name;
    float r, g, b;
};

constexpr AccentColor ACCENT_PRESETS[] = {
    {"Red",    1.0f, 0.19f, 0.19f},
    {"Blue",   0.19f, 0.50f, 1.0f},
    {"Yellow", 1.0f, 0.82f, 0.19f},
    {"Green",  0.19f, 0.75f, 0.31f},
    {"Lime",   0.50f, 1.0f, 0.19f},
    {"Orange", 1.0f, 0.50f, 0.19f},
    {"Pink",   1.0f, 0.31f, 0.63f},
    {"Purple", 0.63f, 0.25f, 1.0f},
    {"White",  1.0f, 1.0f, 1.0f},
    {"Cyan",   0.19f, 0.88f, 0.88f},
    {"Gold",   1.0f, 0.72f, 0.19f},
};
constexpr int NUM_ACCENT_PRESETS = sizeof(ACCENT_PRESETS) / sizeof(ACCENT_PRESETS[0]);

enum class Tab : int {
    Settings = 0,
    Favorites,
    Enabled,
    Movement,
    Basketball,
    Exploits,
    Visuals,
    Spawning,
    Overpowered,
    Soundboard,
    Players,
    COUNT
};

inline const char* TabName(Tab t) {
    switch (t) {
        case Tab::Settings:    return "Settings";
        case Tab::Favorites:   return "Favorites";
        case Tab::Enabled:     return "Enabled";
        case Tab::Movement:    return "Movement";
        case Tab::Basketball:  return "Basketball";
        case Tab::Exploits:    return "Exploits";
        case Tab::Visuals:     return "Visuals";
        case Tab::Spawning:    return "Spawning";
        case Tab::Overpowered: return "OP";
        case Tab::Soundboard:  return "Soundboard";
        case Tab::Players:     return "Players";
        default:               return "???";
    }
}

// A single mod feature
struct ModDef {
    const char* id;
    const char* name;
    const char* sub;        // subtitle / description
    bool hasToggle;
    bool hasSlider;
    float sliderMin, sliderMax, sliderDefault;
    float sliderStep;
    Tab tab;
};

// All mod definitions
inline const ModDef ALL_MODS[] = {
    // Movement
    {"fly",        "Fly",              "Speed",       true, true, 1,  10, 5,    0.01f, Tab::Movement},
    {"speed",      "Speed boost",      "Multiplier",  true, true, 1,  10, 2.25f,0.01f, Tab::Movement},
    {"jump",       "Jump boost",       "Multiplier",  true, true, 1,  10, 2.5f, 0.01f, Tab::Movement},
    {"shot",       "Shot boost",       "Multiplier",  true, true, 1,  20, 4.0f, 0.01f, Tab::Movement},
    {"hitbox-exp", "Hitbox expander",  "Local only",  true, true, 1,  10, 1.0f, 0.01f, Tab::Movement},

    // Basketball
    {"autoaim",    "Auto aim",         "Trajectory lock", true, false, 0, 0, 0,  0, Tab::Basketball},
    {"pts-per-shot","Points per shot", "1-12",        false,true, 1,  12, 3.0f, 1.0f, Tab::Basketball},
    {"hoop-hitbox","Hoop hitbox",      "Uniform scale",true, true, 1,  10, 1.0f, 0.01f, Tab::Basketball},

    // Exploits
    {"size",       "Size changer",     "Player scale",true, true, 1, 100, 1.0f, 0.1f,  Tab::Exploits},
    {"tp-ball-gun","TP ball gun",      "Laser -> hand",true, false, 0,0,0, 0,   Tab::Exploits},
    {"fling-gun",  "Fling ball gun",   "Fling power", true, true, 5, 100, 20,  1.0f,  Tab::Exploits},
    {"fling-all",  "Fling all balls",  "Lobby power", true, true, 5, 250, 50,  1.0f,  Tab::Exploits},

    // Visuals
    {"ball-esp",   "Ball ESP",         "Highlight all",true, false, 0,0,0, 0,  Tab::Visuals},
    {"p-tracers",  "Player tracers",   "Lines to players",true,false,0,0,0,0,  Tab::Visuals},
    {"b-tracers",  "Ball tracers",     "Lines to balls",true,false,0,0,0,0,    Tab::Visuals},

    // Spawning
    {"unlock-all", "Unlock all items", "",            true, false, 0,0,0, 0,   Tab::Spawning},
    {"unlock-dev", "Unlock all dev items","",         true, false, 0,0,0, 0,   Tab::Spawning},
    {"score-fx",   "All score effects","On shot",     true, false, 0,0,0, 0,   Tab::Spawning},
    {"titles",     "Unlock all titles","",            true, false, 0,0,0, 0,   Tab::Spawning},

    // OP
    {"orbit-me",   "Orbit balls on me","All balls",   true, false, 0,0,0, 0,  Tab::Overpowered},
    {"orbit-gun",  "Orbit gun",        "Aim at player",true,false, 0,0,0, 0,  Tab::Overpowered},
    {"freeze-balls","Freeze all balls","Balls vanish", true, false, 0,0,0, 0,  Tab::Overpowered},
};
constexpr int NUM_MODS = sizeof(ALL_MODS) / sizeof(ALL_MODS[0]);

struct MenuState {
    // Current tab
    Tab activeTab = Tab::Movement;

    // Toggle states per mod id
    std::map<std::string, bool> toggles;

    // Slider values per mod id
    std::map<std::string, float> sliderValues;

    // Favorites set (mod ids)
    std::set<std::string> favorites;

    // Accent color
    float accentR = 1.0f, accentG = 0.19f, accentB = 0.19f;
    int accentPresetIndex = 0;
    float customR = 255, customG = 48, customB = 48;

    // Auto aim sub-settings
    float autoAimArc = 50.0f;
    float autoAimSmoothness = 0.0f; // 0 = auto green, 100 = no assist
    // Keybind: 0 = always on, 1 = right trigger hold, 2 = left trigger hold,
    //          3 = right grip hold, 4 = left grip hold, 5 = A button hold, 6 = X button hold
    int autoAimKeybind = 0;
    bool autoAimHeld = false; // true when the activation button is currently held

    // Menu open state
    bool isOpen = false;
    float openAnimation = 0.0f; // 0 = closed, 1 = fully open

    // Cursor position (normalized 0-1 within menu panel)
    float cursorX = 0.5f, cursorY = 0.5f;

    // Scroll offset per tab
    std::map<Tab, float> scrollOffsets;

    // Player list (populated at runtime)
    struct PlayerInfo {
        std::string name;
        void* networkPlayerPtr = nullptr;
        bool expanded = false;
    };
    std::vector<PlayerInfo> players;

    // Sound list
    struct SoundEntry {
        std::string name;
        std::string path;
        bool isPlaying = false;
    };
    std::vector<SoundEntry> sounds;

    // Level increase buttons
    static constexpr int LEVEL_AMOUNTS[] = {1, 5, 10, 25, 50, 100};

    void init() {
        // Set default toggle/slider values from mod defs
        for (int i = 0; i < NUM_MODS; i++) {
            toggles[ALL_MODS[i].id] = false;
            if (ALL_MODS[i].hasSlider) {
                sliderValues[ALL_MODS[i].id] = ALL_MODS[i].sliderDefault;
            }
        }

        // Built-in sounds
        const char* builtinSounds[] = {
            "1TAP", "Big Dick Randy", "Bruh Moment", "Femboy Friday",
            "For My Girl Remix", "IDK", "Im a Chud", "Ransom"
        };
        for (auto& s : builtinSounds) {
            sounds.push_back({s, std::string("/data/data/com.dogelabs.bigballersbasketball/files/jxmps_sounds/") + s + ".mp3", false});
        }
    }

    bool isEnabled(const char* id) const {
        auto it = toggles.find(id);
        return it != toggles.end() && it->second;
    }

    float getSlider(const char* id) const {
        auto it = sliderValues.find(id);
        if (it != sliderValues.end()) return it->second;
        return 0.0f;
    }

    bool isFavorite(const char* id) const {
        return favorites.count(id) > 0;
    }

    void toggleMod(const char* id) {
        toggles[id] = !toggles[id];
    }

    void toggleFavorite(const char* id) {
        if (favorites.count(id)) favorites.erase(id);
        else favorites.insert(id);
    }

    // Get all enabled mod ids
    std::vector<const ModDef*> getEnabledMods() const {
        std::vector<const ModDef*> result;
        for (int i = 0; i < NUM_MODS; i++) {
            if (isEnabled(ALL_MODS[i].id)) {
                result.push_back(&ALL_MODS[i]);
            }
        }
        return result;
    }

    // Get favorite mods
    std::vector<const ModDef*> getFavoriteMods() const {
        std::vector<const ModDef*> result;
        for (int i = 0; i < NUM_MODS; i++) {
            if (isFavorite(ALL_MODS[i].id)) {
                result.push_back(&ALL_MODS[i]);
            }
        }
        return result;
    }

    // Get mods for a tab
    std::vector<const ModDef*> getModsForTab(Tab t) const {
        std::vector<const ModDef*> result;
        for (int i = 0; i < NUM_MODS; i++) {
            if (ALL_MODS[i].tab == t) {
                result.push_back(&ALL_MODS[i]);
            }
        }
        return result;
    }
};

// Global menu state
extern MenuState g_menu;
