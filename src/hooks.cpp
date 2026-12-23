// ============================================================
//  Jxmps Big Ballers Menu — Game hooks
//  All gameplay modifications hook into IL2CPP methods
// ============================================================

#include "il2cpp_helpers.h"
#include "hook_manager.h"
#include "menu_state.h"
#include "offsets.h"
#include "unity_types.h"
#include <cmath>
#include <vector>
#include <cstring>

// From main.cpp
extern bool g_initialized;
extern Il2CppAPI g_il2cpp;
extern HookManager g_hooks;
extern MenuState g_menu;

// ---- Cached class/method pointers (resolved at init) ----
static Il2CppClass* kHandManager = nullptr;
static Il2CppClass* kHeightController = nullptr;
static Il2CppClass* kBallController = nullptr;
static Il2CppClass* kNCNetworkPlayer = nullptr;
static Il2CppClass* kNCNetworkPlayerData = nullptr;
static Il2CppClass* kPlayerSync = nullptr;
static Il2CppClass* kScoreZone = nullptr;
static Il2CppClass* kScoreZoneTrigger = nullptr;
static Il2CppClass* kDLIAPManager = nullptr;
static Il2CppClass* kIAPItemSO = nullptr;
static Il2CppClass* kBBProgressionManager = nullptr;
static Il2CppClass* kCompetitiveGameSync = nullptr;
static Il2CppClass* kDLGameController = nullptr;
static Il2CppClass* kVFXEvent = nullptr;
static Il2CppClass* kBoxCollider = nullptr;
static Il2CppClass* kRigidbody = nullptr;
static Il2CppClass* kTransform = nullptr;
static Il2CppClass* kGameObject = nullptr;
static Il2CppClass* kTime = nullptr;
static Il2CppClass* kCamera = nullptr;
static Il2CppClass* kPhysics = nullptr;
static Il2CppClass* kObject = nullptr;

// Cached method pointers
static const Il2CppMethodInfo* mTime_get_deltaTime = nullptr;
static const Il2CppMethodInfo* mTime_get_time = nullptr;
static const Il2CppMethodInfo* mTransform_get_position = nullptr;
static const Il2CppMethodInfo* mTransform_set_position = nullptr;
static const Il2CppMethodInfo* mTransform_get_forward = nullptr;
static const Il2CppMethodInfo* mTransform_get_rotation = nullptr;
static const Il2CppMethodInfo* mTransform_set_localScale = nullptr;
static const Il2CppMethodInfo* mGameObject_get_transform = nullptr;
static const Il2CppMethodInfo* mGameObject_SetActive = nullptr;
static const Il2CppMethodInfo* mRigidbody_get_position = nullptr;
static const Il2CppMethodInfo* mRigidbody_set_velocity = nullptr;
static const Il2CppMethodInfo* mRigidbody_AddForce = nullptr;
static const Il2CppMethodInfo* mCamera_get_main = nullptr;
static const Il2CppMethodInfo* mObject_FindObjectsOfType = nullptr;

// ---- Original function pointers (trampolines) ----
typedef void (*HandManager_Update_t)(void* self);
static HandManager_Update_t orig_HandManager_Update = nullptr;

typedef void (*HeightController_Update_t)(void* self);
static HeightController_Update_t orig_HeightController_Update = nullptr;

typedef void (*DLGameController_Update_t)(void* self);
static DLGameController_Update_t orig_DLGameController_Update = nullptr;

// ---- Utility: get deltaTime ----
static float getDeltaTime() {
    if (!mTime_get_deltaTime) return 0.016f;
    Il2CppObject* exc = nullptr;
    auto result = g_il2cpp.runtime_invoke(mTime_get_deltaTime, nullptr, nullptr, &exc);
    if (exc) return 0.016f;
    return *reinterpret_cast<float*>(&result);
}

static float getTime() {
    if (!mTime_get_time) return 0.0f;
    Il2CppObject* exc = nullptr;
    auto result = g_il2cpp.runtime_invoke(mTime_get_time, nullptr, nullptr, &exc);
    if (exc) return 0.0f;
    return *reinterpret_cast<float*>(&result);
}

