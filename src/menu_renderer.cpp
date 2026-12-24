// ============================================================
//  Jxmps Big Ballers Menu — ImGui renderer
//  DNA helix, mouse cursor, tabs, all controls
//  Renders via OpenGL ES overlay on the VR compositor
// ============================================================

#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "menu_state.h"
#include "il2cpp_helpers.h"
#include "unity_types.h"
#include <cmath>
#include <string>
#include <algorithm>

// From main.cpp
extern MenuState g_menu;

// Forward declarations from hooks.cpp
void enumeratePlayers();
void teleportToPlayer(void* targetPlayer);
void blindPlayer(void* targetPlayer);
void orbitBallsOnPlayer(void* targetPlayer, float time);
void disconnectFromLobby();
void increaseLevel(int amount);

// ---- DNA Helix state ----
static float dnaTime = 0.0f;

// ---- Helper: accent color as ImVec4 ----
static ImVec4 accent() {
    return ImVec4(g_menu.accentR, g_menu.accentG, g_menu.accentB, 1.0f);
}

static ImVec4 accentDim(float alpha = 0.5f) {
    return ImVec4(g_menu.accentR, g_menu.accentG, g_menu.accentB, alpha);
}

static ImU32 accentU32(float alpha = 1.0f) {
    return IM_COL32(
        (int)(g_menu.accentR * 255),
        (int)(g_menu.accentG * 255),
        (int)(g_menu.accentB * 255),
        (int)(alpha * 255));
}

// ============================================================
//  DNA HELIX RENDERER
// ============================================================
static void drawDNAHelix(ImDrawList* dl, ImVec2 menuPos, ImVec2 menuSize) {
    dnaTime += 0.018f;
    float cx = menuPos.x + menuSize.x * 0.5f;
    int nodes = 32;
    float spacing = menuSize.y / (float)(nodes - 1);
    float amp = 28.0f;

    ImVec2 cursor = ImGui::GetMousePos();
    float cursorLocalX = cursor.x - menuPos.x;
    float cursorLocalY = cursor.y - menuPos.y;

    for (int i = 0; i < nodes; i++) {
        float y = menuPos.y + i * spacing;
        float dy = y - cursor.y;
        float dx = cx - cursor.x;
        float dist = std::sqrt(dy * dy + dx * dx * 0.3f);
        float inf = std::max(0.0f, 1.0f - dist / 140.0f);

        float w = dnaTime + i * 0.32f;
        float pull = inf * 0.35f;
        float cursorPullX = (cursor.x - cx) * pull;
        float cursorPullY = (cursor.y - y) * pull * 0.08f;
        float xOff = std::sin(w) * amp * (1.0f + inf * 0.5f);

        float x1 = cx + xOff + cursorPullX;
        float x2 = cx - xOff + cursorPullX;
        float y1 = y + cursorPullY;

        // Draw connecting lines to previous node
        if (i > 0) {
            float py = menuPos.y + (i - 1) * spacing;
            float pw = dnaTime + (i - 1) * 0.32f;
            float pDist = std::sqrt((py - cursor.y) * (py - cursor.y) + (cx - cursor.x) * (cx - cursor.x) * 0.3f);
            float pInf = std::max(0.0f, 1.0f - pDist / 140.0f);
            float pPull = pInf * 0.35f;
            float pCX = (cursor.x - cx) * pPull;
            float pCY = (cursor.y - py) * pPull * 0.08f;
            float pxOff = std::sin(pw) * amp * (1.0f + pInf * 0.5f);

            float px1 = cx + pxOff + pCX;
            float px2 = cx - pxOff + pCX;
            float py1 = py + pCY;

            float lineAlpha = 0.06f + inf * 0.18f;
            float lineWidth = 1.0f + inf;

            dl->AddLine(ImVec2(px1, py1), ImVec2(x1, y1),
                        accentU32(lineAlpha), lineWidth);
            dl->AddLine(ImVec2(px2, py1), ImVec2(x2, y1),
                        accentU32(lineAlpha), lineWidth);
        }

        // Cross-links every 2 nodes
        if (i % 2 == 0) {
            dl->AddLine(ImVec2(x1, y1), ImVec2(x2, y1),
                        accentU32(0.03f + inf * 0.08f), 0.5f);
        }

        // Draw nodes
        float r = 2.0f + inf * 3.0f;
        dl->AddCircleFilled(ImVec2(x1, y1), r,
                            accentU32(0.12f + inf * 0.5f));
        dl->AddCircleFilled(ImVec2(x2, y1), r,
                            accentU32(0.08f + inf * 0.4f));

        // Glow on close nodes
        if (inf > 0.5f) {
            dl->AddCircleFilled(ImVec2(x1, y1), r + 4,
                                accentU32((inf - 0.5f) * 0.15f));
            dl->AddCircleFilled(ImVec2(x2, y1), r + 4,
                                accentU32((inf - 0.5f) * 0.12f));
        }
    }
}

