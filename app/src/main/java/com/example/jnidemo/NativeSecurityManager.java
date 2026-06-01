package com.example.jnidemo;

import android.util.Log;

/**
 * RuntimeGuard wraps the native security library and exposes
 * a clean Java API for querying the integrity of the current process.
 */
public class NativeSecurityManager {

    private static final String TAG = "RuntimeGuard";

    // Integrity status codes
    public static final int STATUS_OK              = 0;
    public static final int STATUS_TRACE_DETECTED  = 1;
    public static final int STATUS_MAPS_SUSPICIOUS = 2;
    public static final int STATUS_BOTH_SIGNALS    = 3;

    static {
        System.loadLibrary("security-lib");
    }

    // Native declarations
    public native boolean isTracedNative();
    public native boolean isMapsContaminated();
    public native int     getSecurityStatus();

    /** Returns a human-readable label for the current status code. */
    public String getStatusLabel() {
        switch (getSecurityStatus()) {
            case STATUS_OK:              return "Environment clean (code 0)";
            case STATUS_TRACE_DETECTED:  return "Tracer attached (code 1)";
            case STATUS_MAPS_SUSPICIOUS: return "Suspicious library in memory (code 2)";
            case STATUS_BOTH_SIGNALS:    return "Dual signal — tracer + library (code 3)";
            default:                     return "Unknown status";
        }
    }

    /** Returns true only when no integrity issues are detected. */
    public boolean isEnvironmentSafe() {
        int result = getSecurityStatus();
        Log.i(TAG, "isEnvironmentSafe → code=" + result);
        return result == STATUS_OK;
    }

    /** Maps each status code to a display color. */
    public int getStatusColor() {
        switch (getSecurityStatus()) {
            case STATUS_OK:              return 0xFF1B5E20; // deep green
            case STATUS_TRACE_DETECTED:  return 0xFFB71C1C; // deep red
            case STATUS_MAPS_SUSPICIOUS: return 0xFFE65100; // deep orange
            case STATUS_BOTH_SIGNALS:    return 0xFF4A148C; // deep purple
            default:                     return 0xFF424242; // dark grey
        }
    }
}
