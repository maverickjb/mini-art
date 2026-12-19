package android.widget;

import android.content.Context;
import android.view.ViewGroup;

/**
 * FrameLayout: children are positioned with {@link LayoutParams#gravity}
 * ({@code android:layout_gravity}), not LinearLayout orientation.
 */
public class FrameLayout extends ViewGroup {
    public static class LayoutParams extends ViewGroup.MarginLayoutParams {
        public LayoutParams(int width, int height) {
            super(width, height);
        }

        public LayoutParams(int width, int height, int gravity) {
            super(width, height);
            this.gravity = gravity;
        }

        public LayoutParams(ViewGroup.LayoutParams source) {
            super(source);
        }

        public LayoutParams(ViewGroup.MarginLayoutParams source) {
            super(source);
        }
    }

    public FrameLayout(Context context) {
        super(context);
    }

    public FrameLayout(Context context, android.util.AttributeSet attrs) {
        super(context, attrs);
    }

    public FrameLayout(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }

    public void setForeground(android.graphics.drawable.Drawable foreground) {
    }

    public void setForegroundGravity(int foregroundGravity) {
    }
}
