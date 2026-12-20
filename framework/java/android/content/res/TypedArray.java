package android.content.res;

import android.util.TypedValue;

/**
 * Thin TypedArray: resolved values for one obtainStyledAttributes request.
 * Dimension entries may be resource ids or raw complex data — coerce here.
 */
public final class TypedArray {
    private final Resources mResources;
    private final int[] mAttrs;
    private final int[] mTypes;
    private final int[] mInts;
    private final int[] mResourceIds;
    private final float[] mFloats;
    private final boolean[] mPresent;
    private final int mLength;

    static final int TYPE_INT = 1;
    static final int TYPE_FLOAT = 2;
    static final int TYPE_BOOLEAN = 3;
    static final int TYPE_COLOR = 4;
    static final int TYPE_DIMENSION = 5;
    static final int TYPE_RESOURCE = 6;

    TypedArray(Resources resources, int[] attrs) {
        mResources = resources;
        mAttrs = attrs;
        mLength = attrs != null ? attrs.length : 0;
        mTypes = new int[mLength];
        mInts = new int[mLength];
        mResourceIds = new int[mLength];
        mFloats = new float[mLength];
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

    public boolean hasValue(int index) {
        return index >= 0 && index < mLength && mPresent[index];
    }

    public int getResourceId(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        /* AOSP returns the resource the value was loaded from, not a resolved color. */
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
        return null;
    }

    public int getColor(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        if (mTypes[index] == TYPE_RESOURCE && mResources != null) {
            return mResources.getColor(mInts[index]);
        }
        return mInts[index];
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
        /* textSize may arrive as dimension / @dimen. */
        return getDimension(index, defValue);
    }

    public boolean getBoolean(int index, boolean defValue) {
        if (!hasValue(index)) {
            return defValue;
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
        outValue.string = null;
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
