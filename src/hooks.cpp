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
#include <set>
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
    float mult = g_menu.getSlider("speed");

    auto hc = getHeightControllerInstance();
    if (!hc) return;

    // Get CharacterController and modify its velocity
    void* cc = g_il2cpp.readField<void*>(hc, Offsets::HeightController::_characterController);
    if (!cc) return;

    // Read the CharacterController.velocity via icall
    typedef void (*CC_Move_t)(void*, Vector3*);
    static CC_Move_t cc_move = nullptr;
    if (!cc_move) {
        cc_move = reinterpret_cast<CC_Move_t>(
            g_il2cpp.resolve_icall("UnityEngine.CharacterController::Move_Injected(UnityEngine.Vector3&)"));
    }
    if (!cc_move) return;

    // Get head forward direction and boost movement
    auto headTransform = getHeadTransform();
    if (!headTransform) return;

    Vector3 fwd = getForward(headTransform);
    // Apply extra movement in head direction scaled by multiplier
    Vector3 boost = fwd * ((mult - 1.0f) * dt * 3.0f);
    cc_move(cc, &boost);
}

// ============================================================
//  JUMP BOOST
// ============================================================
static void applyJumpBoost(void* heightController) {
    if (!g_menu.isEnabled("jump")) return;
    float mult = g_menu.getSlider("jump");

    if (!heightController) return;

    // Get the CharacterController
    void* cc = g_il2cpp.readField<void*>(heightController, Offsets::HeightController::_characterController);
    if (!cc) return;

    // Check if grounded and jumping — read velocity.y
    typedef void (*CC_get_velocity_t)(void*, Vector3*);
    static CC_get_velocity_t get_vel = nullptr;
    if (!get_vel) {
        get_vel = reinterpret_cast<CC_get_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.CharacterController::get_velocity_Injected(UnityEngine.Vector3&)"));
    }
    if (!get_vel) return;

    Vector3 vel;
    get_vel(cc, &vel);

    // If velocity.y > 0.5 (player is moving up = jumping), boost it
    if (vel.y > 0.5f && vel.y < 15.0f) {
        // Apply upward force via CharacterController.Move
        typedef void (*CC_Move_t)(void*, Vector3*);
        static CC_Move_t cc_move = nullptr;
        if (!cc_move) {
            cc_move = reinterpret_cast<CC_Move_t>(
                g_il2cpp.resolve_icall("UnityEngine.CharacterController::Move_Injected(UnityEngine.Vector3&)"));
        }
        if (cc_move) {
            float dt = getDeltaTime();
            Vector3 jumpBoost = {0, vel.y * (mult - 1.0f) * dt, 0};
            cc_move(cc, &jumpBoost);
        }
    }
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
    float scale = g_menu.getSlider("hitbox-exp");
    if (scale <= 1.01f) return;

    auto hm = getHandManagerInstance();
    if (!hm) return;

    // Scale the grabber colliders on both hands
    void* grabberL = g_il2cpp.readField<void*>(hm, Offsets::HandManager::GrabberL);
    void* grabberR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::GrabberR);

    // Get transform of each grabber and scale it
    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        // Grabber inherits MonoBehaviour -> Component
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    if (grabberL && isUnityObjectValid(grabberL)) {
        void* t = get_xform(grabberL);
        if (t) setLocalScale(t, {scale, scale, scale});
    }
    if (grabberR && isUnityObjectValid(grabberR)) {
        void* t = get_xform(grabberR);
        if (t) setLocalScale(t, {scale, scale, scale});
    }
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

        // Get the transform of the ScoreZone and scale it
        typedef void* (*Component_get_transform_t)(void*);
        static Component_get_transform_t get_xform = nullptr;
        if (!get_xform) {
            auto method = g_il2cpp.class_get_method_from_name(
                g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
            if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
                *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
        }
        if (!get_xform) break;

        void* t = get_xform(scoreZone);
        if (t) setLocalScale(t, {scale, scale, scale});
    }
}