// ============================================================
//  CUSTOM CURSOR (mouse arrow shape)
// ============================================================
static void drawCursor(ImDrawList* dl) {
    ImVec2 pos = ImGui::GetMousePos();

    // Arrow cursor shape
    ImVec2 p0 = pos;
    ImVec2 p1 = ImVec2(pos.x, pos.y + 18);
    ImVec2 p2 = ImVec2(pos.x + 5, pos.y + 14);
    ImVec2 p3 = ImVec2(pos.x + 9, pos.y + 21);
    ImVec2 p4 = ImVec2(pos.x + 12, pos.y + 19);
    ImVec2 p5 = ImVec2(pos.x + 8, pos.y + 12);
    ImVec2 p6 = ImVec2(pos.x + 14, pos.y + 12);

    // Fill
    dl->AddTriangleFilled(p0, p1, p6, accentU32(1.0f));
    dl->AddTriangleFilled(p1, p2, p6, accentU32(1.0f));

    // Outline
    dl->AddLine(p0, p1, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p1, p2, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p2, p3, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p3, p4, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p4, p5, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p5, p6, IM_COL32(0, 0, 0, 200), 1.5f);
    dl->AddLine(p6, p0, IM_COL32(0, 0, 0, 200), 1.5f);

    // Outer ring
    dl->AddCircle(pos, 18, accentU32(0.2f), 24, 1.0f);
}

// ============================================================
//  MOD ROW WIDGET
// ============================================================
static void drawModRow(const ModDef* mod) {
    ImGui::PushID(mod->id);

    float width = ImGui::GetContentRegionAvail().x;
    ImVec2 rowStart = ImGui::GetCursorScreenPos();
    float rowHeight = mod->hasSlider ? 58.0f : 38.0f;

    // Background
    ImDrawList* dl = ImGui::GetWindowDrawList();
    bool hovered = ImGui::IsMouseHoveringRect(rowStart,
        ImVec2(rowStart.x + width, rowStart.y + rowHeight));

    ImU32 bgColor = hovered ? IM_COL32(21, 21, 21, 255) : IM_COL32(17, 17, 17, 255);
    ImU32 borderColor = hovered ? accentU32(0.2f) : IM_COL32(26, 26, 26, 255);

    dl->AddRectFilled(rowStart,
        ImVec2(rowStart.x + width, rowStart.y + rowHeight),
        bgColor, 8.0f);
    dl->AddRect(rowStart,
        ImVec2(rowStart.x + width, rowStart.y + rowHeight),
        borderColor, 8.0f, 0, 1.0f);

    ImGui::SetCursorScreenPos(ImVec2(rowStart.x + 8, rowStart.y + 4));

    // Star button
    bool isFav = g_menu.isFavorite(mod->id);
    if (isFav) ImGui::PushStyleColor(ImGuiCol_Text, accent());
    else ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.16f, 0.16f, 0.16f, 1.0f));

    char starLabel[32];
    snprintf(starLabel, sizeof(starLabel), "*##star_%s", mod->id);
    if (ImGui::SmallButton(starLabel)) {
        g_menu.toggleFavorite(mod->id);
    }
    ImGui::PopStyleColor();

    ImGui::SameLine();

    // Mod name
    ImGui::TextColored(ImVec4(0.87f, 0.87f, 0.87f, 1.0f), "%s", mod->name);
    if (mod->sub && mod->sub[0]) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "%s", mod->sub);
    }

    // Toggle on the right side
    if (mod->hasToggle) {
        float toggleX = rowStart.x + width - 42;
        float toggleY = rowStart.y + 8;
        bool isOn = g_menu.isEnabled(mod->id);

        ImVec2 togglePos(toggleX, toggleY);
        ImVec2 toggleEnd(toggleX + 32, toggleY + 17);

        dl->AddRectFilled(togglePos, toggleEnd,
            isOn ? accentU32(1.0f) : IM_COL32(34, 34, 34, 255), 9.0f);

        float dotX = isOn ? (toggleX + 19) : (toggleX + 4);
        dl->AddCircleFilled(ImVec2(dotX, toggleY + 8.5f), 6.5f,
            IM_COL32(255, 255, 255, 255));

        // Click detection
        ImGui::SetCursorScreenPos(togglePos);
        ImGui::InvisibleButton("toggle", ImVec2(32, 17));
        if (ImGui::IsItemClicked()) {
            g_menu.toggleMod(mod->id);
        }
    }

    // Slider
    if (mod->hasSlider) {
        ImGui::SetCursorScreenPos(ImVec2(rowStart.x + 30, rowStart.y + 28));
        ImGui::PushItemWidth(width - 100);
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent());
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f, 0.1f, 0.1f, 1.0f));

        float val = g_menu.getSlider(mod->id);
        char sliderLabel[64];
        snprintf(sliderLabel, sizeof(sliderLabel), "##sl_%s", mod->id);
        if (ImGui::SliderFloat(sliderLabel, &val, mod->sliderMin, mod->sliderMax, "%.2f")) {
            g_menu.sliderValues[mod->id] = val;
        }
        ImGui::PopStyleColor(2);
        ImGui::PopItemWidth();

        // Manual input box
        ImGui::SameLine();
        ImGui::PushItemWidth(48);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.08f, 0.08f, 0.08f, 1.0f));
        char inputLabel[64];
        snprintf(inputLabel, sizeof(inputLabel), "##in_%s", mod->id);
        if (ImGui::InputFloat(inputLabel, &val, 0, 0, "%.2f")) {
            val = std::clamp(val, mod->sliderMin, mod->sliderMax);
            g_menu.sliderValues[mod->id] = val;
        }
        ImGui::PopStyleColor();
        ImGui::PopItemWidth();
    }

    // Advance cursor past the row
    ImGui::SetCursorScreenPos(ImVec2(rowStart.x, rowStart.y + rowHeight + 4));
    ImGui::PopID();
}

