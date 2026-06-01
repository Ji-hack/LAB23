package com.example.jnidemo;

import androidx.appcompat.app.AppCompatActivity;
import android.os.Bundle;
import android.widget.TextView;

public class MainActivity extends AppCompatActivity {

    // Native utility declarations
    public native String  helloFromJNI();
    public native int     factorial(int n);
    public native String  reverseString(String s);
    public native int     sumArray(int[] values);
    public native int[]   matMul(int[] A, int[] B, int N);
    public native boolean hasInvalidChars(String s);
    public native long    nativeBenchmark(int iterations);

    static { System.loadLibrary("native-lib"); }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        // Security display views
        TextView tvSecStatus  = findViewById(R.id.tvSecStatus);
        TextView tvSecDetail  = findViewById(R.id.tvSecDetail);
        TextView tvTraceCheck = findViewById(R.id.tvTraceCheck);
        TextView tvMapsCheck  = findViewById(R.id.tvMapsCheck);

        // Utility output views
        TextView tvHello   = findViewById(R.id.tvHello);
        TextView tvFact    = findViewById(R.id.tvFact);
        TextView tvReverse = findViewById(R.id.tvReverse);
        TextView tvArray   = findViewById(R.id.tvArray);
        TextView tvMatrix  = findViewById(R.id.tvMatrix);
        TextView tvCheck   = findViewById(R.id.tvCheck);
        TextView tvBench   = findViewById(R.id.tvBench);

        // Initialise the security guard
        NativeSecurityManager guard = new NativeSecurityManager();

        int    statusCode  = guard.getSecurityStatus();
        String statusLabel = guard.getStatusLabel();
        int    statusColor = guard.getStatusColor();

        tvSecStatus.setText("Security status: " + statusLabel);
        tvSecStatus.setTextColor(statusColor);

        boolean traceDetected = guard.isTracedNative();
        boolean mapsDetected  = guard.isMapsContaminated();

        tvTraceCheck.setText("ptrace check : " + (traceDetected ? "SUSPICIOUS ⚠" : "PASS ✓"));
        tvTraceCheck.setTextColor(traceDetected ? 0xFFB71C1C : 0xFF1B5E20);

        tvMapsCheck.setText("/proc/maps check : " + (mapsDetected ? "SUSPICIOUS ⚠" : "PASS ✓"));
        tvMapsCheck.setTextColor(mapsDetected ? 0xFFB71C1C : 0xFF1B5E20);

        tvSecDetail.setText(resolveStatusMessage(statusCode));

        if (guard.isEnvironmentSafe()) {
            runDemos(tvHello, tvFact, tvReverse, tvArray, tvMatrix, tvCheck, tvBench);
        } else {
            String blocked = "[blocked — untrusted environment]";
            tvHello.setText(blocked);   tvFact.setText(blocked);
            tvReverse.setText(blocked); tvArray.setText(blocked);
            tvMatrix.setText(blocked);  tvCheck.setText(blocked);
            tvBench.setText(blocked);
        }
    }

    private void runDemos(TextView tvHello, TextView tvFact, TextView tvReverse,
                          TextView tvArray, TextView tvMatrix, TextView tvCheck,
                          TextView tvBench) {

        tvHello.setText(helloFromJNI());

        int fact = factorial(7);
        tvFact.setText(fact >= 0 ? "7! = " + fact : "Factorial error: code " + fact);

        tvReverse.setText("Reversed: " + reverseString("Android JNI"));

        int[] dataset = {5, 15, 25, 35, 45};
        tvArray.setText("Sum {5,15,25,35,45} = " + sumArray(dataset));

        int sz = 2;
        int[] matA = {1, 2, 3, 4};
        int[] matB = {5, 6, 7, 8};
        int[] matC = matMul(matA, matB, sz);
        tvMatrix.setText(
                "Matrix A×B =\n" +
                "[" + matC[0] + ", " + matC[1] + "]\n" +
                "[" + matC[2] + ", " + matC[3] + "]"
        );

        String probe = "hello<world";
        tvCheck.setText("\"" + probe + "\" — forbidden chars: " + hasInvalidChars(probe));

        final int ROUNDS = 1_000_000;
        long nativeTime = nativeBenchmark(ROUNDS);
        long t0 = System.nanoTime();
        long acc = 0;
        for (int i = 1; i <= ROUNDS; i++) acc += i;
        long javaTime = System.nanoTime() - t0;
        tvBench.setText("Benchmark " + ROUNDS + " iterations\n"
                + "Java  : " + javaTime + " ns\n"
                + "C++   : " + nativeTime + " ns");
    }

    private String resolveStatusMessage(int code) {
        switch (code) {
            case NativeSecurityManager.STATUS_OK:
                return "No anomaly detected. Native functions are enabled.";
            case NativeSecurityManager.STATUS_TRACE_DETECTED:
                return "A debugger appears to be attached (ptrace). Sensitive functions are disabled.";
            case NativeSecurityManager.STATUS_MAPS_SUSPICIOUS:
                return "An instrumentation library was found in process memory (Frida, Xposed…). Functions disabled.";
            case NativeSecurityManager.STATUS_BOTH_SIGNALS:
                return "Both signals detected: active tracer and suspicious library. Full lockdown.";
            default:
                return "Undetermined status.";
        }
    }
}
