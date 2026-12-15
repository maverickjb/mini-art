package android.content.res;

import android.util.AttributeSet;
import android.util.TypedValue;
import android.util.XmlAttributeSet;

/**
 * Thin Resources for mini-art. Style/value bags still live in C; Theme resolves
 * AttributeSet (+ merged style=) into TypedArray until a full theme arsc exists.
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
         * AttributeSet values win (XML attrs + merged {@code style=} bags).
         * No invented framework colors — missing attrs stay unset in the array.
         * {@code defStyleAttr}/{@code defStyleRes} reserved for real theme bags.
         */
        public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
                int defStyleRes) {
            TypedArray array = new TypedArray(attrs);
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
                    }
                } else if (name != null && set != null) {
                    fillFromAttributeSetIfPresent(array, i, attr, name, set);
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

    }
}
