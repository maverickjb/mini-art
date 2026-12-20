package android.content.res;

import android.util.AttributeSet;
import android.util.DisplayMetrics;
import android.util.TypedValue;
import android.util.XmlAttributeSet;

/**
 * Thin Resources for mini-art. Style/value bags still live in C; Theme resolves
 * AttributeSet (+ merged style=) into TypedArray. Dimension coerce is Java-owned
 * ({@link TypedArray#getDimensionPixelSize} / {@link TypedValue}).
 */
public class Resources {
    private static Resources sSystem;
    private final Theme mTheme;
    private final DisplayMetrics mMetrics = new DisplayMetrics();
    /** Cached by the native getConfiguration path. */
    Configuration configuration;

    public Resources() {
        mTheme = new Theme(this);
    }

    public static Resources getSystem() {
        if (sSystem == null) {
            sSystem = new Resources();
        }
        return sSystem;
    }

    public Theme getTheme() {
        return mTheme;
    }

    public DisplayMetrics getDisplayMetrics() {
        return mMetrics;
    }

    /** Fresh Theme instance (e.g. ContextThemeWrapper); starts from framework defaults. */
    public Theme newTheme() {
        return new Theme(this);
    }

    public native String getString(int id);

    /** Resolve a color resource, including framework colors and selector defaults. */
    public int getColor(int id) {
        TypedValue value = new TypedValue();
        int fallback;

        if (!resolveValue(id, value, true)) {
            return 0;
        }
        if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            return value.data;
        }
        fallback = FrameworkResources.defaultColor(value.resourceId != 0 ? value.resourceId : id);
        if (fallback != 0) {
            return fallback;
        }
        return FrameworkResources.defaultColor(id);
    }

    /**
     * Color from a resolved TypedValue. Color-state-list XML uses the default
     * state; a drawable id is never treated as a color.
     */
    public int resolveColor(TypedValue value) {
        int fallback;

        if (value == null) {
            return 0;
        }
        if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            return value.data;
        }
        fallback = FrameworkResources.defaultColor(value.resourceId);
        if (fallback != 0) {
            return fallback;
        }
        if (value.type == TypedValue.TYPE_REFERENCE && value.data != 0) {
            TypedValue resolved = new TypedValue();
            if (resolveValue(value.data, resolved, true)) {
                return resolveColor(resolved);
            }
        }
        return 0;
    }

    /** Resolve {@code @dimen} to px float (density 1 until DisplayMetrics exists). */
    public float getDimension(int id) {
        TypedValue value = new TypedValue();
        if (!resolveValue(id, value, true)) {
            return 0.0f;
        }
        if (value.type == TypedValue.TYPE_DIMENSION) {
            return TypedValue.complexToDimension(value.data);
        }
        if (value.type == TypedValue.TYPE_FLOAT) {
            return Float.intBitsToFloat(value.data);
        }
        return (float) value.data;
    }

    public int getDimensionPixelSize(int id) {
        float value = getDimension(id);
        if (value > 0.0f && value < 1.0f) {
            return 1;
        }
        return (int) value;
    }

    public android.graphics.drawable.Drawable getDrawable(int id) {
        return getDrawable(id, null);
    }

    public android.graphics.drawable.Drawable getDrawable(int id, Theme theme) {
        TypedValue value = new TypedValue();
        android.view.LayoutInflater.InflateNode node;
        android.graphics.drawable.Drawable inflated;

        if (!resolveValue(id, value, true)) {
            return new android.graphics.drawable.ColorDrawable(0);
        }
        if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            return new android.graphics.drawable.ColorDrawable(value.data);
        }
        if (FrameworkResources.isFrameworkDrawable(id)) {
            inflated = android.graphics.drawable.DrawableInflater.inflateFramework(id, this,
                    theme != null ? theme : mTheme);
            if (inflated != null) {
                android.util.Log.i("Drawable", "id=" + id
                        + " tag=framework"
                        + " color=" + inflated.getResolvedColor()
                        + " radius=" + (int) inflated.getResolvedCornerRadius());
                return inflated;
            }
        }
        node = decodeXml(id);
        if (node != null && node.name != null && !"vector".equals(node.name)) {
            inflated = android.graphics.drawable.DrawableInflater.inflate(node, this,
                    theme != null ? theme : mTheme);
            if (inflated != null) {
                android.util.Log.i("Drawable", "id=" + id
                        + " tag=" + node.name
                        + " color=" + inflated.getResolvedColor()
                        + " radius=" + (int) inflated.getResolvedCornerRadius());
                return inflated;
            }
        }
        /* Vector XML and unknown drawables keep the platform vector class name
         * so AppCompat's startup VectorDrawableCompat check can succeed. */
        return new android.graphics.drawable.VectorDrawable();
    }

    /** Decode a compiled drawable XML resource into an inflate tree. */
    native android.view.LayoutInflater.InflateNode decodeXml(int id);

    /**
     * Look up one APK resource value. Framework ids are resolved in Java.
     */
    native boolean getApkValue(int id, TypedValue outValue);

    /**
     * Retrieve a resource value. When {@code resolveRefs} is true, {@code @}
     * references are walked until a non-reference value or a bag/XML resource.
     * Matches the API 28 {@code Resources.getValue} signature used by AppCompat.
     */
    public void getValue(int id, TypedValue outValue, boolean resolveRefs) {
        if (!resolveValue(id, outValue, resolveRefs)) {
            throw new RuntimeException("Resource not found: " + id);
        }
    }

    boolean resolveValue(int id, TypedValue outValue, boolean resolveRefs) {
        int hops = 0;

        if (outValue == null || id == 0) {
            return false;
        }
        if (!getApkValue(id, outValue) && !FrameworkResources.getValue(id, outValue)) {
            return false;
        }
        outValue.resourceId = id;
        while (resolveRefs && outValue.type == TypedValue.TYPE_REFERENCE && hops++ < 20) {
            int next = outValue.data;
            if (next == 0 || next == id) {
                break;
            }
            TypedValue resolved = new TypedValue();
            if (!getApkValue(next, resolved) && !FrameworkResources.getValue(next, resolved)) {
                /* Style bags and missing ids stay as the last reference. */
                break;
            }
            resolved.resourceId = next;
            copyInto(outValue, resolved);
            id = next;
        }
        return true;
    }

    private static TypedValue copyInto(TypedValue dest, TypedValue src) {
        dest.type = src.type;
        dest.data = src.data;
        dest.resourceId = src.resourceId;
        dest.assetCookie = src.assetCookie;
        dest.string = src.string;
        return dest;
    }

    /**
     * Theme for this Resources. Holds applied style ids and resolves attributes
     * through parent styles, {@code ?attr} references, and {@code @resource} values.
     */
    public static final class Theme {
        private final Resources mResources;
        /** Last applied theme/style id, or 0 when only framework defaults apply. */
        private int mThemeResId;
        private int[] mAppliedStyles = new int[4];
        private int mAppliedCount;

        Theme(Resources resources) {
            mResources = resources;
        }

        public void setTo(Theme other) {
            if (other != null) {
                mThemeResId = other.mThemeResId;
                mAppliedCount = other.mAppliedCount;
                mAppliedStyles = new int[other.mAppliedStyles.length];
                System.arraycopy(other.mAppliedStyles, 0, mAppliedStyles, 0, other.mAppliedCount);
            }
        }

        public void applyStyle(int resid, boolean force) {
            if (resid == 0) {
                return;
            }
            if (!force && mAppliedCount > 0) {
                return;
            }
            if (mAppliedCount == mAppliedStyles.length) {
                int[] grown = new int[mAppliedStyles.length * 2];
                System.arraycopy(mAppliedStyles, 0, grown, 0, mAppliedCount);
                mAppliedStyles = grown;
            }
            mAppliedStyles[mAppliedCount++] = resid;
            mThemeResId = resid;
            logResolvedAttributes();
        }

        public int getThemeResId() {
            return mThemeResId;
        }

        public Resources getResources() {
            return mResources;
        }

        /**
         * Resolve a theme attribute. {@code ?attr} is always walked. When
         * {@code resolveRefs} is true, {@code @} references are walked as well.
         * The result is never {@link TypedValue#TYPE_ATTRIBUTE}.
         *
         * @return true if {@code outValue} was filled
         */
        public boolean resolveAttribute(int resid, TypedValue outValue, boolean resolveRefs) {
            int hops = 0;

            if (outValue == null) {
                return false;
            }
            if (!lookupThemeAttr(resid, outValue)) {
                return false;
            }
            while (hops++ < 20) {
                if (outValue.type == TypedValue.TYPE_ATTRIBUTE) {
                    int attr = outValue.data;
                    if (!lookupThemeAttr(attr, outValue)) {
                        return false;
                    }
                    continue;
                }
                if (resolveRefs && outValue.type == TypedValue.TYPE_REFERENCE) {
                    TypedValue resolved = new TypedValue();
                    if (!mResources.resolveValue(outValue.data, resolved, true)) {
                        return true;
                    }
                    copyInto(outValue, resolved);
                    continue;
                }
                return true;
            }
            return false;
        }

        private boolean lookupThemeAttr(int attrId, TypedValue outValue) {
            int i;

            for (i = mAppliedCount - 1; i >= 0; i--) {
                if (lookupStyleTree(mAppliedStyles[i], attrId, outValue)) {
                    return true;
                }
            }
            if (lookupStyleTree(FrameworkResources.THEME_MATERIAL_LIGHT, attrId, outValue)) {
                return true;
            }
            return false;
        }

        private boolean lookupStyleTree(int styleId, int attrId, TypedValue outValue) {
            int depth = 0;

            while (styleId != 0 && depth++ < 32) {
                if (lookupStyleAttr(styleId, attrId, outValue)) {
                    return true;
                }
                styleId = styleParent(styleId);
            }
            return false;
        }

        private int styleParent(int styleId) {
            int parent = getApkStyleParent(styleId);
            if (parent >= 0) {
                return parent;
            }
            return FrameworkResources.styleParent(styleId);
        }

        private boolean lookupStyleAttr(int styleId, int attrId, TypedValue outValue) {
            if (lookupApkStyleAttr(styleId, attrId, outValue)) {
                return true;
            }
            return FrameworkResources.lookupStyleAttr(styleId, attrId, outValue);
        }

        private native boolean lookupApkStyleAttr(int styleId, int attrId, TypedValue outValue);

        /** APK style parent, or -1 when {@code styleId} is not in the APK table. */
        private native int getApkStyleParent(int styleId);

        private void logResolvedAttributes() {
            logResolved("windowBackground", android.R.attr.windowBackground);
            logResolved("textColorPrimary", android.R.attr.textColorPrimary);
            logResolved("textViewStyle", android.R.attr.textViewStyle);
            logResolved("colorButtonNormal", android.R.attr.colorButtonNormal);
            logResolved("buttonCornerRadius", android.R.attr.buttonCornerRadius);
            logResolved("buttonStyle", android.R.attr.buttonStyle);
        }

        private void logResolved(String name, int attr) {
            TypedValue value = new TypedValue();
            if (!resolveAttribute(attr, value, true)) {
                android.util.Log.i("Theme", name + " unresolved theme=" + mThemeResId);
                return;
            }
            android.util.Log.i("Theme", name + " theme=" + mThemeResId
                    + " type=" + value.type
                    + " data=" + value.data
                    + " res=" + value.resourceId);
        }

        private boolean resolveStyledValue(TypedValue value) {
            int hops = 0;

            if (value == null) {
                return false;
            }
            while (hops++ < 20) {
                if (value.type == TypedValue.TYPE_ATTRIBUTE) {
                    TypedValue resolved = new TypedValue();
                    if (!resolveAttribute(value.data, resolved, true)) {
                        return false;
                    }
                    copyInto(value, resolved);
                    continue;
                }
                if (value.type == TypedValue.TYPE_REFERENCE) {
                    TypedValue resolved = new TypedValue();
                    if (value.data == 0) {
                        return false;
                    }
                    if (!mResources.resolveValue(value.data, resolved, true)) {
                        /* Unresolved bag or drawable stays a reference. */
                        return true;
                    }
                    if (resolved.type == TypedValue.TYPE_REFERENCE && resolved.data == value.data) {
                        return true;
                    }
                    copyInto(value, resolved);
                    continue;
                }
                return true;
            }
            return false;
        }

        private boolean putStyledValue(TypedArray array, int index, TypedValue value) {
            if (!resolveStyledValue(value)) {
                return false;
            }
            array.putValue(index, value);
            return true;
        }

        private boolean fillFromStyle(TypedArray array, int index, int styleId, int attr) {
            TypedValue value = new TypedValue();
            if (styleId == 0 || !lookupStyleTree(styleId, attr, value)) {
                return false;
            }
            return putStyledValue(array, index, value);
        }

        private void fillFromTheme(TypedArray array, int index, int attr) {
            TypedValue value = new TypedValue();
            if (!lookupThemeAttr(attr, value)) {
                return;
            }
            putStyledValue(array, index, value);
        }

        /**
         * AOSP order: XML attribute, XML {@code style}, default style, then theme.
         * {@code defStyleAttr} supplies the default style when the theme names one;
         * otherwise {@code defStyleRes} is used.
         */
        public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
                int defStyleRes) {
            TypedArray array = new TypedArray(mResources, attrs, this);
            int xmlStyle = 0;
            int defStyle = defStyleRes;
            if (attrs == null) {
                return array;
            }
            if (set != null) {
                xmlStyle = set.getAttributeResourceValue(null, "style", 0);
            }
            if (defStyleAttr != 0) {
                TypedValue resolved = new TypedValue();
                if (resolveAttribute(defStyleAttr, resolved, false)
                        && resolved.type == TypedValue.TYPE_REFERENCE && resolved.data != 0) {
                    defStyle = resolved.data;
                }
            }
            for (int i = 0; i < attrs.length; i++) {
                int attr = attrs[i];
                String name = attrLocalName(attr);
                boolean filled = false;
                if (set instanceof XmlAttributeSet) {
                    filled = fillFromXmlAttribute(array, i, attr, name, (XmlAttributeSet) set);
                } else if (name != null && set != null) {
                    filled = fillFromAttributeSetIfPresent(array, i, attr, name, set);
                }
                if (!filled && xmlStyle != 0) {
                    filled = fillFromStyle(array, i, xmlStyle, attr);
                }
                if (!filled && defStyle != 0) {
                    filled = fillFromStyle(array, i, defStyle, attr);
                }
                if (!filled) {
                    fillFromTheme(array, i, attr);
                }
            }
            return array;
        }

        private boolean fillFromXmlAttribute(TypedArray array, int index, int attr, String name,
                XmlAttributeSet xml) {
            int found = xml.findAttribute(attr, name);
            TypedValue value = new TypedValue();
            int type;

            if (found < 0) {
                return false;
            }
            name = xml.getAttributeName(found);
            type = xml.getAttributeType(name);
            if (type == XmlAttributeSet.TYPE_ATTRIBUTE) {
                value.type = TypedValue.TYPE_ATTRIBUTE;
                value.data = xml.getAttributeIntValue(null, name, 0);
            } else if (type == XmlAttributeSet.TYPE_RESOURCE) {
                value.type = TypedValue.TYPE_REFERENCE;
                value.data = xml.getAttributeResourceValue(null, name, 0);
                value.resourceId = value.data;
            } else if (type == XmlAttributeSet.TYPE_DIMENSION) {
                value.type = TypedValue.TYPE_DIMENSION;
                value.data = xml.getAttributeDimensionValue(null, name, 0);
            } else if (type == XmlAttributeSet.TYPE_FLOAT) {
                value.type = TypedValue.TYPE_FLOAT;
                value.data = Float.floatToIntBits(xml.getAttributeFloatValue(null, name, 0.0f));
            } else if (type == XmlAttributeSet.TYPE_STRING) {
                value.type = TypedValue.TYPE_STRING;
                value.string = xml.getAttributeValue(null, name);
            } else if (attr == android.R.attr.textAllCaps) {
                value.type = TypedValue.TYPE_INT_BOOLEAN;
                value.data = xml.getAttributeIntValue(null, name, 0) != 0 ? -1 : 0;
            } else if (attr == android.R.attr.textColor || attr == android.R.attr.background) {
                value.type = TypedValue.TYPE_INT_COLOR_ARGB8;
                value.data = xml.getAttributeIntValue(null, name, 0);
            } else {
                value.type = TypedValue.TYPE_INT_DEC;
                value.data = xml.getAttributeIntValue(null, name, 0);
            }
            return putStyledValue(array, index, value);
        }

        private String attrLocalName(int attr) {
            if (attr == android.R.attr.textAppearance) {
                return "textAppearance";
            }
            if (attr == android.R.attr.textColor) {
                return "textColor";
            }
            if (attr == android.R.attr.textSize) {
                return "textSize";
            }
            if (attr == android.R.attr.fontFamily) {
                return "fontFamily";
            }
            if (attr == android.R.attr.gravity) {
                return "gravity";
            }
            if (attr == android.R.attr.textAllCaps) {
                return "textAllCaps";
            }
            if (attr == android.R.attr.background) {
                return "background";
            }
            if (attr == android.R.attr.padding) {
                return "padding";
            }
            if (attr == android.R.attr.paddingLeft) {
                return "paddingLeft";
            }
            if (attr == android.R.attr.paddingTop) {
                return "paddingTop";
            }
            if (attr == android.R.attr.paddingRight) {
                return "paddingRight";
            }
            if (attr == android.R.attr.paddingBottom) {
                return "paddingBottom";
            }
            if (attr == android.R.attr.layout_margin) {
                return "layout_margin";
            }
            if (attr == android.R.attr.layout_marginLeft) {
                return "layout_marginLeft";
            }
            if (attr == android.R.attr.layout_marginTop) {
                return "layout_marginTop";
            }
            if (attr == android.R.attr.layout_marginRight) {
                return "layout_marginRight";
            }
            if (attr == android.R.attr.layout_marginBottom) {
                return "layout_marginBottom";
            }
            if (attr == android.R.attr.minWidth) {
                return "minWidth";
            }
            if (attr == android.R.attr.minHeight) {
                return "minHeight";
            }
            return null;
        }

        private boolean isDimensionAttr(int attr) {
            return attr == android.R.attr.padding || attr == android.R.attr.paddingLeft
                    || attr == android.R.attr.paddingTop || attr == android.R.attr.paddingRight
                    || attr == android.R.attr.paddingBottom || attr == android.R.attr.layout_margin
                    || attr == android.R.attr.layout_marginLeft
                    || attr == android.R.attr.layout_marginTop
                    || attr == android.R.attr.layout_marginRight
                    || attr == android.R.attr.layout_marginBottom
                    || attr == android.R.attr.minWidth || attr == android.R.attr.minHeight
                    || attr == android.R.attr.textSize;
        }

        private void fillFromAttributeSet(TypedArray array, int index, int attr,
                XmlAttributeSet set) {
            String name = attrLocalName(attr);
            int type = set.getAttributeType(name);
            if (attr == android.R.attr.textAllCaps) {
                array.putBoolean(index, set.getAttributeIntValue(null, name, 0) != 0);
                return;
            }
            if (type == XmlAttributeSet.TYPE_RESOURCE) {
                array.putResource(index, set.getAttributeResourceValue(null, name, 0));
                return;
            }
            if (type == XmlAttributeSet.TYPE_DIMENSION) {
                array.putDimension(index, set.getAttributeDimensionValue(null, name, 0));
                return;
            }
            if (attr == android.R.attr.textSize) {
                if (type == XmlAttributeSet.TYPE_FLOAT) {
                    array.putFloat(index, set.getAttributeFloatValue(null, name, 28.0f));
                } else {
                    array.putInt(index, set.getAttributeIntValue(null, name, 0));
                }
                return;
            }
            if (attr == android.R.attr.textColor || attr == android.R.attr.background) {
                array.putColor(index, set.getAttributeIntValue(null, name, 0));
                return;
            }
            if (isDimensionAttr(attr)) {
                array.putInt(index, set.getAttributeIntValue(null, name, 0));
                return;
            }
            array.putInt(index, set.getAttributeIntValue(null, name, 0));
        }

        private boolean fillFromAttributeSetIfPresent(TypedArray array, int index, int attr,
                String name, AttributeSet set) {
            if (attr == android.R.attr.textSize) {
                float v = set.getAttributeFloatValue(null, name, Float.NaN);
                if (!Float.isNaN(v)) {
                    array.putFloat(index, v);
                    return true;
                }
            }
            int res = set.getAttributeResourceValue(null, name, 0);
            if (res != 0) {
                array.putResource(index, res);
                return true;
            }
            int sentinel = 0x7f000001;
            int v = set.getAttributeIntValue(null, name, sentinel);
            if (v == sentinel) {
                return false;
            }
            if (attr == android.R.attr.textAllCaps) {
                array.putBoolean(index, v != 0);
            } else if (attr == android.R.attr.textColor || attr == android.R.attr.background) {
                array.putColor(index, v);
            } else {
                array.putInt(index, v);
            }
            return true;
        }

    }
}
