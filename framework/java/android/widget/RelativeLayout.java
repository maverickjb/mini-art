package android.widget;

import android.content.Context;
import android.view.ViewGroup;

/** Minimal RelativeLayout so inflate gets ViewGroup child fields. */
public class RelativeLayout extends ViewGroup {
    public RelativeLayout(Context context) {
        super(context);
    }

    public RelativeLayout(Context context, android.util.AttributeSet attrs) {
        super(context, attrs);
    }

    public RelativeLayout(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }
}
