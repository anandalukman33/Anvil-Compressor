#include <jni.h>
#include <string>
#include <sstream>
#include "webp/decode.h"
#include "webp_compressor.h"

struct JniProgressContext {
    JNIEnv* env;
    jclass clazz;
    jmethodID methodId;
};

// Callback from C++ engine to trigger Kotlin's static progress method
void jni_progress_callback(int percentage, void* user_data) {
    if (user_data) {
        auto* ctx = static_cast<JniProgressContext*>(user_data);
        ctx->env->CallStaticVoidMethod(ctx->clazz, ctx->methodId, percentage);
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_park_yasha_anvilcompressor_core_NativeCompressor_getWebpVersion(
        JNIEnv* env,
        jobject /* this */) {
    int version = WebPGetDecoderVersion();
    int major = (version >> 16) & 0xff;
    int minor = (version >> 8) & 0xff;
    int revision = version & 0xff;

    std::stringstream ss;
    ss << major << "." << minor << "." << revision;
    return env->NewStringUTF(ss.str().c_str());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_park_yasha_anvilcompressor_core_NativeCompressor_compressImage(
        JNIEnv* env,
        jobject /* this */,
        jint sourceFd,
        jint destFd,
        jint quality,
        jboolean lossless) {
    
    jclass clazz = env->FindClass("park/yasha/anvilcompressor/core/NativeCompressor");
    if (!clazz) return JNI_FALSE;

    jmethodID methodId = env->GetStaticMethodID(clazz, "onNativeProgress", "(I)V");
    if (!methodId) return JNI_FALSE;

    JniProgressContext ctx = { env, clazz, methodId };

    bool success = compress_image_fd(sourceFd, destFd, quality, lossless, jni_progress_callback, &ctx);
    return success ? JNI_TRUE : JNI_FALSE;
}
