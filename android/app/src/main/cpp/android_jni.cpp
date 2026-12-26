#include <jni.h>
#include <string>
#include "davidescript_mobile_api.h"

static std::string fromJString(JNIEnv* env, jstring value) {
    if (!value) return {};
    const char* chars = env->GetStringUTFChars(value, nullptr);
    std::string result = chars ? chars : "";
    if (chars) env->ReleaseStringUTFChars(value, chars);
    return result;
}
static jstring toJString(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_it_priorbench_davidescript_NativeEngine_nativeRun(
    JNIEnv* env, jobject, jstring source, jstring scriptPath) {
    auto result = ds::executeSource(fromJString(env, source), fromJString(env, scriptPath));
    return toJString(env, std::to_string(result.exitCode) + "\n" + result.output + result.error);
}

extern "C" JNIEXPORT jstring JNICALL
Java_it_priorbench_davidescript_NativeEngine_nativeValidate(
    JNIEnv* env, jobject, jstring source) {
    return toJString(env, ds::validateSource(fromJString(env, source)));
}