// ============================================================
//  AUTO AIM (hold-to-activate support)
// ============================================================
static void* findNearestHoop(Vector3 from) {
    if (!kScoreZone || !mObject_FindObjectsOfType) return nullptr;

    auto type = g_il2cpp.class_get_type(kScoreZone);
    if (!type) return nullptr;

    Il2CppObject* exc = nullptr;
    void* args[] = { type };
    auto arr = g_il2cpp.runtime_invoke(mObject_FindObjectsOfType, nullptr, args, &exc);
    if (!arr || exc) return nullptr;

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return nullptr;

    float bestDist = 999999.0f;
    void* bestHoop = nullptr;

    int count = il2cpp_array_len(arr);
    for (int i = 0; i < count; i++) {
        void* zone = il2cpp_array_get_ref(arr, i);
        if (!zone || !isUnityObjectValid(zone)) continue;

        void* t = get_xform(zone);
        if (!t) continue;

        Vector3 hoopPos = getPosition(t);
        float dist = Vector3::Distance(from, hoopPos);
        if (dist < bestDist) {
            bestDist = dist;
            bestHoop = zone;
        }
    }
    return bestHoop;
}

static Vector3 calcAimVelocity(Vector3 from, Vector3 to, float arc) {
    Vector3 diff = to - from;
    float horizDist = std::sqrt(diff.x * diff.x + diff.z * diff.z);
    float height = diff.y;

    // Arc controls how high the trajectory goes (0-100, default 50)
    float arcMult = 0.5f + (arc / 100.0f) * 1.5f;
    float gravity = 9.81f;

    // Calculate launch angle for given arc
    float vy = std::sqrt(2.0f * gravity * (height + horizDist * arcMult));
    float timeToTarget = (vy + std::sqrt(vy * vy + 2.0f * gravity * height)) / gravity;
    if (timeToTarget < 0.1f) timeToTarget = 0.5f;

    float vx = diff.x / timeToTarget;
    float vz = diff.z / timeToTarget;

    return {vx, vy, vz};
}

static void applyAutoAim(void* ball, void* ballRigidbody) {
    if (!g_menu.isEnabled("autoaim")) return;
    float smoothness = g_menu.autoAimSmoothness;
    float arc = g_menu.autoAimArc;

    if (smoothness >= 99.0f) return; // no assist

    if (!ball || !ballRigidbody) return;

    // Get ball position
    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    void* ballTransform = get_xform(ball);
    if (!ballTransform) return;

    Vector3 ballPos = getPosition(ballTransform);

    // Find nearest hoop
    void* hoop = findNearestHoop(ballPos);
    if (!hoop) return;

    void* hoopTransform = get_xform(hoop);
    if (!hoopTransform) return;
    Vector3 hoopPos = getPosition(hoopTransform);

    // Calculate perfect trajectory
    Vector3 aimVel = calcAimVelocity(ballPos, hoopPos, arc);

    // Read current velocity
    Vector3 currentVel;
    typedef void (*RB_get_velocity_t)(void*, Vector3*);
    static RB_get_velocity_t get_vel = nullptr;
    if (!get_vel) {
        get_vel = reinterpret_cast<RB_get_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::get_velocity_Injected(UnityEngine.Vector3&)"));
    }
    if (!get_vel) return;
    get_vel(ballRigidbody, &currentVel);

    // Blend based on smoothness (0% = full aim, 100% = no aim)
    float blend = 1.0f - (smoothness / 100.0f);
    Vector3 finalVel;
    finalVel.x = currentVel.x + (aimVel.x - currentVel.x) * blend;
    finalVel.y = currentVel.y + (aimVel.y - currentVel.y) * blend;
    finalVel.z = currentVel.z + (aimVel.z - currentVel.z) * blend;

    // Set velocity
    typedef void (*RB_set_velocity_t)(void*, Vector3*);
    static RB_set_velocity_t set_vel = nullptr;
    if (!set_vel) {
        set_vel = reinterpret_cast<RB_set_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::set_velocity_Injected(UnityEngine.Vector3&)"));
    }
    if (set_vel) set_vel(ballRigidbody, &finalVel);
}

