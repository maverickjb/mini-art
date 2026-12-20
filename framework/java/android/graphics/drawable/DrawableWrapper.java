package android.graphics.drawable;

import android.content.res.ColorStateList;
import android.graphics.PorterDuff;

/** Shared unwrap/tint forwarding for inset, ripple, and selector drawables. */
public abstract class DrawableWrapper extends Drawable {
    Drawable mDrawable;

    public DrawableWrapper(Drawable drawable) {
        mDrawable = drawable;
    }

    public Drawable getDrawable() {
        return mDrawable;
    }

    public void setDrawable(Drawable drawable) {
        mDrawable = drawable;
    }

    @Override
    public void setTintList(ColorStateList tint) {
        super.setTintList(tint);
        if (mDrawable != null) {
            mDrawable.setTintList(tint);
        }
    }

    @Override
    public void setTintMode(PorterDuff.Mode tintMode) {
        if (mDrawable != null) {
            mDrawable.setTintMode(tintMode);
        }
    }

    @Override
    public int getResolvedColor() {
        if (mTintColor != 0) {
            return mTintColor;
        }
        return mDrawable != null ? mDrawable.getResolvedColor() : 0;
    }

    @Override
    public float getResolvedCornerRadius() {
        return mDrawable != null ? mDrawable.getResolvedCornerRadius() : 0.0f;
    }
}
