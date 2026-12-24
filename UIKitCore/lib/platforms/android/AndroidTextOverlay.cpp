#include "TextInputInternal.hpp"
#include <SDL3/SDL_system.h>
#include <jni.h>
#include <mutex>
#include <utility>
#include <modules/skunicode/include/SkUnicode.h>

namespace NXKit::Internal {
namespace {
std::mutex lock;
TextCompletion pending;
jlong generation = 0;
void complete(JNIEnv* env, jclass, jlong token, jstring value) {
    TextCompletion finish;
    {
        std::scoped_lock guard(lock);
        if (token != generation) return;
        finish = std::exchange(pending,{});
    }
    if (!finish) return;
    if (!value) { finish(std::nullopt); return; }
    auto chars = env->GetStringChars(value,nullptr);
    if (!chars) { finish(std::nullopt); return; }
    auto text = SkUnicode::convertUtf16ToUtf8(reinterpret_cast<const char16_t*>(chars),env->GetStringLength(value));
    env->ReleaseStringChars(value,chars);
    finish(std::string(text.c_str(),text.size()));
}
}
bool showTextOverlay(UITextInput& input, bool multiline, TextCompletion finish) {
    auto env = static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if (!env || env->PushLocalFrame(8) != JNI_OK) return false;
    auto activity = static_cast<jobject>(SDL_GetAndroidActivity());
    auto type = activity ? env->GetObjectClass(activity) : nullptr;
    auto show = type ? env->GetMethodID(type,"showTextOverlay","(JLjava/lang/String;ZZ)V") : nullptr;
    JNINativeMethod method{const_cast<char*>("finishTextOverlay"),const_cast<char*>("(JLjava/lang/String;)V"),
                           reinterpret_cast<void*>(complete)};
    if (!show || env->RegisterNatives(type,&method,1) != JNI_OK) {
        env->ExceptionClear();
        env->PopLocalFrame(nullptr);
        return false;
    }
    auto value = input.textInRange({{},input.endOfDocument()});
    auto text = SkUnicode::convertUtf8ToUtf16(value.data(),value.size());
    auto initial = env->NewString(reinterpret_cast<const jchar*>(text.data()),text.size());
    jlong token;
    {
        std::scoped_lock guard(lock);
        token = ++generation;
        pending = std::move(finish);
    }
    if (initial) env->CallVoidMethod(activity,show,token,initial,jboolean(multiline),jboolean(input.isSecureTextEntry()));
    const bool success = initial && !env->ExceptionCheck();
    if (!success) {
        env->ExceptionClear();
        std::scoped_lock guard(lock);
        if (generation == token) pending = {};
    }
    env->PopLocalFrame(nullptr);
    return success;
}
}