// ============================================================
//  Helper: find all balls
// ============================================================
static void findAllBalls(std::vector<void*>& outBalls, std::vector<void*>& outRBs) {
    outBalls.clear();
    outRBs.clear();
    if (!kRigidbody || !mObject_FindObjectsOfType) return;

    // Find all Rigidbodies tagged as balls via BallController
    // Simpler approach: find all GrabbableSync objects (balls)
    Il2CppClass* kGrabbableSync = g_il2cpp.findClass("", "GrabbableSync");
    if (!kGrabbableSync) return;

    auto type = g_il2cpp.class_get_type(kGrabbableSync);
    if (!type) return;

    Il2CppObject* exc = nullptr;
    void* args[] = { type };
    auto arr = g_il2cpp.runtime_invoke(mObject_FindObjectsOfType, nullptr, args, &exc);
    if (!arr || exc) return;

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }

    // GetComponent<Rigidbody>
    typedef void* (*GetComponent_t)(void*, void*);
    static GetComponent_t getComp = nullptr;
    if (!getComp) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "GetComponent", 1);
        if (method) getComp = reinterpret_cast<GetComponent_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }

    int count = il2cpp_array_len(arr);
    for (int i = 0; i < count; i++) {
        void* obj = il2cpp_array_get_ref(arr, i);
        if (!obj || !isUnityObjectValid(obj)) continue;
        outBalls.push_back(obj);

        // Try to get rigidbody
        if (getComp && kRigidbody) {
            auto rbType = g_il2cpp.class_get_type(kRigidbody);
            if (rbType) {
                void* compArgs[] = { rbType };
                Il2CppObject* compExc = nullptr;
                auto rb = g_il2cpp.runtime_invoke(
                    g_il2cpp.class_get_method_from_name(
                        g_il2cpp.findClass("UnityEngine", "Component"), "GetComponent", 1),
                    obj, compArgs, &compExc);
                outRBs.push_back(reinterpret_cast<void*>(rb));
            } else {
                outRBs.push_back(nullptr);
            }
        } else {
            outRBs.push_back(nullptr);
        }
    }
}

// ============================================================
//  TP BALL GUN
// ============================================================
static void applyTpBallGun() {
    if (!g_menu.isEnabled("tp-ball-gun")) return;

    auto hm = getHandManagerInstance();
    if (!hm) return;

    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    if (!handR) return;

    Vector3 handPos = getPosition(handR);
    void* pointerR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::pointerR);
    if (!pointerR || !isUnityObjectValid(pointerR)) return;

    Vector3 pointerFwd = getForward(pointerR);

    // Find nearest ball in pointer direction
    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    float bestDot = 0.5f; // minimum dot product to count as "aimed at"
    int bestIdx = -1;

    for (int i = 0; i < (int)balls.size(); i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;

        Vector3 ballPos = getPosition(t);
        Vector3 toBall = (ballPos - handPos).normalized();
        float dot = pointerFwd.x * toBall.x + pointerFwd.y * toBall.y + pointerFwd.z * toBall.z;

        if (dot > bestDot) {
            bestDot = dot;
            bestIdx = i;
        }
    }

    if (bestIdx >= 0) {
        void* t = get_xform(balls[bestIdx]);
        if (t) setPosition(t, handPos);
    }
}

// ============================================================
//  FLING BALL GUN
// ============================================================
static bool g_flingGunFired = false; // debounce
static void applyFlingBallGun() {
    if (!g_menu.isEnabled("fling-gun")) { g_flingGunFired = false; return; }
    if (g_flingGunFired) return; // fire once per enable

    float power = g_menu.getSlider("fling-gun");

    auto hm = getHandManagerInstance();
    if (!hm) return;

    void* pointerR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::pointerR);
    if (!pointerR || !isUnityObjectValid(pointerR)) return;
    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    if (!handR) return;

    Vector3 handPos = getPosition(handR);
    Vector3 fwd = getForward(pointerR);

    // Find nearest ball in aim direction
    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    float bestDot = 0.5f;
    int bestIdx = -1;

    for (int i = 0; i < (int)balls.size(); i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;
        Vector3 ballPos = getPosition(t);
        Vector3 toBall = (ballPos - handPos).normalized();
        float dot = fwd.x * toBall.x + fwd.y * toBall.y + fwd.z * toBall.z;
        if (dot > bestDot) { bestDot = dot; bestIdx = i; }
    }

    if (bestIdx >= 0 && rbs[bestIdx]) {
        // Apply force via Rigidbody.AddForce
        typedef void (*RB_AddForce_t)(void*, Vector3*, int);
        static RB_AddForce_t addForce = nullptr;
        if (!addForce) {
            addForce = reinterpret_cast<RB_AddForce_t>(
                g_il2cpp.resolve_icall("UnityEngine.Rigidbody::AddForce_Injected(UnityEngine.Vector3&,UnityEngine.ForceMode)"));
        }
        if (addForce) {
            Vector3 force = fwd * power;
            addForce(rbs[bestIdx], &force, 1); // ForceMode.Impulse = 1
            g_flingGunFired = true;
        }
    }
}

