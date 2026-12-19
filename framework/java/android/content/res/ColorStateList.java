package android.content.res;

/** Single default color. AppCompat tint helpers pass this through TextView setters. */
public class ColorStateList {
    private final int mDefaultColor;

    public ColorStateList(int[][] states, int[] colors) {
        mDefaultColor = colors != null && colors.length > 0 ? colors[colors.length - 1] : 0;
    }

    public static ColorStateList valueOf(int color) {
        return new ColorStateList(new int[][] { new int[0] }, new int[] { color });
    }

    public int getDefaultColor() {
        return mDefaultColor;
    }

    public int getColorForState(int[] stateSet, int defaultColor) {
        return mDefaultColor;
    }

    public boolean isStateful() {
        return false;
    }

    public ColorStateList withAlpha(int alpha) {
        int color = (mDefaultColor & 0x00ffffff) | ((alpha & 0xff) << 24);
        return valueOf(color);
    }
}
