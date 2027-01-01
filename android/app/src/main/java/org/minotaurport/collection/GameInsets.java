package org.minotaurport.collection;

import android.os.Build;
import android.view.View;
import android.view.WindowInsets;

/** Keep SDL's rendering, resize events and touch coordinates in the same rectangle. */
final class GameInsets {
    private GameInsets() {}

    static void install(View layout) {
        if (Build.VERSION.SDK_INT < 28) return;
        layout.setOnApplyWindowInsetsListener((view, insets) -> {
            int left = 0, top = 0, right = 0, bottom = 0;
            if (Build.VERSION.SDK_INT >= 30) {
                // Use visible bars (including desktop captions), not the stable size of
                // hidden bars. Ordinary back-swipe edges should not shrink the game.
                android.graphics.Insets safe = insets.getInsets(WindowInsets.Type.systemBars()
                        | WindowInsets.Type.displayCutout() | WindowInsets.Type.mandatorySystemGestures());
                left = safe.left;
                top = safe.top;
                right = safe.right;
                bottom = safe.bottom;
            } else {
                android.view.DisplayCutout cutout = insets.getDisplayCutout();
                if (cutout != null) {
                    left = cutout.getSafeInsetLeft();
                    top = cutout.getSafeInsetTop();
                    right = cutout.getSafeInsetRight();
                    bottom = cutout.getSafeInsetBottom();
                }
            }
            if (view.getPaddingLeft() != left || view.getPaddingTop() != top
                    || view.getPaddingRight() != right || view.getPaddingBottom() != bottom) {
                view.setPadding(left, top, right, bottom);
            }
            // SDLSurface has its own listener. Forward the remaining insets so SDL
            // doesn't count our padding twice or lose unrelated insets such as IME.
            if (Build.VERSION.SDK_INT >= 30) return insets.inset(left, top, right, bottom);
            return insets;
        });
        layout.requestApplyInsets();
    }
}
