package android.graphics.drawable;

/**
 * Rectangle shape used by AppCompat button backgrounds.
 * Solid color and corner radius come from the inflated {@code <shape>}.
 */
public class GradientDrawable extends Drawable {
    public static final int RECTANGLE = 0;

    private int mColor;
    private float mCornerRadius;

    public void setShape(int shape) {
    }

    public void setColor(int color) {
        mColor = color;
    }

    public void setCornerRadius(float radius) {
        mCornerRadius = radius;
    }

    public int getColor() {
        return mTintColor != 0 ? mTintColor : mColor;
    }

    public float getCornerRadius() {
        return mCornerRadius;
    }

    @Override
    public int getResolvedColor() {
        return getColor();
    }

    @Override
    public float getResolvedCornerRadius() {
        return mCornerRadius;
    }
}
