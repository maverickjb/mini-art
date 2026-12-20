package android.content.res;

import android.util.TypedValue;

/**
 * API 28 framework style and value bags that are not packaged in the APK.
 * Values come from AOSP {@code themes_material.xml}, {@code styles_material.xml},
 * {@code colors_material.xml}, and {@code dimens_material.xml}.
 */
final class FrameworkResources {
    static final int THEME_MATERIAL_LIGHT = 0x01030237;
    static final int THEME_MATERIAL_LIGHT_NO_ACTION_BAR = 0x01030241;
    static final int WIDGET_MATERIAL_BUTTON = 0x01030258;
    static final int WIDGET_MATERIAL_LIGHT_BUTTON = 0x01030299;
    static final int WIDGET_TEXT_VIEW = 0x01030022;
    static final int WIDGET_MATERIAL_TEXT_VIEW = 0x01030287;
    static final int WIDGET_MATERIAL_LIGHT_TEXT_VIEW = 0x010302cb;
    static final int TEXT_APPEARANCE_MATERIAL = 0x010301ed;
    static final int TEXT_APPEARANCE_MATERIAL_WIDGET_BUTTON = 0x01030215;
    static final int TEXT_APPEARANCE_MATERIAL_BUTTON = 0x010301ee;
    static final int TEXT_APPEARANCE_MATERIAL_SMALL = 0x01030206;

    static final int COLOR_WHITE = 0x0106000b;
    static final int COLOR_BACKGROUND_MATERIAL_LIGHT = 0x01060043;
    static final int COLOR_BTN_DEFAULT_MATERIAL_LIGHT = 0x01060054;
    static final int COLOR_MATERIAL_GREY_50 = 0x010600e7;
    static final int COLOR_PRIMARY_TEXT_DEFAULT_MATERIAL_LIGHT = 0x0106010f;
    static final int COLOR_TEXT_COLOR_PRIMARY = 0x0106015f;
    /* Non-public AOSP id; default state is #8a000000. */
    static final int COLOR_SECONDARY_TEXT_MATERIAL_LIGHT = 0x01060f02;

    /*
     * Non-public API 28 ids are not in the SDK stubs. Style bags keep the
     * resolved AOSP values for those references: 14sp and sans-serif-medium.
     * The button background stays a reference so callers can distinguish a
     * drawable id from a color id.
     */
    static final int DRAWABLE_BTN_DEFAULT_MATERIAL = 0x01080f01;

    private static final int ATTR_COLOR_BACKGROUND = 0x01010031;
    private static final int ATTR_TEXT_COLOR_PRIMARY = 0x01010036;
    private static final int ATTR_BUTTON_STYLE = 0x01010048;
    private static final int ATTR_WINDOW_BACKGROUND = 0x01010054;
    private static final int ATTR_TEXT_APPEARANCE = 0x01010034;
    private static final int ATTR_TEXT_APPEARANCE_SMALL = 0x01010042;
    private static final int ATTR_TEXT_VIEW_STYLE = 0x01010084;
    private static final int ATTR_TEXT_SIZE = 0x01010095;
    private static final int ATTR_TEXT_COLOR = 0x01010098;
    private static final int ATTR_TEXT_COLOR_TERTIARY = 0x01010212;
    private static final int ATTR_GRAVITY = 0x010100af;
    private static final int ATTR_BACKGROUND = 0x010100d4;
    private static final int ATTR_MIN_WIDTH = 0x0101013f;
    private static final int ATTR_MIN_HEIGHT = 0x01010140;
    private static final int ATTR_TEXT_APPEARANCE_BUTTON = 0x01010207;
    private static final int ATTR_TEXT_ALL_CAPS = 0x0101038c;
    private static final int ATTR_FONT_FAMILY = 0x010103ac;
    private static final int ATTR_COLOR_BUTTON_NORMAL = 0x0101042b;
    private static final int ATTR_BUTTON_CORNER_RADIUS = 0x01010575;

    /** 14sp, 2dp, 48dp, and 88dp at the complex dimension encoding used by TypedValue. */
    private static final int DIMEN_14SP = (14 << 8) | TypedValue.COMPLEX_UNIT_SP;
    private static final int DIMEN_2DP = (2 << 8) | TypedValue.COMPLEX_UNIT_DIP;
    private static final int DIMEN_48DP = (48 << 8) | TypedValue.COMPLEX_UNIT_DIP;
    private static final int DIMEN_88DP = (88 << 8) | TypedValue.COMPLEX_UNIT_DIP;

    private FrameworkResources() {
    }

