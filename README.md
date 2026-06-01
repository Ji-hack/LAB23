# Android JNI Security Demo

A demonstration project showcasing **Java Native Interface (JNI)** integration with runtime security checks in Android.

## Overview

This app bridges Java and C++ via JNI to expose utility functions while protecting them behind a native security layer that detects debuggers and instrumentation frameworks at runtime.

## Features

- **Native Utility Functions** — string manipulation, arithmetic, matrix operations, benchmarking
- **Runtime Integrity Checks** — ptrace-based debugger detection and `/proc/self/maps` scanning
- **Security Gate** — all sensitive native functions are blocked when a suspicious environment is detected

## Project Structure

```
app/src/main/
├── java/com/example/jnidemo/
│   ├── MainActivity.java          # Entry point, UI binding
│   └── RuntimeGuard.java          # Java wrapper for native security checks
└── cpp/
    ├── native-lib.cpp             # JNI utility functions
    ├── security-lib.cpp           # Native security monitor
    └── CMakeLists.txt
```

## Security Checks

| Check | Method | Description |
|---|---|---|
| Debugger detection | `ptrace(PTRACE_TRACEME)` | Fails if another tracer is already attached |
| Memory scan | `/proc/self/maps` | Looks for Frida, Xposed, Magisk, GDB signatures |

**Status codes returned by `getSecurityStatus()`:**

| Code | Meaning |
|---|---|
| 0 | Clean environment |
| 1 | Debugger/tracer detected |
| 2 | Suspicious library in memory |
| 3 | Both signals detected |

## Build

Requires Android Studio with NDK and CMake installed.

```bash
./gradlew assembleDebug
```

## Tech Stack

- Java + C++ via JNI
- Android NDK / CMake
- `ptrace` syscall
- `/proc/self/maps` parsing