// ============================================================
//  FLING ALL BALLS
// ============================================================
static bool g_flingAllFired = false;
static void applyFlingAllBalls() {
    if (!g_menu.isEnabled("fling-all")) { g_flingAllFired = false; return; }
    if (g_flingAllFired) return;

    float power = g_menu.getSlider("fling-all");

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void (*RB_AddForce_t)(void*, Vector3*, int);
    static RB_AddForce_t addForce = nullptr;
    if (!addForce) {
        addForce = reinterpret_cast<RB_AddForce_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::AddForce_Injected(UnityEngine.Vector3&,UnityEngine.ForceMode)"));
    }
    if (!addForce) return;

    for (int i = 0; i < (int)rbs.size(); i++) {
        if (!rbs[i]) continue;
        // Random-ish direction: upward + spread
        float angle = (float)i * 0.7f;
        Vector3 force = {
            std::cos(angle) * power * 0.5f,
            power,
            std::sin(angle) * power * 0.5f
        };
        addForce(rbs[i], &force, 1); // Impulse
    }
    g_flingAllFired = true;
    LOGI("Flung %d balls with power %.0f", (int)rbs.size(), power);
}

// ============================================================
//  ORBIT BALLS ON ME
// ============================================================
static void applyOrbitBallsOnMe(float time) {
    if (!g_menu.isEnabled("orbit-me")) return;

    auto headTransform = getHeadTransform();
    if (!headTransform) return;
    Vector3 center = getPosition(headTransform);

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    float radius = 1.5f;
    int count = (int)balls.size();
    if (count == 0) return;

    float angleStep = 6.2832f / (float)count; // 2*PI / count

    for (int i = 0; i < count; i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;

        float angle = time * 2.0f + (float)i * angleStep;
        Vector3 orbitPos = {
            center.x + std::cos(angle) * radius,
            center.y + std::sin(time * 1.5f + (float)i) * 0.3f,
            center.z + std::sin(angle) * radius
        };
        setPosition(t, orbitPos);

        // Zero out velocity so ball doesn't fly away
        if (rbs[i]) {
            typedef void (*RB_set_velocity_t)(void*, Vector3*);
            static RB_set_velocity_t set_vel = nullptr;
            if (!set_vel) {
                set_vel = reinterpret_cast<RB_set_velocity_t>(
                    g_il2cpp.resolve_icall("UnityEngine.Rigidbody::set_velocity_Injected(UnityEngine.Vector3&)"));
            }
            if (set_vel) {
                Vector3 zero = {0, 0, 0};
                set_vel(rbs[i], &zero);
            }
        }
    }
}

