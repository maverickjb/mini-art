package android.graphics.drawable;

/** Minimal color drawable so theme resource loads can return a Drawable. */
public class ColorDrawable extends Drawable {
    private int mColor;

    public ColorDrawable() {
    }

    public ColorDrawable(int color) {
        mColor = color;
    }

    public int getColor() {
        return mColor;
    }

    public void setColor(int color) {
        mColor = color;
    }

    @Override
    public int getResolvedColor() {
        return mTintColor != 0 ? mTintColor : mColor;
    }
}