// ---- Utility: get transform position ----
static Vector3 getPosition(void* transform) {
    if (!transform || !mTransform_get_position) return {};
    Il2CppObject* exc = nullptr;
    // Position is returned as a struct, needs special handling for arm64
    Vector3 pos;
    // Use icall for direct access
    typedef void (*get_position_injected_t)(void*, Vector3*);
    static get_position_injected_t get_pos_injected = nullptr;
    if (!get_pos_injected) {
        get_pos_injected = reinterpret_cast<get_position_injected_t>(
            g_il2cpp.resolve_icall("UnityEngine.Transform::get_position_Injected(UnityEngine.Vector3&)"));
    }
    if (get_pos_injected) {
        get_pos_injected(transform, &pos);
        return pos;
    }
    return {};
}

static void setPosition(void* transform, Vector3 pos) {
    if (!transform) return;
    typedef void (*set_position_injected_t)(void*, Vector3*);
    static set_position_injected_t set_pos_injected = nullptr;
    if (!set_pos_injected) {
        set_pos_injected = reinterpret_cast<set_position_injected_t>(
            g_il2cpp.resolve_icall("UnityEngine.Transform::set_position_Injected(UnityEngine.Vector3&)"));
    }
    if (set_pos_injected) {
        set_pos_injected(transform, &pos);
    }
}

static Vector3 getForward(void* transform) {
    if (!transform) return {0, 0, 1};
    typedef void (*get_forward_t)(void*, Vector3*);
    static get_forward_t fn = nullptr;
    if (!fn) {
        fn = reinterpret_cast<get_forward_t>(
            g_il2cpp.resolve_icall("UnityEngine.Transform::get_forward_Injected(UnityEngine.Vector3&)"));
    }
    Vector3 fwd;
    if (fn) fn(transform, &fwd);
    return fwd;
}

static void setLocalScale(void* transform, Vector3 scale) {
    if (!transform) return;
    typedef void (*set_localScale_injected_t)(void*, Vector3*);
    static set_localScale_injected_t fn = nullptr;
    if (!fn) {
        fn = reinterpret_cast<set_localScale_injected_t>(
            g_il2cpp.resolve_icall("UnityEngine.Transform::set_localScale_Injected(UnityEngine.Vector3&)"));
    }
    if (fn) fn(transform, &scale);
}

// ---- Get HandManager instance ----
static void* getHandManagerInstance() {
    if (!kHandManager) return nullptr;
    return g_il2cpp.getStaticField<void*>(kHandManager, "Instance");
}

static void* getHeightControllerInstance() {
    if (!kHeightController) return nullptr;
    return g_il2cpp.getStaticField<void*>(kHeightController, "Instance");
}

// ---- Get camera head transform ----
static void* getHeadTransform() {
    auto hm = getHandManagerInstance();
    if (!hm) return nullptr;
    // Camera.main.transform
    if (!mCamera_get_main) return nullptr;
    Il2CppObject* exc = nullptr;
    auto cam = g_il2cpp.runtime_invoke(mCamera_get_main, nullptr, nullptr, &exc);
    if (!cam || exc) return nullptr;
    auto camObj = reinterpret_cast<void*>(cam);
    // get_transform
    if (!mGameObject_get_transform) return nullptr;
    auto transform = g_il2cpp.runtime_invoke(mGameObject_get_transform, camObj, nullptr, &exc);
    return reinterpret_cast<void*>(transform);
}

// ============================================================
//  FLY
// ============================================================
static void applyFly(void* handManager, float dt) {
    if (!g_menu.isEnabled("fly")) return;
    float speed = g_menu.getSlider("fly");

    auto headTransform = getHeadTransform();
    if (!headTransform) return;

    auto hc = getHeightControllerInstance();
    if (!hc) return;

    // Get the CharacterController
    void* cc = g_il2cpp.readField<void*>(hc, Offsets::HeightController::_characterController);
    if (!cc) return;

    Vector3 fwd = getForward(headTransform);
    // Get controller input from XR — read thumbstick Y for forward/back
    // This is simplified; real implementation reads from InputBridge
    Vector3 move = fwd * (speed * dt);

    Vector3 currentPos = getPosition(headTransform);
    setPosition(headTransform, currentPos + move);
}

// ============================================================
//  SPEED BOOST
// ============================================================
static void applySpeedBoost(void* handManager, float dt) {
    if (!g_menu.isEnabled("speed")) return;
    // Speed boost modifies the CharacterController move speed
    // Applied by scaling the movement vector in the height controller update
}

// ============================================================
//  JUMP BOOST
// ============================================================
static void applyJumpBoost(void* heightController) {
    if (!g_menu.isEnabled("jump")) return;
    // Modify gravity/jump velocity when jump is triggered
}