// ============================================================
//  TAB CONTENT RENDERERS
// ============================================================

static void drawSettingsTab() {
    ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "ACCENT COLOR");
    ImGui::Spacing();

    // Color presets
    for (int i = 0; i < NUM_ACCENT_PRESETS; i++) {
        const auto& p = ACCENT_PRESETS[i];
        ImGui::PushID(i);
        bool selected = (g_menu.accentPresetIndex == i);
        ImVec4 col(p.r, p.g, p.b, 1.0f);

        if (ImGui::ColorButton("##preset", col, ImGuiColorEditFlags_NoTooltip, ImVec2(26, 26))) {
            g_menu.accentR = p.r;
            g_menu.accentG = p.g;
            g_menu.accentB = p.b;
            g_menu.accentPresetIndex = i;
            g_menu.customR = p.r * 255;
            g_menu.customG = p.g * 255;
            g_menu.customB = p.b * 255;
        }
        if (selected) {
            ImVec2 min = ImGui::GetItemRectMin();
            ImVec2 max = ImGui::GetItemRectMax();
            ImGui::GetWindowDrawList()->AddRect(min, max,
                IM_COL32(255, 255, 255, 255), 5.0f, 0, 2.0f);
        }
        ImGui::PopID();
        if ((i + 1) % 6 != 0) ImGui::SameLine();
    }

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "CUSTOM RGB");
    ImGui::Spacing();

    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(1, 0.2f, 0.2f, 1));
    ImGui::SliderFloat("R", &g_menu.customR, 0, 255, "%.0f");
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 1, 0.2f, 1));
    ImGui::SliderFloat("G", &g_menu.customG, 0, 255, "%.0f");
    ImGui::PopStyleColor();

    ImGui::PushStyleColor(ImGuiCol_SliderGrab, ImVec4(0.2f, 0.2f, 1, 1));
    ImGui::SliderFloat("B", &g_menu.customB, 0, 255, "%.0f");
    ImGui::PopStyleColor();

    g_menu.accentR = g_menu.customR / 255.0f;
    g_menu.accentG = g_menu.customG / 255.0f;
    g_menu.accentB = g_menu.customB / 255.0f;

    // Preview bar
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddRectFilled(pos,
        ImVec2(pos.x + ImGui::GetContentRegionAvail().x, pos.y + 16),
        accentU32(1.0f), 4.0f);
    ImGui::Dummy(ImVec2(0, 20));
}

