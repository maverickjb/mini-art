package android.view;

/** Placeholder insets object for AppCompat window setup. */
public class WindowInsets {
    public int getSystemWindowInsetLeft() {
        return 0;
    }

    public int getSystemWindowInsetTop() {
        return 0;
    }

    public int getSystemWindowInsetRight() {
        return 0;
    }

    public int getSystemWindowInsetBottom() {
        return 0;
    }

    public WindowInsets consumeSystemWindowInsets() {
        return this;
    }

    public WindowInsets replaceSystemWindowInsets(int left, int top, int right, int bottom) {
        return this;
    }

    public boolean isConsumed() {
        return false;
    }
}
