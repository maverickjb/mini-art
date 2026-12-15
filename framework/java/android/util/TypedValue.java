package android.util;

/**
 * Thin TypedValue for Theme.resolveAttribute.
 */
public class TypedValue {
    public static final int TYPE_NULL = 0x00;
    public static final int TYPE_REFERENCE = 0x01;
    public static final int TYPE_INT_COLOR_ARGB8 = 0x1c;

    /** Synthetic style id for framework default buttonStyle. */
    public static final int DEFAULT_BUTTON_STYLE = 0x01030001;

    public int type;
    public int data;
}
