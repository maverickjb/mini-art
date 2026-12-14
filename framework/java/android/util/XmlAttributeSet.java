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

    private static final int CAP = 64;

    private final String[] mNames = new String[CAP];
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
        if (i < 0 || (mTypes[i] != TYPE_INT && mTypes[i] != TYPE_RESOURCE)) {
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