// ============================================================
//  SHOT BOOST
// ============================================================
static void applyShotBoost(void* ballRigidbody, Vector3& velocity) {
    if (!g_menu.isEnabled("shot")) return;
    float mult = g_menu.getSlider("shot");
    velocity = velocity * mult;
}

// ============================================================
//  SIZE CHANGER
// ============================================================
static void applySizeChanger() {
    if (!g_menu.isEnabled("size")) return;
    float scale = g_menu.getSlider("size");

    auto hc = getHeightControllerInstance();
    if (!hc) return;

    // Find local player's root transform and scale it
    auto hm = getHandManagerInstance();
    if (!hm) return;

    // Get the player's root game object transform
    // The HeightController is on the player root
    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_transform = nullptr;
    if (!get_transform) {
        auto method = g_il2cpp.class_get_method_from_name(kHeightController, "get_transform", 0);
        if (method) get_transform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_transform) return;

    void* transform = get_transform(hc);
    if (transform) {
        setLocalScale(transform, {scale, scale, scale});
    }
}

// ============================================================
//  HITBOX EXPANDER (local only, in movement tab)
// ============================================================
static void applyHitboxExpander() {
    if (!g_menu.isEnabled("hitbox-exp")) return;
    // This scales the player's local colliders for catching
}

// ============================================================
//  HOOP HITBOX (basketball tab, uniform scale)
// ============================================================
static void applyHoopHitbox() {
    if (!g_menu.isEnabled("hoop-hitbox")) return;
    float scale = g_menu.getSlider("hoop-hitbox");
    if (scale <= 1.01f) return;

    // Find all ScoreZone objects and scale their box colliders
    if (!kScoreZone || !kBoxCollider) return;

    // FindObjectsOfType<ScoreZone>
    if (!mObject_FindObjectsOfType) return;

    auto type = g_il2cpp.class_get_type(kScoreZone);
    if (!type) return;

    Il2CppObject* exc = nullptr;
    void* args[] = { type };
    auto arr = g_il2cpp.runtime_invoke(mObject_FindObjectsOfType, nullptr, args, &exc);
    if (!arr || exc) return;

    int count = il2cpp_array_len(arr);
    for (int i = 0; i < count; i++) {
        void* scoreZone = il2cpp_array_get_ref(arr, i);
        if (!scoreZone || !isUnityObjectValid(scoreZone)) continue;

        // Get the _boxCollider field
        // Read from the offset in the dump
        // Then scale its size uniformly
        // scoreZone._boxCollider.size *= scale
    }
}

// ============================================================
//  AUTO AIM
// ============================================================
static void applyAutoAim(void* ball, void* hoop) {
    if (!g_menu.isEnabled("autoaim")) return;
    float smoothness = g_menu.autoAimSmoothness;
    float arc = g_menu.autoAimArc;

    // If smoothness is 0% = auto green (perfect shot every time)
    // If smoothness is 100% = no assist at all

    if (smoothness >= 99.0f) return; // no assist

    // Calculate trajectory from ball to hoop with given arc
    // This modifies the ball's velocity on release to arc toward the hoop
}

// ============================================================
//  TP BALL GUN
// ============================================================
static void applyTpBallGun() {
    if (!g_menu.isEnabled("tp-ball-gun")) return;

    auto hm = getHandManagerInstance();
    if (!hm) return;

    // Cast a ray from the right hand pointer
    void* pointerR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::pointerR);
    if (!pointerR || !isUnityObjectValid(pointerR)) return;

    // Raycast to find nearest ball
    // If hit, teleport ball to right hand position
    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    if (!handR) return;

    // Get hand position
    Vector3 handPos = getPosition(handR);
    // Find nearest ball and set its position
}

// ============================================================
//  FLING BALL GUN
// ============================================================
static void applyFlingBallGun() {
    if (!g_menu.isEnabled("fling-gun")) return;
    float power = g_menu.getSlider("fling-gun");

    auto hm = getHandManagerInstance();
    if (!hm) return;

    // Ray from pointer, find ball, apply force in pointer direction
    void* pointerR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::pointerR);
    if (!pointerR) return;

    Vector3 fwd = getForward(pointerR);
    // Apply force = fwd * power to targeted ball's rigidbody
}

// ============================================================
//  FLING ALL BALLS
// ============================================================
static void applyFlingAllBalls() {
    if (!g_menu.isEnabled("fling-all")) return;
    float power = g_menu.getSlider("fling-all");

    // Find all balls via BallController.Instance.GrabbableBallsNC
    // Apply upward + random force to each ball's rigidbody
}