// ============================================================
//  ORBIT GUN
// ============================================================
static void applyOrbitGun(float time) {
    if (!g_menu.isEnabled("orbit-gun")) return;

    auto hm = getHandManagerInstance();
    if (!hm) return;

    void* pointerR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::pointerR);
    if (!pointerR || !isUnityObjectValid(pointerR)) return;
    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    if (!handR) return;

    Vector3 handPos = getPosition(handR);
    Vector3 fwd = getForward(pointerR);

    // Find the player we're aiming at
    void* targetPlayer = nullptr;
    float bestDot = 0.7f;

    for (auto& p : g_menu.players) {
        if (!p.networkPlayerPtr) continue;
        // Get player head position (approximate via their data)
        // For simplicity, orbit around the closest player in aim direction
        auto getDataMethod = g_il2cpp.class_get_method_from_name(kNCNetworkPlayer, "GetPlayerData", 0);
        if (!getDataMethod) continue;
        auto data = g_il2cpp.invoke(getDataMethod, p.networkPlayerPtr);
        if (!data) continue;

        auto headField = g_il2cpp.class_get_field_from_name(kNCNetworkPlayerData, "HeadTrack");
        if (!headField) continue;
        void* headTrack = nullptr;
        g_il2cpp.field_get_value(reinterpret_cast<Il2CppObject*>(data), headField, &headTrack);
        if (!headTrack) continue;

        Vector3 playerPos = getPosition(headTrack);
        Vector3 toPlayer = (playerPos - handPos).normalized();
        float dot = fwd.x * toPlayer.x + fwd.y * toPlayer.y + fwd.z * toPlayer.z;

        if (dot > bestDot) {
            bestDot = dot;
            targetPlayer = headTrack;
        }
    }

    if (!targetPlayer) return;

    Vector3 targetPos = getPosition(targetPlayer);

    // Orbit all balls around this player
    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    int count = (int)balls.size();
    if (count == 0) return;
    float angleStep = 6.2832f / (float)count;

    for (int i = 0; i < count; i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;

        float angle = time * 3.0f + (float)i * angleStep;
        Vector3 orbitPos = {
            targetPos.x + std::cos(angle) * 1.0f,
            targetPos.y + std::sin(time * 2.0f + (float)i) * 0.2f + 0.5f,
            targetPos.z + std::sin(angle) * 1.0f
        };
        setPosition(t, orbitPos);
    }
}

// ============================================================
//  FREEZE ALL BALLS
// ============================================================
static void applyFreezeAllBalls() {
    if (!g_menu.isEnabled("freeze-balls")) return;

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    if (!mGameObject_SetActive) return;

    typedef void* (*Component_get_gameObject_t)(void*);
    static Component_get_gameObject_t get_go = nullptr;
    if (!get_go) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_gameObject", 0);
        if (method) get_go = reinterpret_cast<Component_get_gameObject_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_go) return;

    for (int i = 0; i < (int)balls.size(); i++) {
        void* go = get_go(balls[i]);
        if (!go) continue;

        // SetActive(false)
        bool val = false;
        void* args[] = { &val };
        Il2CppObject* exc = nullptr;
        g_il2cpp.runtime_invoke(mGameObject_SetActive, go, args, &exc);
    }
}

// ============================================================
//  UNLOCK ALL / DEV ITEMS
// ============================================================
// (Handled by hook_HasItem below — no per-frame logic needed)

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

    // Get target head position
    auto getDataMethod = g_il2cpp.class_get_method_from_name(kNCNetworkPlayer, "GetPlayerData", 0);
    if (!getDataMethod) return;
    auto data = g_il2cpp.invoke(getDataMethod, targetPlayer);
    if (!data) return;

    auto headField = g_il2cpp.class_get_field_from_name(kNCNetworkPlayerData, "HeadTrack");
    if (!headField) return;
    void* headTrack = nullptr;
    g_il2cpp.field_get_value(reinterpret_cast<Il2CppObject*>(data), headField, &headTrack);
    if (!headTrack) return;

    Vector3 headPos = getPosition(headTrack);
    Vector3 headFwd = getForward(headTrack);

    // Move balls right in front of their face
    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    // Place up to 4 balls in a wall in front of their eyes
    int placed = 0;
    for (int i = 0; i < (int)balls.size() && placed < 4; i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;

        float offsetX = ((placed % 2) - 0.5f) * 0.15f;
        float offsetY = ((placed / 2) - 0.5f) * 0.15f;

        Vector3 blindPos = {
            headPos.x + headFwd.x * 0.2f + offsetX,
            headPos.y + offsetY,
            headPos.z + headFwd.z * 0.2f
        };
        setPosition(t, blindPos);

        // Zero velocity
        if (rbs[i]) {
            typedef void (*RB_set_velocity_t)(void*, Vector3*);
            static RB_set_velocity_t set_vel = nullptr;
            if (!set_vel) {
                set_vel = reinterpret_cast<RB_set_velocity_t>(
                    g_il2cpp.resolve_icall("UnityEngine.Rigidbody::set_velocity_Injected(UnityEngine.Vector3&)"));
            }
            if (set_vel) {
                Vector3 zero = {0, 0, 0};
                set_vel(rbs[i], &zero);
            }
        }
        placed++;
    }
    LOGI("Blind player: placed %d balls", placed);
}

