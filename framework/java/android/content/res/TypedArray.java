package android.content.res;

/**
 * Thin TypedArray: resolved values for one obtainStyledAttributes request.
 */
public final class TypedArray {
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

    TypedArray(int[] attrs) {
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

    public boolean hasValue(int index) {
        return index >= 0 && index < mLength && mPresent[index];
    }

    public int getColor(int index, int defValue) {
        if (!hasValue(index)) {
            return defValue;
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
        if (!hasValue(index) || mTypes[index] != TYPE_FLOAT) {
            return defValue;
        }
        return mFloats[index];
    }

    public boolean getBoolean(int index, boolean defValue) {
        if (!hasValue(index)) {
            return defValue;
        }
        return mInts[index] != 0;
    }

    public int getIndexCount() {
        return mLength;
    }

    public void recycle() {
        /* no pool yet */
    }
}
