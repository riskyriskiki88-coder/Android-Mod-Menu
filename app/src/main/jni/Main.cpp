#include <list>
#include <vector>
#include <cstring>
#include <cmath>
#include <pthread.h>
#include <thread>
#include <string>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.hpp"
#include "Menu/Menu.hpp"
#include "Menu/Jni.hpp"
#include "Includes/Macros.h"
#include "dobby.h"

struct Vec3 { float x, y, z; };

bool espOn = false;
// [0]=terlihat(1/0), [1]=kiri, [2]=atas, [3]=kanan, [4]=bawah, [5]=lebar layar, [6]=tinggi layar
float espData[7] = {0, 0, 0, 0, 0, 0, 0};
float *GetEspData() { return espData; }

// Method Unity (RVA dari dump Granny 1.8.13)
void *(*Camera_get_main)(void *method) = nullptr;
Vec3 (*Camera_WorldToScreenPoint)(void *cam, Vec3 pos, void *method) = nullptr;
Vec3 (*Transform_get_position)(void *tr, void *method) = nullptr;
int (*Screen_get_width)(void *method) = nullptr;
int (*Screen_get_height)(void *method) = nullptr;

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Toggle_ESP Box"),
    };

    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

#define targetLibName OBFUSCATE("libil2cpp.so")

void Changes(JNIEnv *env, jclass clazz, jobject obj, jint featNum, jstring featName, jint value, jlong Lvalue, jboolean boolean, jstring text) {
    switch (featNum) {
        case 0:
            espOn = boolean;
            if (!boolean) espData[0] = 0;
            break;
        default:
            break;
    }
}

// EnemyAIGranny.FixedUpdate
void (*old_GrannyFixedUpdate)(void *instance);
void GrannyFixedUpdate(void *instance) {
    espData[0] = 0;
    if (instance != nullptr && espOn && Camera_get_main && Transform_get_position) {
        void *tr = *(void **) ((uintptr_t) instance + 0x28); // myTransform
        void *cam = Camera_get_main(nullptr);
        if (tr != nullptr && cam != nullptr) {
            Vec3 pos = Transform_get_position(tr, nullptr);
            Vec3 foot = {pos.x, pos.y, pos.z};
            Vec3 head = {pos.x, pos.y + 1.8f, pos.z};
            Vec3 f = Camera_WorldToScreenPoint(cam, foot, nullptr);
            Vec3 h = Camera_WorldToScreenPoint(cam, head, nullptr);
            float sw = (float) Screen_get_width(nullptr);
            float sh = (float) Screen_get_height(nullptr);
            if (f.z > 0 && h.z > 0) {
                float height = fabsf(f.y - h.y);
                float width = height * 0.5f;
                espData[0] = 1;
                espData[1] = f.x - width / 2;   // kiri
                espData[2] = sh - h.y;          // atas (Unity y dari bawah)
                espData[3] = f.x + width / 2;   // kanan
                espData[4] = sh - f.y;          // bawah
                espData[5] = sw;
                espData[6] = sh;
            }
        }
    }
    old_GrannyFixedUpdate(instance);
}

void hack_thread() {
    while (!isLibraryLoaded(targetLibName)) {
        sleep(1);
    }

#if defined(__aarch64__)
    Camera_get_main = (void *(*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x2A6F4E8"));
    Camera_WorldToScreenPoint = (Vec3 (*)(void *, Vec3, void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x2A6F268"));
    Transform_get_position = (Vec3 (*)(void *, void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x2AAA980"));
    Screen_get_width = (int (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x2A7824C"));
    Screen_get_height = (int (*)(void *)) getAbsoluteAddress(targetLibName, OBFUSCATE("0x2A78274"));

    HOOK(targetLibName, "0x1455230", GrannyFixedUpdate, old_GrannyFixedUpdate);
#endif

    LOGI(OBFUSCATE("Done"));
}

__attribute__((constructor))
void lib_main() {
    std::thread(hack_thread).detach();
}