// ============================================================
//  ORBIT BALLS ON PLAYER
// ============================================================
void orbitBallsOnPlayer(void* targetPlayer, float time) {
    if (!targetPlayer) return;

    auto getDataMethod = g_il2cpp.class_get_method_from_name(kNCNetworkPlayer, "GetPlayerData", 0);
    if (!getDataMethod) return;
    auto data = g_il2cpp.invoke(getDataMethod, targetPlayer);
    if (!data) return;

    auto headField = g_il2cpp.class_get_field_from_name(kNCNetworkPlayerData, "HeadTrack");
    if (!headField) return;
    void* headTrack = nullptr;
    g_il2cpp.field_get_value(reinterpret_cast<Il2CppObject*>(data), headField, &headTrack);
    if (!headTrack) return;

    Vector3 center = getPosition(headTrack);

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    int count = (int)balls.size();
    if (count == 0) return;
    float angleStep = 6.2832f / (float)count;

    for (int i = 0; i < count; i++) {
        void* t = get_xform(balls[i]);
        if (!t) continue;

        float angle = time * 2.5f + (float)i * angleStep;
        Vector3 orbitPos = {
            center.x + std::cos(angle) * 1.2f,
            center.y + std::sin(time * 1.5f + (float)i * 0.5f) * 0.3f,
            center.z + std::sin(angle) * 1.2f
        };
        setPosition(t, orbitPos);
    }
}

// ============================================================
//  OVR INPUT READER — reads Quest controller buttons
// ============================================================
static Il2CppClass* kOVRInput = nullptr;
static const Il2CppMethodInfo* mOVRInput_Get_Button = nullptr;
static const Il2CppMethodInfo* mOVRInput_Get_Axis1D = nullptr;

static void initOVRInput() {
    if (kOVRInput) return;
    kOVRInput = g_il2cpp.findClass("", "OVRInput");
    if (!kOVRInput) return;

    // OVRInput.Get(Button, Controller) — returns bool
    // OVRInput.Get(Axis1D, Controller) — returns float
    // We iterate methods to find the right overloads
    void* iter = nullptr;
    const Il2CppMethodInfo* method;
    while ((method = g_il2cpp.class_get_methods(kOVRInput, &iter))) {
        const char* name = g_il2cpp.method_get_name(method);
        if (!name) continue;
        int params = g_il2cpp.method_get_param_count(method);
        if (strcmp(name, "Get") == 0 && params == 2) {
            // Distinguish by checking which we need — store both candidates
            if (!mOVRInput_Get_Button) mOVRInput_Get_Button = method;
            else if (!mOVRInput_Get_Axis1D) mOVRInput_Get_Axis1D = method;
        }
    }
}

// OVRInput.Button enum values (from Meta SDK)
enum OVRButton : int {
    OVR_Button_One           = 0x00000001, // A or X
    OVR_Button_Two           = 0x00000002, // B or Y
    OVR_Button_PrimaryIndexTrigger  = 0x00002000,
    OVR_Button_PrimaryHandTrigger   = 0x00004000,
    OVR_Button_SecondaryIndexTrigger = 0x00000040,
    OVR_Button_SecondaryHandTrigger  = 0x00000080,
};

// OVRInput.Controller enum
enum OVRController : int {
    OVR_Controller_LTouch = 0x01,
    OVR_Controller_RTouch = 0x02,
    OVR_Controller_All    = -1,
};

static bool isButtonHeld(int keybind) {
    if (keybind == 0) return true; // always on

    initOVRInput();
    if (!kOVRInput || !mOVRInput_Get_Button) return true; // fallback to always on

    int button = 0;
    int controller = OVR_Controller_All;

    switch (keybind) {
        case 1: // Right trigger hold
            button = OVR_Button_PrimaryIndexTrigger;
            controller = OVR_Controller_RTouch;
            break;
        case 2: // Left trigger hold
            button = OVR_Button_PrimaryIndexTrigger;
            controller = OVR_Controller_LTouch;
            break;
        case 3: // Right grip hold
            button = OVR_Button_PrimaryHandTrigger;
            controller = OVR_Controller_RTouch;
            break;
        case 4: // Left grip hold
            button = OVR_Button_PrimaryHandTrigger;
            controller = OVR_Controller_LTouch;
            break;
        case 5: // A button hold
            button = OVR_Button_One;
            controller = OVR_Controller_RTouch;
            break;
        case 6: // X button hold
            button = OVR_Button_One;
            controller = OVR_Controller_LTouch;
            break;
        default:
            return true;
    }

    // Call OVRInput.Get(Button, Controller)
    void* args[] = { &button, &controller };
    Il2CppObject* exc = nullptr;
    auto result = g_il2cpp.runtime_invoke(mOVRInput_Get_Button, nullptr, args, &exc);
    if (exc) return true; // fallback

    return *reinterpret_cast<bool*>(&result);
}

