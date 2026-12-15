package android.util;

/**
 * Thin TypedValue for Theme.resolveAttribute and dimension coerce.
 */
public class TypedValue {
    public static final int TYPE_NULL = 0x00;
    public static final int TYPE_REFERENCE = 0x01;
    public static final int TYPE_FLOAT = 0x04;
    public static final int TYPE_DIMENSION = 0x05;
    public static final int TYPE_INT_DEC = 0x10;
    public static final int TYPE_INT_COLOR_ARGB8 = 0x1c;

    /** Synthetic style id for framework default buttonStyle. */
    public static final int DEFAULT_BUTTON_STYLE = 0x01030001;

    public int type;
    public int data;

    /** Decode Res_value TYPE_DIMENSION complex data to a float (density 1). */
    public static float complexToFloat(int complex) {
        int mantissa = complex >> 8;
        int radix = (complex >> 4) & 0x3;
        switch (radix) {
            case 1:
                return (float) mantissa / 128.0f;
            case 2:
                return (float) mantissa / 32768.0f;
            case 3:
                return (float) mantissa / 8388608.0f;
            default:
                return (float) mantissa;
        }
    }

    /** Dimension → px at density 1 (mini-art bridge; no DisplayMetrics yet). */
    public static float complexToDimension(int complex) {
        return complexToFloat(complex);
    }

    public static int complexToDimensionPixelSize(int complex) {
        float value = complexToFloat(complex);
        if (value > 0.0f && value < 1.0f) {
            return 1;
        }
        return (int) value;
    }
}