static void drawFavoritesTab() {
    auto favs = g_menu.getFavoriteMods();
    if (favs.empty()) {
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.2f, 0.2f, 0.2f, 1.0f), "   No favorites yet");
        ImGui::TextColored(ImVec4(0.13f, 0.13f, 0.13f, 1.0f), "   Click the star on any mod");
    } else {
        for (auto* mod : favs) drawModRow(mod);
    }
}

static void drawEnabledTab() {
    auto enabled = g_menu.getEnabledMods();
    if (enabled.empty()) {
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.2f, 0.2f, 0.2f, 1.0f), "   No mods enabled");
    } else {
        for (auto* mod : enabled) drawModRow(mod);
    }
}

static void drawModsForTab(Tab tab) {
    auto mods = g_menu.getModsForTab(tab);
    for (auto* mod : mods) drawModRow(mod);
}

static void drawBasketballTab() {
    // Auto aim with sub-settings
    drawModRow(&ALL_MODS[5]); // autoaim

    if (g_menu.isEnabled("autoaim")) {
        ImGui::Indent(32);
        ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.4f, 1.0f), "Arc");
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent());
        ImGui::SliderFloat("##arc", &g_menu.autoAimArc, 0, 100, "%.0f");
        ImGui::PopStyleColor();

        ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.4f, 1.0f), "Smoothness");
        ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "0%% = auto green | 100%% = no assist");
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent());
        ImGui::SliderFloat("##smooth", &g_menu.autoAimSmoothness, 0, 100, "%.0f%%");
        ImGui::PopStyleColor();

        // Keybind selector
        ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.4f, 1.0f), "Activation");
        const char* keybindNames[] = {
            "Always On", "Right Trigger Hold", "Left Trigger Hold",
            "Right Grip Hold", "Left Grip Hold", "A Button Hold", "X Button Hold"
        };
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.1f, 0.1f, 0.1f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Button, accent());
        if (ImGui::BeginCombo("##keybind", keybindNames[g_menu.autoAimKeybind])) {
            for (int i = 0; i < 7; i++) {
                bool selected = (g_menu.autoAimKeybind == i);
                if (ImGui::Selectable(keybindNames[i], selected)) {
                    g_menu.autoAimKeybind = i;
                }
                if (selected) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::PopStyleColor(2);

        // Show hold status indicator
        if (g_menu.autoAimKeybind > 0) {
            ImGui::SameLine();
            if (g_menu.autoAimHeld) {
                ImGui::TextColored(ImVec4(0.34f, 0.95f, 0.53f, 1.0f), "ACTIVE");
            } else {
                ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "HOLD TO AIM");
            }
        }

        ImGui::Unindent(32);
        ImGui::Spacing();
    }

    // Points per shot + hoop hitbox
    drawModRow(&ALL_MODS[6]); // pts-per-shot
    drawModRow(&ALL_MODS[7]); // hoop-hitbox
}

static void drawSpawningTab() {
    drawModRow(&ALL_MODS[15]); // unlock-all
    drawModRow(&ALL_MODS[16]); // unlock-dev
    drawModRow(&ALL_MODS[17]); // score-fx
    drawModRow(&ALL_MODS[18]); // titles

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "INCREASE LEVEL");

    for (int amt : MenuState::LEVEL_AMOUNTS) {
        char label[32];
        snprintf(label, sizeof(label), "+%d", amt);
        if (ImGui::Button(label, ImVec2(50, 28))) {
            increaseLevel(amt);
        }
        if (amt != 100) ImGui::SameLine();
    }
    ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f), "Resets when you leave");
}

static void drawSoundboardTab() {
    for (size_t i = 0; i < g_menu.sounds.size(); i++) {
        auto& snd = g_menu.sounds[i];
        ImGui::PushID((int)i);

        char label[128];
        snprintf(label, sizeof(label), "%s %s",
            snd.isPlaying ? "||" : ">", snd.name.c_str());

        if (ImGui::Button(label, ImVec2(-1, 32))) {
            snd.isPlaying = !snd.isPlaying;
            // Actual audio playback via OpenSL ES or oboe
            LOGI("Sound %s: %s", snd.name.c_str(), snd.isPlaying ? "play" : "stop");
        }
        ImGui::PopID();
    }

    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.27f, 0.27f, 0.27f, 1.0f),
        "Drop .mp3 in /jxmps_sounds/ via MT Manager");
}

