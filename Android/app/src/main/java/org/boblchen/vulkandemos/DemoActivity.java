package org.boblchen.vulkandemos;

import android.app.NativeActivity;
import android.os.Build;
import android.os.Bundle;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.View;
import android.view.WindowManager;

public final class DemoActivity extends NativeActivity {
    // android_main reads these fields on its own thread during super.onCreate().
    private int sample;
    private int frames;
    private int run;
    private int exercise;

    @Override protected void onCreate(Bundle state) {
        sample = getIntent().getIntExtra("sample", -1);
        if (BuildConfig.DEBUG) {
            frames = getIntent().getIntExtra("frames", 0);
            run = getIntent().getIntExtra("run", 0);
            exercise = getIntent().getBooleanExtra("exercise", false) ? 1 : 0;
        }
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController insets = getWindow().getInsetsController();
            if (insets != null) {
                insets.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
                insets.hide(WindowInsets.Type.systemBars());
            }
        } else {
            hideLegacyBars();
        }
    }

    @SuppressWarnings("deprecation")
    private void hideLegacyBars() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION);
    }
}
