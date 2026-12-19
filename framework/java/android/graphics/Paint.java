package android.graphics;

/**
 * Paint stores text size for drawing and measurement. Glyph width and font
 * metrics come from the platform fonts that the display uses.
 */
public class Paint {

    public enum Align {
        LEFT,
        CENTER,
        RIGHT
    }

    public enum Style {
        FILL,
        STROKE,
        FILL_AND_STROKE
    }

    /**
     * Font metrics in pixels. Ascent and top are negative above the baseline.
     */
    public static class FontMetrics {
        public float top;
        public float ascent;
        public float descent;
        public float bottom;
        public float leading;
    }

    float textSize;
    int color;
    int alpha;
    Object shader;
    Object textAlign;
    Object style;
    float strokeWidth;
    Object typeface;

    public Paint() {
    }

    public Paint(int flags) {
    }

    public void setTextSize(float textSize) {
        this.textSize = textSize;
    }

    public float getTextSize() {
        return textSize;
    }

    public float measureText(String text) {
        return measureTextNative(text, -1);
    }

    public float measureText(CharSequence text) {
        return measureText(text != null ? text.toString() : "");
    }

    /**
     * Width of {@code text} after wrapping to {@code maxWidth} pixels.
     * A negative max width leaves the line unbroken.
     */
    public float measureText(String text, int maxWidth) {
        return measureTextNative(text, maxWidth);
    }

    public float measureTextHeight(String text, int maxWidth) {
        return measureTextHeightNative(text, maxWidth);
    }

    public float getFontMetrics(FontMetrics metrics) {
        return getFontMetricsNative(metrics);
    }

    public FontMetrics getFontMetrics() {
        FontMetrics metrics = new FontMetrics();
        getFontMetrics(metrics);
        return metrics;
    }

    private native float measureTextNative(String text, int maxWidth);

    private native float measureTextHeightNative(String text, int maxWidth);

    private native float getFontMetricsNative(FontMetrics metrics);
}