static void drawPlayersTab() {
    if (g_menu.players.empty()) {
        ImGui::TextColored(ImVec4(0.2f, 0.2f, 0.2f, 1.0f), "   No players found");
        if (ImGui::Button("Refresh")) {
            enumeratePlayers();
        }
        return;
    }

    for (size_t i = 0; i < g_menu.players.size(); i++) {
        auto& p = g_menu.players[i];
        ImGui::PushID((int)i);

        // Player row
        char header[128];
        snprintf(header, sizeof(header), "%s %s",
            p.expanded ? "v" : ">", p.name.c_str());

        if (ImGui::Selectable(header)) {
            p.expanded = !p.expanded;
        }

        if (p.expanded) {
            ImGui::Indent(20);

            if (ImGui::Button("TP to player", ImVec2(-1, 26))) {
                teleportToPlayer(p.networkPlayerPtr);
            }
            if (ImGui::Button("Orbit balls on player", ImVec2(-1, 26))) {
                orbitBallsOnPlayer(p.networkPlayerPtr, dnaTime);
            }
            if (ImGui::Button("Blind player", ImVec2(-1, 26))) {
                blindPlayer(p.networkPlayerPtr);
            }

            ImGui::Unindent(20);
        }
        ImGui::PopID();
    }
}

// ============================================================
//  MAIN MENU RENDER
// ============================================================

