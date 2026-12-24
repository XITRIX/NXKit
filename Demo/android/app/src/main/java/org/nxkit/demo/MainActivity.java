package org.nxkit.demo;

import org.libsdl.app.SDLActivity;
import android.content.res.Configuration;
import android.os.Build;
import android.view.View;
import android.view.WindowInsetsController;
import java.util.ArrayList;

/** SDL owns the Android surface, lifecycle, touch, mouse and gamepad input. */
public final class MainActivity extends SDLActivity {
    private static native void finishTextOverlay(long session, String value);

    public void showTextOverlay(long session, String initial, boolean multiline, boolean secure) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) {
                finishTextOverlay(session, null);
                return;
            }
            android.widget.EditText field = new android.widget.EditText(this);
            field.setSingleLine(!multiline);
            if (secure) field.setInputType(android.text.InputType.TYPE_CLASS_TEXT |
                    android.text.InputType.TYPE_TEXT_VARIATION_PASSWORD);
            field.setText(initial);
            field.setSelection(field.length());
            android.app.AlertDialog dialog = new android.app.AlertDialog.Builder(this)
                    .setView(field)
                    .setPositiveButton(android.R.string.ok,
                            (d, which) -> finishTextOverlay(session, field.getText().toString()))
                    .setNegativeButton(android.R.string.cancel, (d, which) -> finishTextOverlay(session, null))
                    .setOnCancelListener(d -> finishTextOverlay(session, null)).create();
            field.requestFocus();
            dialog.getWindow().setSoftInputMode(android.view.WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
            dialog.show();
        });
    }

    @Override
    protected String[] getArguments() {
        String mode = getIntent().getStringExtra("nxkit.shader_mode");
        if ("bake".equals(mode)) return new String[] { "--nxkit-shader-bake" };
        if ("validate".equals(mode))
            return new String[] { "--nxkit-shader-bake", "--nxkit-bundled-cache-only" };
        ArrayList<String> arguments = new ArrayList<>();
        String performance = getIntent().getStringExtra("nxkit.performance_mode");
        if ("fullscreen".equals(performance) || "no-pockets".equals(performance)
                || "no-glass".equals(performance) || "no-effects".equals(performance)
                || "lens".equals(performance) || "snapshot".equals(performance)) {
            arguments.add("--nxkit-performance=" + performance);
            int seconds = getIntent().getIntExtra("nxkit.performance_seconds", 30);
            arguments.add("--nxkit-performance-seconds=" + Math.max(12, Math.min(180, seconds)));
        }
        if (getIntent().getBooleanExtra("nxkit.profile", false))
            arguments.add("--nxkit-android-profile");
        if (getIntent().getBooleanExtra("nxkit.gpu_passes", false))
            arguments.add("--nxkit-android-gpu-passes");
        if (getIntent().getBooleanExtra("nxkit.intermediate", false))
            arguments.add("--nxkit-android-intermediate");
        if (getIntent().getBooleanExtra("nxkit.msaa", false))
            arguments.add("--nxkit-android-msaa");
        if (getIntent().getBooleanExtra("nxkit.bundled_only", false))
            arguments.add("--nxkit-bundled-cache-only");
        return arguments.toArray(new String[0]);
    }
    @Override
    protected String[] getLibraries() {
        return new String[] { "c++_shared", "SDL3", "main" };
    }

    @Override
    public void onConfigurationChanged(Configuration configuration) {
        super.onConfigurationChanged(configuration);
        updateSystemBars();
    }

    @Override
    public void onWindowFocusChanged(boolean focused) {
        super.onWindowFocusChanged(focused);
        if (focused) updateSystemBars();
    }

    private void updateSystemBars() {
        boolean light = (getResources().getConfiguration().uiMode
            & Configuration.UI_MODE_NIGHT_MASK) != Configuration.UI_MODE_NIGHT_YES;
        if (Build.VERSION.SDK_INT >= 30) {
            WindowInsetsController controller = getWindow().getInsetsController();
            if (controller != null) {
                int mask = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS
                    | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
                controller.setSystemBarsAppearance(light ? mask : 0, mask);
            }
        } else {
            View decor = getWindow().getDecorView();
            int mask = View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR;
            int flags = decor.getSystemUiVisibility();
            decor.setSystemUiVisibility(light ? flags | mask : flags & ~mask);
        }
    }
}
