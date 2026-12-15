package android.content.res;

import android.util.AttributeSet;
import android.util.TypedValue;
import android.util.XmlAttributeSet;

/**
 * Thin Resources for mini-art. Style/value bags still live in C; Theme carries
 * framework defaults (buttonStyle) until a full theme arsc exists.
 */
public class Resources {
    private static Resources sSystem;
    private final Theme mTheme;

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

    /** Fresh Theme instance (e.g. ContextThemeWrapper); starts from framework defaults. */
    public Theme newTheme() {
        return new Theme(this);
    }

    /**
     * Theme for this Resources. Holds optional APK theme id; resolves
     * {@code buttonStyle} defaults when the APK has no theme.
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
            if (outValue == null) {
                return false;
            }
            if (resid == android.R.attr.buttonStyle) {
                outValue.type = TypedValue.TYPE_REFERENCE;
                outValue.data = TypedValue.DEFAULT_BUTTON_STYLE;
                return true;
            }
            return false;
        }

        /**
         * AttributeSet values win; else defStyleAttr (e.g. buttonStyle) supplies
         * framework defaults for missing entries.
         */
        public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
                int defStyleRes) {
            TypedArray array = new TypedArray(attrs);
            boolean useButtonDefaults = defStyleAttr == android.R.attr.buttonStyle
                    || defStyleRes == TypedValue.DEFAULT_BUTTON_STYLE;
            if (attrs == null) {
                return array;
            }
            for (int i = 0; i < attrs.length; i++) {
                int attr = attrs[i];
                String name = attrLocalName(attr);
                if (name != null && set instanceof XmlAttributeSet) {
                    XmlAttributeSet xml = (XmlAttributeSet) set;
                    if (xml.hasAttribute(name)) {
                        fillFromAttributeSet(array, i, attr, set);
                        continue;
                    }
                } else if (name != null && set != null) {
                    if (fillFromAttributeSetIfPresent(array, i, attr, name, set)) {
                        continue;
                    }
                }
                if (useButtonDefaults) {
                    fillButtonDefault(array, i, attr);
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
            return null;
        }

        private void fillFromAttributeSet(TypedArray array, int index, int attr, AttributeSet set) {
            if (attr == android.R.attr.textSize) {
                array.putFloat(index, set.getAttributeFloatValue(null, "textSize", 28.0f));
            } else if (attr == android.R.attr.textAllCaps) {
                array.putBoolean(index, set.getAttributeIntValue(null, "textAllCaps", 0) != 0);
            } else if (attr == android.R.attr.textColor || attr == android.R.attr.background) {
                array.putColor(index, set.getAttributeIntValue(null, attrLocalName(attr), 0));
            } else {
                array.putInt(index, set.getAttributeIntValue(null, attrLocalName(attr), 0));
            }
        }

        private boolean fillFromAttributeSetIfPresent(TypedArray array, int index, int attr,
                String name, AttributeSet set) {
            int sentinel = 0x7f000001;
            if (attr == android.R.attr.textSize) {
                float v = set.getAttributeFloatValue(null, name, Float.NaN);
                if (Float.isNaN(v)) {
                    return false;
                }
                array.putFloat(index, v);
                return true;
            }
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

        /**
         * Framework default Widget.Button when the APK theme does not define buttonStyle.
         * Light Material-ish solid: blue fill, white label (fits app-debug page_bg).
         */
        private void fillButtonDefault(TypedArray array, int index, int attr) {
            if (attr == android.R.attr.textColor) {
                array.putColor(index, 0xffffffff);
            } else if (attr == android.R.attr.background) {
                array.putColor(index, 0xff1e88e5);
            }
        }
    }
}