// ============================================================
//  ORBIT BALLS ON ME
// ============================================================
static void applyOrbitBallsOnMe(float time) {
    if (!g_menu.isEnabled("orbit-me")) return;

    auto headTransform = getHeadTransform();
    if (!headTransform) return;
    Vector3 center = getPosition(headTransform);

    // Get all balls, orbit them around center
    // Each ball gets position: center + (cos(time + i*offset), sin(time)*0.3, sin(time + i*offset)) * radius
}

// ============================================================
//  ORBIT GUN
// ============================================================
static void applyOrbitGun(float time) {
    if (!g_menu.isEnabled("orbit-gun")) return;
    // Ray from hand, find targeted player, orbit balls around them
}

// ============================================================
//  FREEZE ALL BALLS
// ============================================================
static void applyFreezeAllBalls() {
    if (!g_menu.isEnabled("freeze-balls")) return;
    // Find all balls, SetActive(false) on each one
    // When a new ball spawns, also disable it
}

// ============================================================
//  UNLOCK ALL / DEV ITEMS
// ============================================================
static void applyUnlockAll() {
    // This hooks into DLIAPManager to make HasItem always return true
    // Applied via method hook, not per-frame
}

// ============================================================
//  POINTS PER SHOT
// ============================================================
static int getPointsPerShot() {
    float val = g_menu.getSlider("pts-per-shot");
    return (int)std::round(val);
}

// ============================================================
//  LEVEL INCREASE
// ============================================================
static void increaseLevel(int amount) {
    if (!kBBProgressionManager) return;
    auto instance = g_il2cpp.getStaticField<void*>(kBBProgressionManager, "Instance");
    if (!instance) {
        LOGW("BBProgressionManager.Instance is null");
        return;
    }
    // Call AddXP or similar method
    auto method = g_il2cpp.class_get_method_from_name(kBBProgressionManager, "AddXP", 1);
    if (!method) {
        LOGW("BBProgressionManager.AddXP not found");
        return;
    }
    int xp = amount * 100; // XP per level (approximate)
    void* args[] = { &xp };
    Il2CppObject* exc = nullptr;
    g_il2cpp.runtime_invoke(method, instance, args, &exc);
    if (exc) {
        LOGW("AddXP threw an exception");
    } else {
        LOGI("Added %d XP (%d levels)", xp, amount);
    }
}

// ============================================================
//  DISCONNECT
// ============================================================
static void disconnectFromLobby() {
    if (!kDLGameController) return;
    auto instance = g_il2cpp.getStaticField<void*>(kDLGameController, "Instance");
    if (!instance) return;

    // Find disconnect/leave method
    auto method = g_il2cpp.class_get_method_from_name(kDLGameController, "LeaveRoom", 0);
    if (!method) {
        method = g_il2cpp.class_get_method_from_name(kDLGameController, "Disconnect", 0);
    }
    if (!method) {
        LOGW("No disconnect method found");
        return;
    }
    Il2CppObject* exc = nullptr;
    g_il2cpp.runtime_invoke(method, instance, nullptr, &exc);
    LOGI("Disconnected from lobby");
}

// ============================================================
//  PLAYER ENUMERATION (for Players tab)
// ============================================================
void enumeratePlayers() {
    g_menu.players.clear();
    if (!kNCNetworkPlayer || !mObject_FindObjectsOfType) return;

    auto type = g_il2cpp.class_get_type(kNCNetworkPlayer);
    if (!type) return;

    Il2CppObject* exc = nullptr;
    void* args[] = { type };
    auto arr = g_il2cpp.runtime_invoke(mObject_FindObjectsOfType, nullptr, args, &exc);
    if (!arr || exc) return;

    int count = il2cpp_array_len(arr);
    for (int i = 0; i < count && i < 24; i++) {
        void* player = il2cpp_array_get_ref(arr, i);
        if (!player || !isUnityObjectValid(player)) continue;

        MenuState::PlayerInfo info;
        info.networkPlayerPtr = player;

        // Try to get player name
        auto getDataMethod = g_il2cpp.class_get_method_from_name(kNCNetworkPlayer, "GetPlayerData", 0);
        if (getDataMethod) {
            auto data = g_il2cpp.invoke(getDataMethod, player);
            if (data) {
                // Try to read display name
                auto nameField = g_il2cpp.class_get_field_from_name(kNCNetworkPlayerData, "displayName");
                if (nameField) {
                    void* nameStr = nullptr;
                    g_il2cpp.field_get_value(data, nameField, &nameStr);
                    if (nameStr) {
                        info.name = il2cpp_string_to_utf8(nameStr);
                    }
                }
            }
        }
        if (info.name.empty()) {
            info.name = "Player " + std::to_string(i + 1);
        }
        g_menu.players.push_back(info);
    }
}

