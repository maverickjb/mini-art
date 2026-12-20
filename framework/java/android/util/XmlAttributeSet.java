package android.util;

/**
 * Concrete {@link AttributeSet} for decoded binary XML attributes.
 * C (or a future XmlBlock bridge) calls {@code put*} while building an inflate node;
 * Java LayoutInflater reads via the AttributeSet getters.
 */
public final class XmlAttributeSet implements AttributeSet {
    public static final int TYPE_INT = 1;
    public static final int TYPE_FLOAT = 2;
    public static final int TYPE_STRING = 3;
    public static final int TYPE_RESOURCE = 4;
    /** Raw Res_value TYPE_DIMENSION complex data — Java TypedArray coerces to px. */
    public static final int TYPE_DIMENSION = 5;
    public static final int TYPE_ATTRIBUTE = 6;

    private static final int CAP = 64;

    private final String[] mNames = new String[CAP];
    private final int[] mIds = new int[CAP];
    private final int[] mTypes = new int[CAP];
    private final int[] mInts = new int[CAP];
    private final float[] mFloats = new float[CAP];
    private final String[] mStrings = new String[CAP];
    private int mCount;

    public void putInt(String name, int value) {
        int i = append(name, TYPE_INT);
        if (i >= 0) {
            mInts[i] = value;
        }
    }

    public void putFloat(String name, float value) {
        int i = append(name, TYPE_FLOAT);
        if (i >= 0) {
            mFloats[i] = value;
        }
    }

    public void putString(String name, String value) {
        int i = append(name, TYPE_STRING);
        if (i >= 0) {
            mStrings[i] = value;
        }
    }

    public void putResource(String name, int resId) {
        int i = append(name, TYPE_RESOURCE);
        if (i >= 0) {
            mInts[i] = resId;
        }
    }

    /** Store undecoded complex dimension (Res_value type 0x05 data word). */
    public void putDimension(String name, int complex) {
        int i = append(name, TYPE_DIMENSION);
        if (i >= 0) {
            mInts[i] = complex;
        }
    }

    /** Store a {@code ?attr} reference (Res_value type 0x02). */
    public void putAttribute(String name, int attrId) {
        int i = append(name, TYPE_ATTRIBUTE);
        if (i >= 0) {
            mInts[i] = attrId;
        }
    }

    /** Record the compiled attribute resource id for an already stored name. */
    public void setAttributeResourceId(String name, int attrId) {
        int i = indexOf(name);
        if (i >= 0) {
            mIds[i] = attrId;
        }
    }

    public int getAttributeNameResource(int index) {
        if (index < 0 || index >= mCount) {
            return 0;
        }
        return mIds[index];
    }

    /** Index of {@code attrId}, or of {@code name} when the id is absent. */
    public int findAttribute(int attrId, String name) {
        int i;
        if (attrId != 0) {
            for (i = 0; i < mCount; i++) {
                if (mIds[i] == attrId) {
                    return i;
                }
            }
        }
        return indexOf(name);
    }

    public int getAttributeType(String name) {
        int i = indexOf(name);
        if (i < 0) {
            return 0;
        }
        return mTypes[i];
    }

    @Override
    public int getAttributeCount() {
        return mCount;
    }

    @Override
    public String getAttributeName(int index) {
        if (index < 0 || index >= mCount) {
            return null;
        }
        return mNames[index];
    }

    @Override
    public String getAttributeValue(String namespace, String name) {
        int i = indexOf(name);
        if (i < 0 || mTypes[i] != TYPE_STRING) {
            return null;
        }
        return mStrings[i];
    }

    @Override
    public int getAttributeIntValue(String namespace, String name, int defaultValue) {
        int i = indexOf(name);
        /* Dimensions stay typed — resolve via TypedArray.getDimensionPixelSize. */
        if (i < 0 || (mTypes[i] != TYPE_INT && mTypes[i] != TYPE_RESOURCE
                && mTypes[i] != TYPE_ATTRIBUTE && mTypes[i] != TYPE_DIMENSION)) {
            return defaultValue;
        }
        return mInts[i];
    }

    /** Raw complex dimension data, or {@code defaultValue} if not TYPE_DIMENSION. */
    public int getAttributeDimensionValue(String namespace, String name, int defaultValue) {
        int i = indexOf(name);
        if (i < 0 || mTypes[i] != TYPE_DIMENSION) {
            return defaultValue;
        }
        return mInts[i];
    }

    @Override
    public float getAttributeFloatValue(String namespace, String name, float defaultValue) {
        int i = indexOf(name);
        if (i < 0 || mTypes[i] != TYPE_FLOAT) {
            return defaultValue;
        }
        return mFloats[i];
    }

    @Override
    public int getAttributeResourceValue(String namespace, String name, int defaultValue) {
        int i = indexOf(name);
        if (i < 0 || mTypes[i] != TYPE_RESOURCE) {
            return defaultValue;
        }
        return mInts[i];
    }

    public boolean hasAttribute(String name) {
        return indexOf(name) >= 0;
    }

    private int append(String name, int type) {
        if (name == null || mCount >= CAP) {
            return -1;
        }
        int i = mCount;
        mNames[i] = name;
        mTypes[i] = type;
        mCount++;
        return i;
    }

    private int indexOf(String name) {
        if (name == null) {
            return -1;
        }
        for (int i = 0; i < mCount; i++) {
            if (name.equals(mNames[i])) {
                return i;
            }
        }
        return -1;
    }
}
