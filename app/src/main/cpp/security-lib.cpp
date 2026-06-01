#include <jni.h>
#include <cstdio>
#include <cstring>
#include <android/log.h>
#include <sys/ptrace.h>
#include <unistd.h>

#define TAG_SEC "SecurityMonitor"
#define SEC_LOG_I(...) __android_log_print(ANDROID_LOG_INFO,  TAG_SEC, __VA_ARGS__)
#define SEC_LOG_W(...) __android_log_print(ANDROID_LOG_WARN,  TAG_SEC, __VA_ARGS__)
#define SEC_LOG_E(...) __android_log_print(ANDROID_LOG_ERROR, TAG_SEC, __VA_ARGS__)

/*
 * Status codes:
 *  0 — clean
 *  1 — tracer detected
 *  2 — suspicious library in memory
 *  3 — both signals present
 */

// ---------------------------------------------------------------
// Check 1: detect an attached tracer via ptrace(PTRACE_TRACEME)
// ---------------------------------------------------------------
static bool detectTracer() {
    errno = 0;
    long rc = ptrace(PTRACE_TRACEME, 0, nullptr, nullptr);
    if (rc == -1) {
        SEC_LOG_E("[TRACER] ptrace failed (errno=%d) — process likely supervised", errno);
        return true;
    }
    ptrace(PTRACE_DETACH, 0, nullptr, nullptr);
    SEC_LOG_I("[TRACER] no tracer detected via ptrace");
    return false;
}

// ---------------------------------------------------------------
// Check 2: scan /proc/self/maps for known instrumentation names
// ---------------------------------------------------------------
static bool detectSuspiciousLibraries() {
    FILE* mapsFd = fopen("/proc/self/maps", "r");
    if (!mapsFd) {
        SEC_LOG_W("[MAPS] could not open /proc/self/maps");
        return false;
    }

    static const char* watchlist[] = {
        "frida", "libfrida", "frida-agent",
        "xposed", "substrate",
        "gdbserver", "libgdb",
        "magisk",
        "lldb-server",
        nullptr
    };

    char entry[512];
    while (fgets(entry, sizeof(entry), mapsFd)) {
        for (int i = 0; watchlist[i] != nullptr; ++i) {
            if (strstr(entry, watchlist[i])) {
                SEC_LOG_E("[MAPS] match for '%s': %s", watchlist[i], entry);
                fclose(mapsFd);
                return true;
            }
        }
    }
    fclose(mapsFd);
    SEC_LOG_I("[MAPS] no suspicious entries found");
    return false;
}

// ---------------------------------------------------------------
// JNI export: isTracedNative()
// ---------------------------------------------------------------
extern "C"
JNIEXPORT jboolean JNICALL
Java_com_example_jnidemo_NativeSecurityManager_isTracedNative(
        JNIEnv*, jobject) {
    return detectTracer() ? JNI_TRUE : JNI_FALSE;
}

// ---------------------------------------------------------------
// JNI export: isMapsContaminated()
// ---------------------------------------------------------------
extern "C"
JNIEXPORT jboolean JNICALL
Java_com_example_jnidemo_NativeSecurityManager_isMapsContaminated(
        JNIEnv*, jobject) {
    return detectSuspiciousLibraries() ? JNI_TRUE : JNI_FALSE;
}

// ---------------------------------------------------------------
// JNI export: getSecurityStatus() → int (0/1/2/3)
// ---------------------------------------------------------------
extern "C"
JNIEXPORT jint JNICALL
Java_com_example_jnidemo_NativeSecurityManager_getSecurityStatus(
        JNIEnv*, jobject) {

    bool tracer  = detectTracer();
    bool libs    = detectSuspiciousLibraries();

    if (tracer && libs) {
        SEC_LOG_E("[STATUS] code 3 — dual signal");
        return 3;
    }
    if (tracer) {
        SEC_LOG_E("[STATUS] code 1 — tracer only");
        return 1;
    }
    if (libs) {
        SEC_LOG_E("[STATUS] code 2 — suspicious library only");
        return 2;
    }
    SEC_LOG_I("[STATUS] code 0 — environment clean");
    return 0;
}