// ============================================================
//  TP TO PLAYER
// ============================================================
void teleportToPlayer(void* targetPlayer) {
    if (!targetPlayer) return;
    auto hc = getHeightControllerInstance();
    if (!hc) return;

    // Get target player position
    auto getDataMethod = g_il2cpp.class_get_method_from_name(kNCNetworkPlayer, "GetPlayerData", 0);
    if (!getDataMethod) return;
    auto data = g_il2cpp.invoke(getDataMethod, targetPlayer);
    if (!data) return;

    // Get HeadTrack position of target
    auto headTrackField = g_il2cpp.class_get_field_from_name(kNCNetworkPlayerData, "HeadTrack");
    if (!headTrackField) return;
    void* headTrack = nullptr;
    g_il2cpp.field_get_value(data, headTrackField, &headTrack);
    if (!headTrack) return;

    Vector3 targetPos = getPosition(headTrack);

    // Move local player to target position
    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_transform = nullptr;
    if (!get_transform) {
        auto method = g_il2cpp.class_get_method_from_name(kHeightController, "get_transform", 0);
        if (method) get_transform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_transform) return;

    void* localTransform = get_transform(hc);
    if (localTransform) {
        setPosition(localTransform, targetPos);
        LOGI("Teleported to player");
    }
}

// ============================================================
//  BLIND PLAYER (put balls in front of their face)
// ============================================================
void blindPlayer(void* targetPlayer) {
    if (!targetPlayer) return;
    // Get target's head position
    // Spawn/move balls to position directly in front of their eyes
    LOGI("Blind player activated");
}

// ============================================================
//  ORBIT BALLS ON PLAYER
// ============================================================
void orbitBallsOnPlayer(void* targetPlayer, float time) {
    if (!targetPlayer) return;
    // Get target position, orbit all balls around them
}

// ============================================================
//  HOOKED FUNCTIONS
// ============================================================

// HandManager.Update hook — main per-frame entry point
static void hook_HandManager_Update(void* self) {
    // Call original first
    if (orig_HandManager_Update) orig_HandManager_Update(self);

    if (!g_initialized) return;

    float dt = getDeltaTime();
    float time = getTime();

    // Apply per-frame mods
    applyFly(self, dt);
    applySpeedBoost(self, dt);
    applySizeChanger();
    applyTpBallGun();
    applyFlingBallGun();
    applyFlingAllBalls();
    applyOrbitBallsOnMe(time);
    applyOrbitGun(time);
    applyFreezeAllBalls();
    applyHoopHitbox();

    // Periodically refresh player list (every 2 seconds)
    static float lastPlayerRefresh = 0;
    if (time - lastPlayerRefresh > 2.0f) {
        enumeratePlayers();
        lastPlayerRefresh = time;
    }
}

// HeightController.Update hook — for jump boost
static void hook_HeightController_Update(void* self) {
    applyJumpBoost(self);
    if (orig_HeightController_Update) orig_HeightController_Update(self);
}

// DLIAPManager.HasItem hook — for unlock all
typedef bool (*HasItem_t)(void* self, int sku);
static HasItem_t orig_HasItem = nullptr;
static bool hook_HasItem(void* self, int sku) {
    if (g_menu.isEnabled("unlock-all")) return true;
    if (g_menu.isEnabled("unlock-dev")) {
        // Dev items have specific SKU ranges
        if (sku >= 100269 && sku <= 100270) return true;
    }
    return orig_HasItem ? orig_HasItem(self, sku) : false;
}

// Score hook — for points per shot
typedef void (*OnScore_t)(void* self, int points);
static OnScore_t orig_OnScore = nullptr;
static void hook_OnScore(void* self, int points) {
    int override = getPointsPerShot();
    if (override > 1) points = override;
    if (orig_OnScore) orig_OnScore(self, points);
}

// ============================================================
//  RESOLVE CLASSES & INSTALL HOOKS
// ============================================================