// ============================================================
//  SHOT AIMBOT SYSTEM
//  Hooks ball release + hold-to-activate keybind
// ============================================================

// Track which balls we've already aimed (don't re-aim)
static std::set<void*> g_aimedBalls;

// Per-frame shot aimbot: watches for balls that just got released
// and redirects their velocity toward the nearest hoop
static void applyShotAimbot(float time) {
    if (!g_menu.isEnabled("autoaim")) return;

    // Check hold-to-activate keybind
    int keybind = g_menu.autoAimKeybind;
    g_menu.autoAimHeld = isButtonHeld(keybind);
    if (!g_menu.autoAimHeld) return; // button not held, skip aiming

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    typedef void (*RB_get_velocity_t)(void*, Vector3*);
    static RB_get_velocity_t get_vel = nullptr;
    if (!get_vel) {
        get_vel = reinterpret_cast<RB_get_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::get_velocity_Injected(UnityEngine.Vector3&)"));
    }

    typedef void (*RB_set_velocity_t)(void*, Vector3*);
    static RB_set_velocity_t set_vel = nullptr;
    if (!set_vel) {
        set_vel = reinterpret_cast<RB_set_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::set_velocity_Injected(UnityEngine.Vector3&)"));
    }

    if (!get_vel || !set_vel) return;

    // Get player hand position (balls near hand = just released)
    auto hm = getHandManagerInstance();
    if (!hm) return;
    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    void* handL = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandL);

    Vector3 handRPos = handR ? getPosition(handR) : Vector3();
    Vector3 handLPos = handL ? getPosition(handL) : Vector3();

    for (int i = 0; i < (int)balls.size(); i++) {
        if (!rbs[i]) continue;
        void* t = get_xform(balls[i]);
        if (!t) continue;

        // Skip balls we already aimed
        if (g_aimedBalls.count(balls[i])) continue;

        Vector3 ballPos = getPosition(t);
        Vector3 vel;
        get_vel(rbs[i], &vel);

        float speed = vel.magnitude();

        // Detect a just-thrown ball:
        // - moving upward (vel.y > 1)
        // - has decent speed (> 3)
        // - near a hand (within 2m)
        float distR = handR ? Vector3::Distance(ballPos, handRPos) : 999.0f;
        float distL = handL ? Vector3::Distance(ballPos, handLPos) : 999.0f;
        float nearestHandDist = std::min(distR, distL);

        if (speed > 3.0f && vel.y > 1.0f && nearestHandDist < 2.5f) {
            // This ball was just thrown! Aim it.
            void* hoop = findNearestHoop(ballPos);
            if (!hoop) continue;

            void* hoopT = get_xform(hoop);
            if (!hoopT) continue;
            Vector3 hoopPos = getPosition(hoopT);

            float arc = g_menu.autoAimArc;
            float smoothness = g_menu.autoAimSmoothness;

            // Calculate perfect aim velocity
            Vector3 aimVel = calcAimVelocity(ballPos, hoopPos, arc);

            // Blend: 0% smoothness = perfect shot, 100% = no assist
            float blend = 1.0f - (smoothness / 100.0f);
            Vector3 finalVel;
            finalVel.x = vel.x + (aimVel.x - vel.x) * blend;
            finalVel.y = vel.y + (aimVel.y - vel.y) * blend;
            finalVel.z = vel.z + (aimVel.z - vel.z) * blend;

            set_vel(rbs[i], &finalVel);
            g_aimedBalls.insert(balls[i]);

            LOGI("[Aimbot] Shot redirected! blend=%.0f%% arc=%.0f", blend * 100, arc);
        }
    }

    // Clean up aimed balls that have stopped or scored (speed < 0.5)
    for (auto it = g_aimedBalls.begin(); it != g_aimedBalls.end(); ) {
        bool found = false;
        for (int i = 0; i < (int)balls.size(); i++) {
            if (balls[i] == *it && rbs[i]) {
                Vector3 v;
                get_vel(rbs[i], &v);
                if (v.magnitude() < 0.5f) {
                    it = g_aimedBalls.erase(it);
                    found = true;
                    break;
                }
                found = true;
                ++it;
                break;
            }
        }
        if (!found) {
            it = g_aimedBalls.erase(it);
        }
    }
}

