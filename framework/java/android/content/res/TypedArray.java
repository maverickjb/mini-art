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
        mFloats = new float[mLength];
        mPresent = new boolean[mLength];
    }

    void putInt(int index, int value) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_INT;
        mInts[index] = value;
        mPresent[index] = true;
    }

    void putColor(int index, int value) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_COLOR;
        mInts[index] = value;
        mPresent[index] = true;
    }

    void putFloat(int index, float value) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_FLOAT;
        mFloats[index] = value;
        mPresent[index] = true;
    }

    void putBoolean(int index, boolean value) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_BOOLEAN;
        mInts[index] = value ? 1 : 0;
        mPresent[index] = true;
    }

    void putDimension(int index, int complex) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_DIMENSION;
        mInts[index] = complex;
        mPresent[index] = true;
    }

    void putResource(int index, int resId) {
        if (index < 0 || index >= mLength) {
            return;
        }
        mTypes[index] = TYPE_RESOURCE;
        mInts[index] = resId;
        mPresent[index] = true;
    }

    public boolean hasValue(int index) {
        return index >= 0 && index < mLength && mPresent[index];
    }

    public int getResourceId(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        return mInts[index];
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
        outValue.resourceId = 0;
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
