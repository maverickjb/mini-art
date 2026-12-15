package android.widget;

import android.content.Context;
import android.view.Gravity;

/**
 * Toast with Android-shaped gravity defaults. {@code makeText}/{@code show} stay native;
 * position comes from these Java fields via {@link #setGravity}.
 */
public class Toast {
    public static final int LENGTH_SHORT = 0;
    public static final int LENGTH_LONG = 1;

    protected CharSequence mText;
    protected int mDuration;
    /** Default matches Android: bottom edge, horizontally centered. */
    protected int mGravity = Gravity.CENTER_HORIZONTAL | Gravity.BOTTOM;
    protected int mXOffset;
    /**
     * Pixels from the gravity edge toward the center (Android {@code toast_y_offset}).
     * Toast is an overlay only — it must not reflow the activity layout.
     */
    protected int mYOffset = 64;

    public void setGravity(int gravity, int xOffset, int yOffset) {
        mGravity = gravity;
        mXOffset = xOffset;
        mYOffset = yOffset;
    }

    public int getGravity() {
        return mGravity;
    }

    public int getXOffset() {
        return mXOffset;
    }

    public int getYOffset() {
        return mYOffset;
    }

    public void setDuration(int duration) {
        mDuration = duration;
    }

    public int getDuration() {
        return mDuration;
    }

    public static native Toast makeText(Context context, CharSequence text, int duration);

    public static native Toast makeText(Context context, int resId, int duration);

    public native void show();
}
