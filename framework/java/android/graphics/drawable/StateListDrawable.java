package android.graphics.drawable;

/** Selector that keeps the last added item as the default state. */
public class StateListDrawable extends DrawableWrapper {
    public StateListDrawable() {
        super(null);
    }

    public void addState(int[] stateSet, Drawable drawable) {
        if (drawable != null) {
            mDrawable = drawable;
        }
    }
}
