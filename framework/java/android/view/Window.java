package android.view;

import android.content.Context;
import android.content.res.TypedArray;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.Drawable;
import java.util.List;

/**
 * PhoneWindow stand-in. Native Activity.getWindow fills this object; AppCompat
 * installs its callback and later sets the content view through this class.
 */
public class Window {
    public interface Callback {
        boolean dispatchKeyEvent(KeyEvent event);

        boolean dispatchKeyShortcutEvent(KeyEvent event);

        boolean dispatchTouchEvent(MotionEvent event);

        boolean dispatchTrackballEvent(MotionEvent event);

        boolean dispatchGenericMotionEvent(MotionEvent event);

        boolean dispatchPopulateAccessibilityEvent(android.view.accessibility.AccessibilityEvent event);

        View onCreatePanelView(int featureId);

        boolean onCreatePanelMenu(int featureId, Menu menu);

        boolean onPreparePanel(int featureId, View view, Menu menu);

        boolean onMenuOpened(int featureId, Menu menu);

        boolean onMenuItemSelected(int featureId, MenuItem item);

        void onWindowAttributesChanged(WindowManager.LayoutParams attrs);

        void onContentChanged();

        void onWindowFocusChanged(boolean hasFocus);

        void onAttachedToWindow();

        void onDetachedFromWindow();

        void onPanelClosed(int featureId, Menu menu);

        boolean onSearchRequested();

        boolean onSearchRequested(SearchEvent searchEvent);

        ActionMode onWindowStartingActionMode(ActionMode.Callback callback);

        ActionMode onWindowStartingActionMode(ActionMode.Callback callback, int type);

        void onActionModeStarted(ActionMode mode);

        void onActionModeFinished(ActionMode mode);

        void onProvideKeyboardShortcuts(List<KeyboardShortcutGroup> data, Menu menu, int deviceId);

        void onPointerCaptureChanged(boolean hasCapture);
    }

    int flags;
    Object attributes;
    int statusBarColor;
    int navigationBarColor;
    View decor;
    /* Original host with android.R.id.content. AppCompat may move that id. */
    View contentParent;
    Callback callback;
    Context context;
    Drawable backgroundDrawable;
    int backgroundColor;
    boolean backgroundFromTheme;

    public Callback getCallback() {
        return callback;
    }

    public void setCallback(Callback callback) {
        this.callback = callback;
    }

    private native View installDecor();

    public View getDecorView() {
        View installed = installDecor();
        applyThemeBackground();
        return installed;
    }

    public native View peekDecorView();

    public native void addFlags(int flags);

    public native void clearFlags(int flags);

    public native Object getAttributes();

    public native void setStatusBarColor(int color);

    public native void setNavigationBarColor(int color);

    public boolean requestFeature(int featureId) {
        return true;
    }

    public boolean hasFeature(int featureId) {
        return false;
    }

    public void setFlags(int flags, int mask) {
        this.flags = (this.flags & ~mask) | (flags & mask);
    }

    /**
     * AOSP PhoneWindow.generateLayout reads {@code windowBackground} from the
     * activity theme and installs that drawable on the decor.
     */
    public void applyThemeBackground() {
        TypedArray styled;
        Drawable drawable;
        int color;

        if (backgroundDrawable != null && !backgroundFromTheme) {
            return;
        }
        if (context == null) {
            return;
        }
        styled = context.obtainStyledAttributes(new int[] { android.R.attr.windowBackground });
        drawable = styled.getDrawable(0);
        color = styled.getColor(0, 0);
        styled.recycle();
        if (drawable instanceof ColorDrawable) {
            color = ((ColorDrawable) drawable).getColor();
        }
        if (color == 0 && drawable == null) {
            return;
        }
        backgroundFromTheme = true;
        installBackgroundDrawable(drawable, color);
        android.util.Log.i("Window", "windowBackground color=" + backgroundColor);
    }

    public void setBackgroundDrawable(Drawable drawable) {
        backgroundFromTheme = false;
        installBackgroundDrawable(drawable, 0);
    }

    private void installBackgroundDrawable(Drawable drawable, int color) {
        backgroundDrawable = drawable;
        if (drawable instanceof ColorDrawable) {
            color = ((ColorDrawable) drawable).getColor();
        }
        if (color != 0) {
            backgroundColor = color;
        }
        if (decor != null) {
            if (drawable != null) {
                decor.setBackgroundDrawable(drawable);
            }
            if (backgroundColor != 0) {
                decor.setBackgroundColor(backgroundColor);
            }
        }
    }

    public native void setContentView(View view);

    public native void setContentView(int layoutResID);

    public View findViewById(int id) {
        return decor != null ? decor.findViewById(id) : null;
    }

    public View requireViewById(int id) {
        return findViewById(id);
    }

    public boolean superDispatchKeyEvent(KeyEvent event) {
        return false;
    }

    public void addOnFrameMetricsAvailableListener(Object listener, Object handler) {
    }

    public void removeOnFrameMetricsAvailableListener(Object listener) {
    }
}
