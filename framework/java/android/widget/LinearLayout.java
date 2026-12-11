package android.widget;

import android.content.Context;
import android.view.ViewGroup;

/** Orientation-aware ViewGroup used by inflated linear layouts. */
public class LinearLayout extends ViewGroup {
    public static final int HORIZONTAL = 0;
    public static final int VERTICAL = 1;

    protected int mOrientation = HORIZONTAL;

    public LinearLayout(Context context) {
        super(context);
    }

    public void setOrientation(int orientation) {
        mOrientation = orientation;
    }

    public int getOrientation() {
        return mOrientation;
    }
}