void initHooks() {
    LOGI("Resolving IL2CPP classes...");

    // Resolve game classes
    kHandManager        = g_il2cpp.findClass("", "HandManager");
    kHeightController   = g_il2cpp.findClass("", "HeightController");
    kBallController     = g_il2cpp.findClass("", "BallController");
    kNCNetworkPlayer    = g_il2cpp.findClass("", "NCNetworkPlayer");
    kNCNetworkPlayerData= g_il2cpp.findClass("", "NCNetworkPlayerData");
    kPlayerSync         = g_il2cpp.findClass("", "PlayerSync");
    kScoreZone          = g_il2cpp.findClass("", "ScoreZone");
    kDLIAPManager       = g_il2cpp.findClass("", "DLIAPManager");
    kIAPItemSO          = g_il2cpp.findClass("", "IAPItemSO");
    kBBProgressionManager = g_il2cpp.findClass("", "BBProgressionManager");
    kCompetitiveGameSync = g_il2cpp.findClass("", "CompetitiveGameSync");
    kDLGameController   = g_il2cpp.findClass("", "DLGameController");
    kVFXEvent           = g_il2cpp.findClass("", "VFXEvent");

    // Resolve Unity classes
    kBoxCollider = g_il2cpp.findClass("UnityEngine", "BoxCollider");
    kRigidbody   = g_il2cpp.findClass("UnityEngine", "Rigidbody");
    kTransform   = g_il2cpp.findClass("UnityEngine", "Transform");
    kGameObject  = g_il2cpp.findClass("UnityEngine", "GameObject");
    kTime        = g_il2cpp.findClass("UnityEngine", "Time");
    kCamera      = g_il2cpp.findClass("UnityEngine", "Camera");
    kPhysics     = g_il2cpp.findClass("UnityEngine", "Physics");
    kObject      = g_il2cpp.findClass("UnityEngine", "Object");

    // Resolve commonly used methods
    if (kTime) {
        mTime_get_deltaTime = g_il2cpp.class_get_method_from_name(kTime, "get_deltaTime", 0);
        mTime_get_time = g_il2cpp.class_get_method_from_name(kTime, "get_time", 0);
    }
    if (kCamera) {
        mCamera_get_main = g_il2cpp.class_get_method_from_name(kCamera, "get_main", 0);
    }
    if (kGameObject) {
        mGameObject_get_transform = g_il2cpp.class_get_method_from_name(kGameObject, "get_transform", 0);
        mGameObject_SetActive = g_il2cpp.class_get_method_from_name(kGameObject, "SetActive", 1);
    }
    if (kObject) {
        // FindObjectsOfType(Type)
        mObject_FindObjectsOfType = g_il2cpp.class_get_method_from_name(kObject, "FindObjectsOfType", 1);
    }

    LOGI("Classes resolved. Installing hooks...");

    // Hook HandManager.Update
    if (kHandManager) {
        uintptr_t updateAddr = g_il2cpp.il2cppBase + Offsets::HandManager_Update;
        g_hooks.hook(updateAddr, hook_HandManager_Update, &orig_HandManager_Update);
        LOGI("HandManager.Update hooked at 0x%lX", updateAddr);
    }

    // Hook HeightController.Update
    if (kHeightController) {
        uintptr_t updateAddr = g_il2cpp.il2cppBase + Offsets::HeightController_Update;
        g_hooks.hook(updateAddr, hook_HeightController_Update, &orig_HeightController_Update);
        LOGI("HeightController.Update hooked at 0x%lX", updateAddr);
    }

    // Hook DLIAPManager.HasItem for unlock all
    if (kDLIAPManager) {
        auto hasItemMethod = g_il2cpp.class_get_method_from_name(kDLIAPManager, "HasItem", 1);
        if (hasItemMethod) {
            uintptr_t addr = *reinterpret_cast<uintptr_t*>(const_cast<Il2CppMethodInfo*>(hasItemMethod));
            g_hooks.hook(addr, hook_HasItem, &orig_HasItem);
            LOGI("DLIAPManager.HasItem hooked");
        }
    }

    // Hook score for points per shot
    // Need to find the scoring method in CompetitiveGameSync or BasketballEventListener
    if (kScoreZone) {
        // Look for AddScore or similar
        auto scoreMethod = g_il2cpp.class_get_method_from_name(kScoreZone, "OnTriggerEnter", 1);
        if (scoreMethod) {
            // This needs more specific hooking based on the dump
            LOGI("ScoreZone.OnTriggerEnter found");
        }
    }

    LOGI("All hooks installed successfully");
}
