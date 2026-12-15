package android.content;

import android.content.res.Resources;
import android.content.res.TypedArray;
import android.util.AttributeSet;

/** Framework hierarchy class for mini-art. */
public class Context {
    public Resources getResources() {
        return Resources.getSystem();
    }

    public Resources.Theme getTheme() {
        return getResources().getTheme();
    }

    public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
            int defStyleRes) {
        return getTheme().obtainStyledAttributes(set, attrs, defStyleAttr, defStyleRes);
    }
}