    static int styleParent(int styleId) {
        if (styleId == THEME_MATERIAL_LIGHT_NO_ACTION_BAR) {
            return THEME_MATERIAL_LIGHT;
        }
        if (styleId == WIDGET_MATERIAL_LIGHT_BUTTON) {
            return WIDGET_MATERIAL_BUTTON;
        }
        if (styleId == WIDGET_MATERIAL_LIGHT_TEXT_VIEW) {
            return WIDGET_MATERIAL_TEXT_VIEW;
        }
        if (styleId == WIDGET_MATERIAL_TEXT_VIEW) {
            return WIDGET_TEXT_VIEW;
        }
        if (styleId == TEXT_APPEARANCE_MATERIAL_WIDGET_BUTTON) {
            return TEXT_APPEARANCE_MATERIAL_BUTTON;
        }
        if (styleId == TEXT_APPEARANCE_MATERIAL_BUTTON) {
            return TEXT_APPEARANCE_MATERIAL;
        }
        return 0;
    }

    static boolean hasStyle(int styleId) {
        return styleId == THEME_MATERIAL_LIGHT
                || styleId == THEME_MATERIAL_LIGHT_NO_ACTION_BAR
                || styleId == WIDGET_MATERIAL_BUTTON
                || styleId == WIDGET_MATERIAL_LIGHT_BUTTON
                || styleId == WIDGET_TEXT_VIEW
                || styleId == WIDGET_MATERIAL_TEXT_VIEW
                || styleId == WIDGET_MATERIAL_LIGHT_TEXT_VIEW
                || styleId == TEXT_APPEARANCE_MATERIAL
                || styleId == TEXT_APPEARANCE_MATERIAL_SMALL
                || styleId == TEXT_APPEARANCE_MATERIAL_WIDGET_BUTTON
                || styleId == TEXT_APPEARANCE_MATERIAL_BUTTON;
    }

