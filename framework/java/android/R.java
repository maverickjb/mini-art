package android;

/**
 * Thin framework resource ids for mini-art Theme / TypedArray.
 * Attr ids match AOSP {@code com.android.internal.R.attr} / {@code android.R.attr}
 * where we already decode those keys from style bags.
 */
public final class R {
    private R() {
    }

    public static final class attr {
        public static final int textSize = 0x01010095;
        public static final int textStyle = 0x01010097;
        public static final int textColor = 0x01010098;
        public static final int background = 0x010100d4;
        public static final int gravity = 0x010100af;
        public static final int buttonStyle = 0x01010048;
        public static final int textAllCaps = 0x0101038c;

        private attr() {
        }
    }

    /**
     * Indices into {@link styleable#TextView} for {@code obtainStyledAttributes}.
     */
    public static final class styleable {
        public static final int[] TextView = {
                attr.textColor,
                attr.textSize,
                attr.gravity,
                attr.textAllCaps,
                attr.background,
        };
        public static final int TextView_textColor = 0;
        public static final int TextView_textSize = 1;
        public static final int TextView_gravity = 2;
        public static final int TextView_textAllCaps = 3;
        public static final int TextView_background = 4;

        private styleable() {
        }
    }
}
