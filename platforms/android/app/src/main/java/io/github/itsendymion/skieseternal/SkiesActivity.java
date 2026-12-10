package io.github.itsendymion.skieseternal;

import android.content.Context;
import android.content.Intent;
import android.content.pm.ApplicationInfo;
import android.os.Bundle;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;

import dev.encounter.aurora.AuroraSurface;

import org.libsdl.app.SDLActivity;
import org.libsdl.app.SDLSurface;

/**
 * SDL's activity, loading the game library and using aurora's surface.
 *
 * <p>A debuggable build also takes a command line from the intent that starts it, for
 * scripted runs (tools/android/bench.py): {@code --esa args <a>,<b>,...} is the port's
 * argv after the program name (with --disc the launcher is skipped, as on a desktop), and
 * {@code --esa env KEY=VALUE,...} sets environment variables (SKIES_FPS and the like)
 * before the game starts. A release build ignores both, so no other app can start the
 * game with options.
 */
public class SkiesActivity extends SDLActivity {
    private static final String TAG = "skies::activity";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        if (debuggable()) {
            String[] env = getIntent().getStringArrayExtra("env");
            if (env != null) {
                for (String pair : env) {
                    int eq = pair.indexOf('=');
                    if (eq <= 0) {
                        Log.w(TAG, "env entry without KEY=: " + pair);
                        continue;
                    }
                    try {
                        Os.setenv(pair.substring(0, eq), pair.substring(eq + 1), true);
                        Log.i(TAG, "env " + pair);
                    } catch (ErrnoException e) {
                        Log.w(TAG, "env " + pair + ": " + e);
                    }
                }
            }
        }
        super.onCreate(savedInstanceState);
    }

    @Override
    protected String[] getArguments() {
        Intent intent = getIntent();
        String[] args = debuggable() && intent != null ? intent.getStringArrayExtra("args") : null;
        if (args == null) {
            return new String[0];
        }
        Log.i(TAG, "command line from the intent: " + String.join(" ", args));
        return args;
    }

    @Override
    protected String[] getLibraries() {
        // SDL is linked statically into libmain.so on Android.
        return new String[] {"main"};
    }

    @Override
    protected SDLSurface createSDLSurface(Context context) {
        return new AuroraSurface(context);
    }

    private boolean debuggable() {
        return (getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0;
    }
}
