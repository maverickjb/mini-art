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
        public static final int textAppearance = 0x01010034;
        public static final int textAppearanceSmall = 0x01010042;
        public static final int textViewStyle = 0x01010084;
        public static final int textSize = 0x01010095;
        public static final int textStyle = 0x01010097;
        public static final int textColor = 0x01010098;
        public static final int fontFamily = 0x010103ac;
        public static final int background = 0x010100d4;
        public static final int padding = 0x010100d5;
        public static final int paddingLeft = 0x010100d6;
        public static final int paddingTop = 0x010100d7;
        public static final int paddingRight = 0x010100d8;
        public static final int paddingBottom = 0x010100d9;
        public static final int layout_margin = 0x010100f6;
        public static final int layout_marginLeft = 0x010100f7;
        public static final int layout_marginTop = 0x010100f8;
        public static final int layout_marginRight = 0x010100f9;
        public static final int layout_marginBottom = 0x010100fa;
        public static final int colorBackground = 0x01010031;
        public static final int textColorPrimary = 0x01010036;
        public static final int buttonStyle = 0x01010048;
        public static final int windowBackground = 0x01010054;
        public static final int gravity = 0x010100af;
        public static final int minWidth = 0x0101013f;
        public static final int minHeight = 0x01010140;
        public static final int textAppearanceButton = 0x01010207;
        public static final int textAllCaps = 0x0101038c;
        public static final int textColorTertiary = 0x01010212;
        public static final int colorButtonNormal = 0x0101042b;
        public static final int buttonCornerRadius = 0x01010575;

        private attr() {
        }
    }

    /**
     * Indices into {@link styleable#TextView} / {@link styleable#View} for
     * {@code obtainStyledAttributes}.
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

        public static final int[] View = {
                attr.padding,
                attr.paddingLeft,
                attr.paddingTop,
                attr.paddingRight,
                attr.paddingBottom,
                attr.layout_margin,
                attr.layout_marginLeft,
                attr.layout_marginTop,
                attr.layout_marginRight,
                attr.layout_marginBottom,
                attr.minWidth,
                attr.minHeight,
        };
        public static final int View_padding = 0;
        public static final int View_paddingLeft = 1;
        public static final int View_paddingTop = 2;
        public static final int View_paddingRight = 3;
        public static final int View_paddingBottom = 4;
        public static final int View_layout_margin = 5;
        public static final int View_layout_marginLeft = 6;
        public static final int View_layout_marginTop = 7;
        public static final int View_layout_marginRight = 8;
        public static final int View_layout_marginBottom = 9;
        public static final int View_minWidth = 10;
        public static final int View_minHeight = 11;

        private styleable() {
        }
    }
}
