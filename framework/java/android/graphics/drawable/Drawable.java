package android.graphics.drawable;

import android.content.res.ColorStateList;
import android.graphics.PorterDuff;

public abstract class Drawable {
    ColorStateList mTintList;
    int mTintColor;

    public int getMinimumWidth() {
        return 0;
    }

    public int getMinimumHeight() {
        return 0;
    }

    public Drawable mutate() {
        return this;
    }

    public void setTint(int tintColor) {
        setTintList(ColorStateList.valueOf(tintColor));
    }

    public void setTintList(ColorStateList tint) {
        mTintList = tint;
        mTintColor = tint != null ? tint.getDefaultColor() : 0;
        onTintChanged();
    }

    public void setTintMode(PorterDuff.Mode tintMode) {
    }

    void onTintChanged() {
    }

    /** Solid fill after tint, or 0 when this drawable has no solid color. */
    public int getResolvedColor() {
        return mTintColor;
    }

    /** Corner radius in px, or 0 when the shape is square. */
    public float getResolvedCornerRadius() {
        return 0.0f;
    }
}