void renderMenu() {
    if (!g_menu.isOpen) return;

    ImGuiIO& io = ImGui::GetIO();

    // Hide system cursor (we draw our own)
    io.MouseDrawCursor = false;

    // Menu window
    ImGui::SetNextWindowSize(ImVec2(380, 540));
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f - 190,
                                    io.DisplaySize.y * 0.5f - 270),
                            ImGuiCond_FirstUseEver);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.04f, 0.04f, 0.04f, 0.96f));
    ImGui::PushStyleColor(ImGuiCol_Border, accent());
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

    ImGui::Begin("##jxmps_menu", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);

    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 windowSize = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    // ---- DNA Helix (background) ----
    drawDNAHelix(dl, windowPos, windowSize);

    // ---- TOP BANNER: JOIN /jxmp ----
    ImVec2 bannerStart = windowPos;
    ImVec2 bannerEnd(windowPos.x + windowSize.x, windowPos.y + 22);
    dl->AddRectFilled(bannerStart, bannerEnd,
        IM_COL32((int)(g_menu.accentR * 15), (int)(g_menu.accentG * 15), (int)(g_menu.accentB * 15), 240));
    dl->AddLine(ImVec2(bannerStart.x, bannerEnd.y), bannerEnd,
        IM_COL32(20, 20, 20, 255));

    const char* bannerText = "JOIN /jxmp FOR MODS";
    ImVec2 textSize = ImGui::CalcTextSize(bannerText);
    dl->AddText(ImVec2(windowPos.x + (windowSize.x - textSize.x) * 0.5f,
                        windowPos.y + 4),
                accentU32(0.9f), bannerText);

    // ---- HEADER ----
    ImGui::SetCursorPos(ImVec2(14, 26));
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "Jxmps big ballers menu");
    ImGui::SameLine(windowSize.x - 40);
    ImGui::TextColored(accentDim(0.7f), "v1.0");

    // ---- TABS ----
    ImGui::SetCursorPos(ImVec2(0, 48));
    ImGui::BeginChild("##tabs_scroll", ImVec2(windowSize.x, 28),
        false, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    for (int i = 0; i < (int)Tab::COUNT; i++) {
        Tab t = (Tab)i;
        bool active = (g_menu.activeTab == t);

        if (active) {
            ImGui::PushStyleColor(ImGuiCol_Text, accent());
        } else {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.27f, 0.27f, 0.27f, 1.0f));
        }

        if (ImGui::Button(TabName(t))) {
            g_menu.activeTab = t;
        }
        ImGui::PopStyleColor();

        // Active tab underline
        if (active) {
            ImVec2 min = ImGui::GetItemRectMin();
            ImVec2 max = ImGui::GetItemRectMax();
            dl->AddLine(ImVec2(min.x, max.y), max, accentU32(1.0f), 2.0f);
        }

        if (i < (int)Tab::COUNT - 1) ImGui::SameLine();
    }
    ImGui::EndChild();

    // Separator
    dl->AddLine(ImVec2(windowPos.x, windowPos.y + 76),
                ImVec2(windowPos.x + windowSize.x, windowPos.y + 76),
                IM_COL32(26, 26, 26, 255));

    // ---- CONTENT AREA ----
    ImGui::SetCursorPos(ImVec2(0, 78));
    ImGui::BeginChild("##content", ImVec2(windowSize.x, windowSize.y - 78 - 32),
        false, ImGuiWindowFlags_NoScrollbar);

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));

    switch (g_menu.activeTab) {
        case Tab::Settings:    drawSettingsTab(); break;
        case Tab::Favorites:   drawFavoritesTab(); break;
        case Tab::Enabled:     drawEnabledTab(); break;
        case Tab::Movement:    drawModsForTab(Tab::Movement); break;
        case Tab::Basketball:  drawBasketballTab(); break;
        case Tab::Exploits:    drawModsForTab(Tab::Exploits); break;
        case Tab::Visuals:     drawModsForTab(Tab::Visuals); break;
        case Tab::Spawning:    drawSpawningTab(); break;
        case Tab::Overpowered: drawModsForTab(Tab::Overpowered); break;
        case Tab::Soundboard:  drawSoundboardTab(); break;
        case Tab::Players:     drawPlayersTab(); break;
        default: break;
    }

    ImGui::PopStyleVar(); // ItemSpacing
    ImGui::EndChild();

    // ---- BOTTOM FOOTER ----
    ImVec2 footerStart(windowPos.x, windowPos.y + windowSize.y - 30);
    ImVec2 footerEnd(windowPos.x + windowSize.x, windowPos.y + windowSize.y);

    dl->AddLine(ImVec2(footerStart.x, footerStart.y), ImVec2(footerEnd.x, footerStart.y),
        IM_COL32(20, 20, 20, 255));
    dl->AddRectFilled(footerStart, footerEnd,
        IM_COL32((int)(g_menu.accentR * 15), (int)(g_menu.accentG * 15), (int)(g_menu.accentB * 15), 240));

    // Left: JOIN /jxmp
    dl->AddText(ImVec2(footerStart.x + 14, footerStart.y + 7),
                accentU32(0.8f), "JOIN /jxmp FOR MODS");

    // Right: Disconnect button
    ImGui::SetCursorScreenPos(ImVec2(footerEnd.x - 90, footerStart.y + 3));
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.1f, 0.04f, 0.04f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.08f, 0.08f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.25f, 0.25f, 1.0f));
    if (ImGui::Button("Disconnect", ImVec2(80, 22))) {
        disconnectFromLobby();
    }
    ImGui::PopStyleColor(3);

    ImGui::End();
    ImGui::PopStyleVar(3);  // WindowRounding, BorderSize, Padding
    ImGui::PopStyleColor(2); // WindowBg, Border

    // ---- Draw custom cursor on top ----
    drawCursor(ImGui::GetForegroundDrawList());
}

// ============================================================
//  INIT & UPDATE (called from main.cpp)
// ============================================================

void initMenuRenderer() {
    // ImGui is initialized by the OpenGL hook system
    // This just sets up styles
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 14.0f;
    style.FrameRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.08f, 0.08f, 0.08f, 1.0f);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(1.0f, 0.19f, 0.19f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.1f, 0.1f, 0.1f, 0.9f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.15f, 0.15f, 0.15f, 1.0f);
    style.Colors[ImGuiCol_Text] = ImVec4(0.87f, 0.87f, 0.87f, 1.0f);

    LOGI("ImGui menu styles configured");
}

void menuUpdateLoop() {
    // Check for B button press to toggle menu
    // In VR, this reads from XR input (OVRInput or XR.InputDevice)
    // Simplified: toggle with a cooldown
    static float lastToggle = 0;
    float now = (float)ImGui::GetTime();

    // The actual B button check happens via the XR input hook
    // For now, the menu state is controlled by g_menu.isOpen

    if (g_menu.isOpen) {
        renderMenu();
    }
}
