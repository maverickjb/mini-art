package android.content.res;

import android.util.TypedValue;

/**
 * TypedArray for one {@code obtainStyledAttributes} request.
 * Entries keep the resolved Android type, data, resource id, and string.
 */
public final class TypedArray {
    private final Resources mResources;
    private final Resources.Theme mTheme;
    private final int[] mAttrs;
    private final int[] mTypes;
    private final int[] mInts;
    private final int[] mResourceIds;
    private final float[] mFloats;
    private final String[] mStrings;
    private final boolean[] mPresent;
    private final int mLength;

    static final int TYPE_INT = 1;
    static final int TYPE_FLOAT = 2;
    static final int TYPE_BOOLEAN = 3;
    static final int TYPE_COLOR = 4;
    static final int TYPE_DIMENSION = 5;
    static final int TYPE_RESOURCE = 6;
    static final int TYPE_STRING = 7;

    TypedArray(Resources resources, int[] attrs) {
        this(resources, attrs, null);
    }

    TypedArray(Resources resources, int[] attrs, Resources.Theme theme) {
        mResources = resources;
        mTheme = theme;
        mAttrs = attrs;
        mLength = attrs != null ? attrs.length : 0;
        mTypes = new int[mLength];
        mInts = new int[mLength];
        mResourceIds = new int[mLength];
        mFloats = new float[mLength];
        mStrings = new String[mLength];
        mPresent = new boolean[mLength];
    }

    private void mark(int index, int type, int resourceId) {
        mTypes[index] = type;
        mResourceIds[index] = resourceId;
        mPresent[index] = true;
    }

    void putInt(int index, int value) {
        putInt(index, value, 0);
    }

    void putInt(int index, int value, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mInts[index] = value;
        mark(index, TYPE_INT, resourceId);
    }

    void putColor(int index, int value) {
        putColor(index, value, 0);
    }

    void putColor(int index, int value, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mInts[index] = value;
        mark(index, TYPE_COLOR, resourceId);
    }

    void putFloat(int index, float value) {
        putFloat(index, value, 0);
    }

    void putFloat(int index, float value, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mFloats[index] = value;
        mark(index, TYPE_FLOAT, resourceId);
    }

    void putBoolean(int index, boolean value) {
        putBoolean(index, value, 0);
    }

    void putBoolean(int index, boolean value, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mInts[index] = value ? 1 : 0;
        mark(index, TYPE_BOOLEAN, resourceId);
    }

    void putDimension(int index, int complex) {
        putDimension(index, complex, 0);
    }

    void putDimension(int index, int complex, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mInts[index] = complex;
        mark(index, TYPE_DIMENSION, resourceId);
    }

    void putResource(int index, int resId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mInts[index] = resId;
        mark(index, TYPE_RESOURCE, resId);
    }

    void putString(int index, String value, int resourceId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mStrings[index] = value;
        mark(index, TYPE_STRING, resourceId);
    }