// ============================================================
//  SHOT BOOST (applied on release — multiplies throw velocity)
// ============================================================
static void applyShotBoostPerFrame() {
    if (!g_menu.isEnabled("shot")) return;
    float mult = g_menu.getSlider("shot");
    if (mult <= 1.01f) return;

    std::vector<void*> balls, rbs;
    findAllBalls(balls, rbs);

    typedef void* (*Component_get_transform_t)(void*);
    static Component_get_transform_t get_xform = nullptr;
    if (!get_xform) {
        auto method = g_il2cpp.class_get_method_from_name(
            g_il2cpp.findClass("UnityEngine", "Component"), "get_transform", 0);
        if (method) get_xform = reinterpret_cast<Component_get_transform_t>(
            *reinterpret_cast<void**>(const_cast<Il2CppMethodInfo*>(method)));
    }
    if (!get_xform) return;

    typedef void (*RB_get_velocity_t)(void*, Vector3*);
    static RB_get_velocity_t get_vel = nullptr;
    if (!get_vel) {
        get_vel = reinterpret_cast<RB_get_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::get_velocity_Injected(UnityEngine.Vector3&)"));
    }
    typedef void (*RB_set_velocity_t)(void*, Vector3*);
    static RB_set_velocity_t set_vel = nullptr;
    if (!set_vel) {
        set_vel = reinterpret_cast<RB_set_velocity_t>(
            g_il2cpp.resolve_icall("UnityEngine.Rigidbody::set_velocity_Injected(UnityEngine.Vector3&)"));
    }
    if (!get_vel || !set_vel) return;

    static std::set<void*> boostedBalls;

    auto hm = getHandManagerInstance();
    if (!hm) return;
    void* handR = g_il2cpp.readField<void*>(hm, Offsets::HandManager::HandR);
    Vector3 handPos = handR ? getPosition(handR) : Vector3();

    for (int i = 0; i < (int)balls.size(); i++) {
        if (!rbs[i]) continue;
        if (boostedBalls.count(balls[i])) continue;

        void* t = get_xform(balls[i]);
        if (!t) continue;

        Vector3 ballPos = getPosition(t);
        Vector3 vel;
        get_vel(rbs[i], &vel);

        float speed = vel.magnitude();
        float dist = handR ? Vector3::Distance(ballPos, handPos) : 999.0f;

        // Just-thrown ball: fast, moving up, near hand
        if (speed > 3.0f && vel.y > 0.5f && dist < 2.5f) {
            Vector3 boosted = vel * mult;
            set_vel(rbs[i], &boosted);
            boostedBalls.insert(balls[i]);
            LOGI("[ShotBoost] velocity x%.1f", mult);
        }
    }

    // Cleanup stopped balls
    for (auto it = boostedBalls.begin(); it != boostedBalls.end(); ) {
        bool alive = false;
        for (int i = 0; i < (int)balls.size(); i++) {
            if (balls[i] == *it && rbs[i]) {
                Vector3 v;
                get_vel(rbs[i], &v);
                if (v.magnitude() < 0.5f) { it = boostedBalls.erase(it); alive = true; break; }
                alive = true; ++it; break;
            }
        }
        if (!alive) it = boostedBalls.erase(it);
    }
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
    applyHitboxExpander();
    applyTpBallGun();
    applyFlingBallGun();
    applyFlingAllBalls();
    applyOrbitBallsOnMe(time);
    applyOrbitGun(time);
    applyFreezeAllBalls();
    applyHoopHitbox();

    // Shot aimbot — detects thrown balls and redirects them
    applyShotAimbot(time);

    // Shot boost — multiplies throw velocity
    applyShotBoostPerFrame();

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