    static boolean lookupStyleAttr(int styleId, int attrId, TypedValue outValue) {
        if (outValue == null) {
            return false;
        }
        if (styleId == THEME_MATERIAL_LIGHT) {
            if (attrId == ATTR_COLOR_BACKGROUND) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, COLOR_BACKGROUND_MATERIAL_LIGHT, 0);
            }
            if (attrId == ATTR_TEXT_COLOR_PRIMARY) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, COLOR_TEXT_COLOR_PRIMARY, 0);
            }
            if (attrId == ATTR_BUTTON_STYLE) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, WIDGET_MATERIAL_LIGHT_BUTTON, 0);
            }
            if (attrId == ATTR_WINDOW_BACKGROUND) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_COLOR_BACKGROUND, 0);
            }
            if (attrId == ATTR_TEXT_APPEARANCE_BUTTON) {
                return fill(outValue, TypedValue.TYPE_REFERENCE,
                        TEXT_APPEARANCE_MATERIAL_WIDGET_BUTTON, 0);
            }
            if (attrId == ATTR_COLOR_BUTTON_NORMAL) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, COLOR_BTN_DEFAULT_MATERIAL_LIGHT, 0);
            }
            if (attrId == ATTR_BUTTON_CORNER_RADIUS) {
                /* AOSP Theme.Material.Light: @dimen/control_corner_material (2dp). */
                return fill(outValue, TypedValue.TYPE_DIMENSION, DIMEN_2DP, 0);
            }
            if (attrId == ATTR_TEXT_VIEW_STYLE) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, WIDGET_MATERIAL_LIGHT_TEXT_VIEW, 0);
            }
            if (attrId == ATTR_TEXT_APPEARANCE_SMALL) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, TEXT_APPEARANCE_MATERIAL_SMALL, 0);
            }
            if (attrId == ATTR_TEXT_COLOR_TERTIARY) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, COLOR_SECONDARY_TEXT_MATERIAL_LIGHT, 0);
            }
            return false;
        }
        if (styleId == WIDGET_TEXT_VIEW) {
            if (attrId == ATTR_TEXT_APPEARANCE) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_TEXT_APPEARANCE_SMALL, 0);
            }
            return false;
        }
        if (styleId == TEXT_APPEARANCE_MATERIAL_SMALL) {
            if (attrId == ATTR_TEXT_SIZE) {
                return fill(outValue, TypedValue.TYPE_DIMENSION, DIMEN_14SP, 0);
            }
            if (attrId == ATTR_TEXT_COLOR) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_TEXT_COLOR_TERTIARY, 0);
            }
            return false;
        }
        if (styleId == WIDGET_MATERIAL_BUTTON) {
            if (attrId == ATTR_TEXT_APPEARANCE) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_TEXT_APPEARANCE_BUTTON, 0);
            }
            if (attrId == ATTR_GRAVITY) {
                return fill(outValue, TypedValue.TYPE_INT_HEX, 0x11, 0);
            }
            if (attrId == ATTR_BACKGROUND) {
                return fill(outValue, TypedValue.TYPE_REFERENCE, DRAWABLE_BTN_DEFAULT_MATERIAL, 0);
            }
            if (attrId == ATTR_MIN_WIDTH) {
                return fill(outValue, TypedValue.TYPE_DIMENSION, DIMEN_88DP, 0);
            }
            if (attrId == ATTR_MIN_HEIGHT) {
                return fill(outValue, TypedValue.TYPE_DIMENSION, DIMEN_48DP, 0);
            }
            return false;
        }
        if (styleId == TEXT_APPEARANCE_MATERIAL) {
            if (attrId == ATTR_TEXT_COLOR) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_TEXT_COLOR_PRIMARY, 0);
            }
            return false;
        }
        if (styleId == TEXT_APPEARANCE_MATERIAL_BUTTON) {
            if (attrId == ATTR_TEXT_SIZE) {
                return fill(outValue, TypedValue.TYPE_DIMENSION, DIMEN_14SP, 0);
            }
            if (attrId == ATTR_TEXT_COLOR) {
                return fill(outValue, TypedValue.TYPE_ATTRIBUTE, ATTR_TEXT_COLOR_PRIMARY, 0);
            }
            if (attrId == ATTR_TEXT_ALL_CAPS) {
                return fill(outValue, TypedValue.TYPE_INT_BOOLEAN, 0xffffffff, 0);
            }
            if (attrId == ATTR_FONT_FAMILY) {
                return fillString(outValue, "sans-serif-medium", 0);
            }
            return false;
        }
        return false;
    }

    static boolean getValue(int id, TypedValue outValue) {
        if (outValue == null) {
            return false;
        }
        if (id == COLOR_WHITE) {
            return fill(outValue, TypedValue.TYPE_INT_COLOR_ARGB8, 0xffffffff, id);
        }
        if (id == COLOR_BACKGROUND_MATERIAL_LIGHT) {
            return fill(outValue, TypedValue.TYPE_REFERENCE, COLOR_MATERIAL_GREY_50, id);
        }
        if (id == COLOR_MATERIAL_GREY_50) {
            return fill(outValue, TypedValue.TYPE_INT_COLOR_ARGB8, 0xfffafafa, id);
        }
        if (id == COLOR_PRIMARY_TEXT_DEFAULT_MATERIAL_LIGHT) {
            return fill(outValue, TypedValue.TYPE_INT_COLOR_ARGB8, 0xde000000, id);
        }
        /* Color state lists stay XML resources; getColor uses the default state. */
        if (id == COLOR_TEXT_COLOR_PRIMARY || id == COLOR_BTN_DEFAULT_MATERIAL_LIGHT
                || id == COLOR_SECONDARY_TEXT_MATERIAL_LIGHT) {
            return fill(outValue, TypedValue.TYPE_STRING, 0, id);
        }
        if (id == DRAWABLE_BTN_DEFAULT_MATERIAL) {
            return fill(outValue, TypedValue.TYPE_STRING, 0, id);
        }
        return false;
    }

    static boolean isFrameworkDrawable(int id) {
        return id == DRAWABLE_BTN_DEFAULT_MATERIAL;
    }

    /** Default-state color for a framework color-state list, or 0 if unknown. */
    static int defaultColor(int id) {
        if (id == COLOR_TEXT_COLOR_PRIMARY || id == COLOR_PRIMARY_TEXT_DEFAULT_MATERIAL_LIGHT) {
            return 0xde000000;
        }
        if (id == COLOR_BTN_DEFAULT_MATERIAL_LIGHT) {
            return 0xffd6d7d7;
        }
        if (id == COLOR_MATERIAL_GREY_50 || id == COLOR_BACKGROUND_MATERIAL_LIGHT) {
            return 0xfffafafa;
        }
        if (id == COLOR_WHITE) {
            return 0xffffffff;
        }
        if (id == COLOR_SECONDARY_TEXT_MATERIAL_LIGHT) {
            return 0x8a000000;
        }
        return 0;
    }

    static String getString(int id) {
        return null;
    }

    private static boolean fill(TypedValue outValue, int type, int data, int resourceId) {
        outValue.type = type;
        outValue.data = data;
        /*
         * Inline style values have no resource id. References keep the target id
         * so TypedArray.getResourceId can return @color / @style / @drawable.
         */
        if (type == TypedValue.TYPE_REFERENCE) {
            outValue.resourceId = data;
        } else {
            outValue.resourceId = resourceId;
        }
        outValue.assetCookie = 0;
        outValue.string = null;
        return true;
    }

    private static boolean fillString(TypedValue outValue, String text, int resourceId) {
        fill(outValue, TypedValue.TYPE_STRING, 0, resourceId);
        outValue.string = text;
        return true;
    }
}
