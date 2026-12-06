#include <cstdio>
#include <cstring>
#include <thread>
#include <atomic>
#include <chrono>
#include <mutex>
#include <jni.h>
#include <android/log.h>
#include "memory.h"
#include "scanner.h"
#include "esp.h"
#include "aimbot.h"
#include "uinput.h"
#include "visual.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "MISANTROPIA", __VA_ARGS__)

struct EspBoxJni {
    jclass cls; jobject obj; jmethodID push;
    jclass boxCls; jmethodID boxCtor;
    jfieldID fX, fY, fW, fH, fName, fHp, fDist, fEnemy;
};

static JavaVM* g_vm = nullptr;
static std::atomic<bool> g_running{false};
static std::thread g_thread;
static EspBoxJni g_jni{};

static std::atomic<bool> g_aimOn{false};
static std::atomic<int> g_aimFov{200}, g_aimSmooth{3};
static std::atomic<bool> g_espOn{false}, g_wallOn{false}, g_unlockOn{false};

JNIEnv* get_env(bool& attached) {
    attached = false; JNIEnv* env = nullptr;
    if (g_vm->GetEnv((void**)&env, JNI_VERSION_1_6) != JNI_OK) {
        JavaVMAttachArgs args{}; args.version = JNI_VERSION_1_6; args.name = "MisCheat";
        g_vm->AttachCurrentThread(&env, &args); attached = true;
    }
    return env;
}

static void push_esp_jni(const std::vector<esp::Player>& list, const esp::Mat4& vp, int sw, int sh) {
    if (!g_espOn) return;
    bool attached; JNIEnv* env = get_env(attached);
    if (!env || !g_jni.obj) { if (attached) g_vm->DetachCurrentThread(); return; }
    jobjectArray arr = env->NewObjectArray((jsize)list.size(), g_jni.boxCls, nullptr);
    jsize n = 0;
    for (const auto& p : list) {
        float hx, hy, fx, fy;
        if (!esp::world_to_screen(vp, p.head, sw, sh, hx, hy) || !esp::world_to_screen(vp, p.feet, sw, sh, fx, fy)) continue;
        float boxH = fy - hy; if (boxH < 6.f) continue;
        jobject b = env->NewObject(g_jni.boxCls, g_jni.boxCtor);
        env->SetFloatField(b, g_jni.fX, hx - (boxH * 0.6f) * 0.5f);
        env->SetFloatField(b, g_jni.fY, hy);
        env->SetFloatField(b, g_jni.fW, boxH * 0.6f);
        env->SetFloatField(b, g_jni.fH, boxH);
        env->SetIntField(b, g_jni.fHp, p.hp);
        env->SetIntField(b, g_jni.fDist, p.distM);
        env->SetBooleanField(b, g_jni.fEnemy, true);
        jstring s = env->NewStringUTF(p.name);
        env->SetObjectField(b, g_jni.fName, s);
        env->DeleteLocalRef(s);
        env->SetObjectArrayElement(arr, n++, b);
        env->DeleteLocalRef(b);
    }
    env->CallVoidMethod(g_jni.obj, g_jni.push, arr);
    env->DeleteLocalRef(arr);
    if (attached) g_vm->DetachCurrentThread();
}

static void loop(int pid) {
    mem::set_pid(pid);
    ui::init(1080, 2400);
    esp::Mat4 vp{};
    std::vector<esp::Player> players;
    
    while (g_running) {
        auto t0 = std::chrono::steady_clock::now();
        push_esp_jni(players, vp, 1080, 2400);
        if (g_aimOn) {
            aim::cfg.on = true; aim::cfg.fovPx = g_aimFov; aim::cfg.smooth = g_aimSmooth;
            if (const esp::Player* target = aim::select(players, vp)) {
                float dx, dy;
                if (aim::delta_to(*target, vp, dx, dy)) {
                    ui::down(540, 1200); ui::move((int)(540 + dx), (int)(1200 + dy)); ui::up();
                }
            }
        }
        auto t1 = std::chrono::steady_clock::now();
        int sleepMs = 16 - (int)std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs < 1 ? 1 : sleepMs));
    }
    ui::destroy(); mem::set_pid(-1);
}

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void*) { g_vm = vm; return JNI_VERSION_1_6; }
extern "C" JNIEXPORT jboolean JNICALL Java_com_misantropia_ff_CheatBridge_start(JNIEnv*, jclass, jstring, jint pid) {
    if (g_running) return JNI_TRUE; g_running = true; g_thread = std::thread(loop, pid); return JNI_TRUE;
}
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_stop(JNIEnv*, jclass) {
    g_running = false; if (g_thread.joinable()) g_thread.join();
}
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_setAimbot(JNIEnv*, jclass, jboolean on, jint fov, jint smooth) {
    g_aimOn = on; g_aimFov = fov; g_aimSmooth = smooth;
}
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_setEsp(JNIEnv*, jclass, jboolean on, jboolean, jboolean, jboolean, jboolean) { g_espOn = on; }
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_setWallhack(JNIEnv*, jclass, jboolean on) { g_wallOn = on; }
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_setUnlock(JNIEnv*, jclass, jboolean on) { g_unlockOn = on; }
extern "C" JNIEXPORT void JNICALL Java_com_misantropia_ff_CheatBridge_registerCanvas(JNIEnv* env, jclass, jobject canvas) {
    if (g_jni.obj) env->DeleteGlobalRef(g_jni.obj);
    g_jni.obj = env->NewGlobalRef(canvas);
    jclass c = env->GetObjectClass(canvas); g_jni.cls = (jclass)env->NewGlobalRef(c);
    g_jni.push = env->GetMethodID(c, "push", "(Ljava/util/List;)V");
    jclass boxCls = env->FindClass("com/misantropia/ff/EspCanvas$Box");
    g_jni.boxCls = (jclass)env->NewGlobalRef(boxCls);
    g_jni.boxCtor = env->GetMethodID(boxCls, "<init>", "()V");
    g_jni.fX = env->GetFieldID(boxCls, "x", "F"); g_jni.fY = env->GetFieldID(boxCls, "y", "F");
    g_jni.fW = env->GetFieldID(boxCls, "w", "F"); g_jni.fH = env->GetFieldID(boxCls, "h", "F");
    g_jni.fName = env->GetFieldID(boxCls, "name", "Ljava/lang/String;");
    g_jni.fHp = env->GetFieldID(boxCls, "hp", "I"); g_jni.fDist = env->GetFieldID(boxCls, "distM", "I");
    g_jni.fEnemy = env->GetFieldID(boxCls, "enemy", "Z");
}
