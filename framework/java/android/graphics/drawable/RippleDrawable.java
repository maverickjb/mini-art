package android.graphics.drawable;

import android.content.res.ColorStateList;

public class RippleDrawable extends DrawableWrapper {
    public RippleDrawable(ColorStateList color, Drawable content, Drawable mask) {
        super(content);
    }

    public void addDrawable(Drawable drawable) {
        if (mDrawable == null) {
            mDrawable = drawable;
        }
    }
}