    void putValue(int index, TypedValue value) {
        if (value == null) {
            return;
        }
        if (value.type == TypedValue.TYPE_REFERENCE) {
            putResource(index, value.data);
        } else if (value.type == TypedValue.TYPE_STRING) {
            String text = value.string != null ? value.string.toString() : null;
            putString(index, text, value.resourceId);
        } else if (value.type == TypedValue.TYPE_DIMENSION) {
            putDimension(index, value.data, value.resourceId);
        } else if (value.type == TypedValue.TYPE_FLOAT) {
            putFloat(index, Float.intBitsToFloat(value.data), value.resourceId);
        } else if (value.type == TypedValue.TYPE_INT_BOOLEAN) {
            putBoolean(index, value.data != 0, value.resourceId);
        } else if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            putColor(index, value.data, value.resourceId);
        } else {
            putInt(index, value.data, value.resourceId);
        }
    }

    public boolean hasValue(int index) {
        return index >= 0 && index < mLength && mPresent[index];
    }

    public int getResourceId(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mResourceIds[index] != 0) {
            return mResourceIds[index];
        }
        if (mTypes[index] == TYPE_RESOURCE) {
            return mInts[index];
        }
        return defValue;
    }

    public String getString(int index) {
        if (!hasValue(index)) {
            return null;
        }
        if (mTypes[index] == TYPE_STRING) {
            return mStrings[index];
        }
        if (mTypes[index] == TYPE_RESOURCE && mResources != null) {
            return mResources.getString(mInts[index]);
        }
        return null;
    }

    public CharSequence getText(int index) {
        return getString(index);
    }

    public ColorStateList getColorStateList(int index) {
        if (!hasValue(index)) {
            return null;
        }
        return ColorStateList.valueOf(getColor(index, 0));
    }

    public android.graphics.drawable.Drawable getDrawable(int index) {
        if (!hasValue(index) || mResources == null) {
            return null;
        }
        int id = getResourceId(index, 0);
        if (id != 0) {
            return mResources.getDrawable(id, mTheme);
        }
        if (mTypes[index] == TYPE_COLOR) {
            return new android.graphics.drawable.ColorDrawable(mInts[index]);
        }
        return null;
    }

    public int getColor(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_COLOR) {
            return mInts[index];
        }
        if (mResources != null) {
            int id = mTypes[index] == TYPE_RESOURCE ? mInts[index] : mResourceIds[index];
            if (id != 0) {
                TypedValue value = new TypedValue();
                if (mResources.resolveValue(id, value, true)) {
                    int color = mResources.resolveColor(value);
                    if (color != 0) {
                        return color;
                    }
                }
                return mResources.getColor(id);
            }
        }
        if (mTypes[index] == TYPE_INT) {
            return mInts[index];
        }
        return defValue;
    }

    public int getInt(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        return mInts[index];
    }

    public float getFloat(int index, float defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_FLOAT) {
            return mFloats[index];
        }
        return getDimension(index, defValue);
    }

    public boolean getBoolean(int index, boolean defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_RESOURCE && mResources != null) {
            TypedValue value = new TypedValue();
            if (mResources.resolveValue(mInts[index], value, true)
                    && value.type == TypedValue.TYPE_INT_BOOLEAN) {
                return value.data != 0;
            }
        }
        return mInts[index] != 0;
    }

    public float getDimension(int index, float defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_FLOAT) {
            return mFloats[index];
        }
        if (mTypes[index] == TYPE_DIMENSION) {
            return TypedValue.complexToDimension(mInts[index]);
        }
        if (mTypes[index] == TYPE_RESOURCE && mResources != null) {
            return mResources.getDimension(mInts[index]);
        }
        return (float) mInts[index];
    }

    public int getDimensionPixelOffset(int index, int defValue) {
        return getDimensionPixelSize(index, defValue);
    }

    public int getInteger(int index, int defValue) {
        return getInt(index, defValue);
    }

    public int length() {
        return mLength;
    }

    public Resources getResources() {
        return mResources;
    }

    public int getIndex(int at) {
        return at;
    }

    public int getDimensionPixelSize(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_DIMENSION) {
            return TypedValue.complexToDimensionPixelSize(mInts[index]);
        }
        if (mTypes[index] == TYPE_RESOURCE && mResources != null) {
            return mResources.getDimensionPixelSize(mInts[index]);
        }
        if (mTypes[index] == TYPE_FLOAT) {
            float v = mFloats[index];
            if (v > 0.0f && v < 1.0f) {
                return 1;
            }
            return (int) v;
        }
        return mInts[index];
    }

    public boolean getValue(int index, TypedValue outValue) {
        if (!hasValue(index) || outValue == null) {
            return false;
        }
        outValue.resourceId = mResourceIds[index];
        outValue.string = mStrings[index];
        if (mTypes[index] == TYPE_RESOURCE) {
            outValue.type = TypedValue.TYPE_REFERENCE;
            outValue.data = mInts[index];
            outValue.resourceId = mInts[index];
            return true;
        }
        if (mTypes[index] == TYPE_BOOLEAN) {
            outValue.type = TypedValue.TYPE_INT_BOOLEAN;
            outValue.data = mInts[index] != 0 ? -1 : 0;
            return true;
        }
        if (mTypes[index] == TYPE_DIMENSION) {
            outValue.type = TypedValue.TYPE_DIMENSION;
            outValue.data = mInts[index];
            return true;
        }
        if (mTypes[index] == TYPE_FLOAT) {
            outValue.type = TypedValue.TYPE_FLOAT;
            outValue.data = Float.floatToIntBits(mFloats[index]);
            return true;
        }
        if (mTypes[index] == TYPE_COLOR) {
            outValue.type = TypedValue.TYPE_INT_COLOR_ARGB8;
            outValue.data = mInts[index];
            return true;
        }
        if (mTypes[index] == TYPE_STRING) {
            outValue.type = TypedValue.TYPE_STRING;
            outValue.data = 0;
            return true;
        }
        outValue.type = TypedValue.TYPE_INT_DEC;
        outValue.data = mInts[index];
        return true;
    }

    public int getIndexCount() {
        return mLength;
    }

    public void recycle() {
        /* no pool yet */
    }
}
