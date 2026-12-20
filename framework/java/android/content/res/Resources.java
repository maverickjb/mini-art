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

    public native int getColor(int id);

    /** Resolve {@code @dimen} to px float (density 1 until DisplayMetrics exists). */
    public native float getDimension(int id);

    public native int getDimensionPixelSize(int id);

    /**
     * Theme for this Resources. Holds optional APK theme id; obtainStyledAttributes
     * fills only values present on the AttributeSet (including merged style=).
     */
    public static final class Theme {
        private final Resources mResources;
        /** APK theme style id, or 0 for framework defaults. */
        private int mThemeResId;

        Theme(Resources resources) {
            mResources = resources;
        }

        public void setTo(Theme other) {
            if (other != null) {
                mThemeResId = other.mThemeResId;
            }
        }

        public void applyStyle(int resid, boolean force) {
            if (resid != 0) {
                mThemeResId = resid;
            }
        }

        public int getThemeResId() {
            return mThemeResId;
        }

        public Resources getResources() {
            return mResources;
        }

        /**
         * Resolve a theme attribute. For mini-art, {@code android.R.attr.buttonStyle}
         * resolves to a synthetic default when no APK theme is set.
         *
         * @return true if {@code outValue} was filled
         */
        public boolean resolveAttribute(int resid, TypedValue outValue, boolean resolveRefs) {
            int hops = 0;

            if (outValue == null) {
                return false;
            }
            while (mThemeResId != 0 && hops++ < 8 && lookupStyleAttr(mThemeResId, resid, outValue)) {
                /* TYPE_ATTRIBUTE (?attr/...) points at another theme attribute. */
                if (!resolveRefs || outValue.type != 0x02) {
                    return true;
                }
                resid = outValue.data;
            }
            if (resid == android.R.attr.buttonStyle) {
                outValue.type = TypedValue.TYPE_REFERENCE;
                outValue.data = TypedValue.DEFAULT_BUTTON_STYLE;
                return true;
            }
            return false;
        }

        private native boolean lookupStyleAttr(int styleId, int attrId, TypedValue outValue);

        private boolean putStyledValue(TypedArray array, int index, TypedValue value) {
            int hops = 0;

            while (value.type == 0x02 && hops++ < 8) {
                TypedValue resolved = new TypedValue();
                if (!resolveAttribute(value.data, resolved, true)) {
                    return false;
                }
                value = resolved;
            }
            if (value.type == TypedValue.TYPE_REFERENCE) {
                array.putResource(index, value.data);
            } else if (value.type == TypedValue.TYPE_DIMENSION) {
                array.putDimension(index, value.data);
            } else if (value.type == TypedValue.TYPE_FLOAT) {
                array.putFloat(index, Float.intBitsToFloat(value.data));
            } else if (value.type == 0x12) {
                array.putBoolean(index, value.data != 0);
            } else if (value.type >= 0x1c && value.type <= 0x1f) {
                array.putColor(index, value.data);
            } else {
                array.putInt(index, value.data);
            }
            return true;
        }

        private boolean fillFromStyle(TypedArray array, int index, int styleId, int attr) {
            TypedValue value = new TypedValue();
            if (styleId == 0 || !lookupStyleAttr(styleId, attr, value)) {
                return false;
            }
            return putStyledValue(array, index, value);
        }

        private void fillFromTheme(TypedArray array, int index, int attr) {
            fillFromStyle(array, index, mThemeResId, attr);
        }

        /**
         * XML wins, then defStyleRes, then the style named by defStyleAttr.
         * Theme bags fill whatever is still missing so AppCompat can read theme attrs.
         */
        public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
                int defStyleRes) {
            TypedArray array = new TypedArray(mResources, attrs);
            int defStyle = 0;
            if (attrs == null) {
                return array;
            }
            if (mThemeResId == 0 && defStyleRes != 0) {
                applyStyle(defStyleRes, true);
            }
            if (defStyleAttr != 0) {
                TypedValue resolved = new TypedValue();
                if (resolveAttribute(defStyleAttr, resolved, true)
                        && resolved.type == TypedValue.TYPE_REFERENCE) {
                    defStyle = resolved.data;
                }
            }
            for (int i = 0; i < attrs.length; i++) {
                int attr = attrs[i];
                String name = attrLocalName(attr);
                boolean filled = false;
                if (name != null && set instanceof XmlAttributeSet) {
                    XmlAttributeSet xml = (XmlAttributeSet) set;
                    if (xml.hasAttribute(name)) {
                        fillFromAttributeSet(array, i, attr, xml);
                        filled = true;
                    }
                } else if (name != null && set != null) {
                    filled = fillFromAttributeSetIfPresent(array, i, attr, name, set);
                }
                if (!filled && defStyleRes != 0) {
                    filled = fillFromStyle(array, i, defStyleRes, attr);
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

        private String attrLocalName(int attr) {
            if (attr == android.R.attr.textColor) {
                return "textColor";
            }
            if (attr == android.R.attr.textSize) {
                return "textSize";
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
