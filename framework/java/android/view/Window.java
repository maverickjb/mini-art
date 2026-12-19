package android.view;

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

    public Callback getCallback() {
        return callback;
    }

    public void setCallback(Callback callback) {
        this.callback = callback;
    }

    public native View getDecorView();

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

    public void setBackgroundDrawable(Drawable drawable) {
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
