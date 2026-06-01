#include <jni.h>
#include <string>
#include <algorithm>
#include <climits>
#include <android/log.h>
#include <chrono>
#include <unordered_set>

#define TAG_JNI "NativeLib"
#define LOG_I(...) __android_log_print(ANDROID_LOG_INFO,  TAG_JNI, __VA_ARGS__)
#define LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, TAG_JNI, __VA_ARGS__)

// ---- helloFromJNI ------------------------------------------------
static jstring fn_greeting(JNIEnv* env, jobject) {
    LOG_I("greeting called");
    return env->NewStringUTF("Hello from JNI C++!");
}

// ---- factorial ---------------------------------------------------
static jint fn_factorial(JNIEnv* env, jobject, jint n) {
    if (n < 0) { LOG_E("factorial: negative input %d", n); return -1; }
    long long product = 1;
    for (int i = 2; i <= n; ++i) {
        product *= i;
        if (product > INT_MAX) { LOG_E("factorial: overflow at i=%d", i); return -2; }
    }
    LOG_I("factorial(%d) = %lld", n, product);
    return static_cast<jint>(product);
}

// ---- reverseString -----------------------------------------------
static jstring fn_reverse(JNIEnv* env, jobject, jstring input) {
    if (!input) return env->NewStringUTF("[null]");
    const char* chars = env->GetStringUTFChars(input, nullptr);
    if (!chars) return env->NewStringUTF("[error]");
    std::string buf(chars);
    env->ReleaseStringUTFChars(input, chars);
    std::reverse(buf.begin(), buf.end());
    LOG_I("reverseString => %s", buf.c_str());
    return env->NewStringUTF(buf.c_str());
}

// ---- sumArray ----------------------------------------------------
static jint fn_sum(JNIEnv* env, jobject, jintArray arr) {
    if (!arr) { LOG_E("sumArray: null array"); return -1; }
    jsize len = env->GetArrayLength(arr);
    jint* elems = env->GetIntArrayElements(arr, nullptr);
    if (!elems) return -2;
    long long total = 0;
    for (jsize idx = 0; idx < len; ++idx) total += elems[idx];
    env->ReleaseIntArrayElements(arr, elems, JNI_ABORT);
    if (total > INT_MAX) { LOG_E("sumArray: overflow"); return -3; }
    LOG_I("sumArray = %lld", total);
    return static_cast<jint>(total);
}

// ---- matMul ------------------------------------------------------
static jintArray fn_matmul(JNIEnv* env, jobject,
                            jintArray A, jintArray B, jint N) {
    jint* a = env->GetIntArrayElements(A, nullptr);
    jint* b = env->GetIntArrayElements(B, nullptr);
    jintArray result = env->NewIntArray(N * N);
    jint* r = env->GetIntArrayElements(result, nullptr);
    for (int row = 0; row < N; ++row)
        for (int col = 0; col < N; ++col) {
            long long dot = 0;
            for (int k = 0; k < N; ++k)
                dot += static_cast<long long>(a[row * N + k]) * b[k * N + col];
            r[row * N + col] = static_cast<jint>(dot);
        }
    env->ReleaseIntArrayElements(A, a, JNI_ABORT);
    env->ReleaseIntArrayElements(B, b, JNI_ABORT);
    env->ReleaseIntArrayElements(result, r, 0);
    return result;
}

// ---- hasInvalidChars --------------------------------------------
static jboolean fn_check(JNIEnv* env, jobject, jstring input) {
    if (!input) return JNI_TRUE;
    const char* chars = env->GetStringUTFChars(input, nullptr);
    std::string s(chars);
    env->ReleaseStringUTFChars(input, chars);
    const std::unordered_set<char> blocked = {'<', '>', '"', '\'', ';', '&', '|', '`'};
    for (char ch : s)
        if (blocked.count(ch)) { LOG_E("blocked char: %c", ch); return JNI_TRUE; }
    return JNI_FALSE;
}

// ---- nativeBenchmark --------------------------------------------
static jlong fn_benchmark(JNIEnv*, jobject, jint iterations) {
    auto start = std::chrono::steady_clock::now();
    volatile long long sum = 0;
    for (int i = 1; i <= iterations; ++i) sum += i;
    auto end = std::chrono::steady_clock::now();
    jlong elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
    LOG_I("benchmark %d iters: %lld ns", iterations, (long long)elapsed);
    return elapsed;
}

// ---- Registration table -----------------------------------------
static const JNINativeMethod kRegistry[] = {
    {"helloFromJNI",   "()Ljava/lang/String;",               (void*)fn_greeting},
    {"factorial",      "(I)I",                               (void*)fn_factorial},
    {"reverseString",  "(Ljava/lang/String;)Ljava/lang/String;", (void*)fn_reverse},
    {"sumArray",       "([I)I",                              (void*)fn_sum},
    {"matMul",         "([I[II)[I",                          (void*)fn_matmul},
    {"hasInvalidChars","(Ljava/lang/String;)Z",              (void*)fn_check},
    {"nativeBenchmark","(I)J",                               (void*)fn_benchmark},
};

JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void*) {
    JNIEnv* env = nullptr;
    if (vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6) != JNI_OK) return -1;
    jclass cls = env->FindClass("com/example/jnidemo/MainActivity");
    if (!cls) return -1;
    env->RegisterNatives(cls, kRegistry, sizeof(kRegistry) / sizeof(kRegistry[0]));
    return JNI_VERSION_1_6;
}
