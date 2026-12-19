package android.os;

/**
 * In-memory Bundle. Keys and values live in parallel arrays so this class
 * compiles with the Android UI sources and does not need java.util.HashMap
 * on that javac classpath.
 */
public class Bundle {
    private String[] keys = new String[8];
    private Object[] values = new Object[8];
    private int size;

    public Bundle() {
    }

    public Bundle(Bundle other) {
        if (other != null) {
            putAll(other);
        }
    }

    public int size() {
        return size;
    }

    public boolean isEmpty() {
        return size == 0;
    }

    public boolean containsKey(String key) {
        return indexOf(key) >= 0;
    }

    public Object get(String key) {
        int i = indexOf(key);
        return i < 0 ? null : values[i];
    }

    public void putAll(Bundle bundle) {
        int i;
        if (bundle == null) {
            return;
        }
        for (i = 0; i < bundle.size; i++) {
            putObject(bundle.keys[i], bundle.values[i]);
        }
    }

    public void putString(String key, String value) {
        putObject(key, value);
    }

    public String getString(String key) {
        Object value = get(key);
        return value instanceof String ? (String) value : null;
    }

    public String getString(String key, String defaultValue) {
        String value = getString(key);
        return value != null ? value : defaultValue;
    }

    public void putInt(String key, int value) {
        putObject(key, Integer.valueOf(value));
    }

    public int getInt(String key) {
        return getInt(key, 0);
    }

    public int getInt(String key, int defaultValue) {
        Object value = get(key);
        return value instanceof Integer ? ((Integer) value).intValue() : defaultValue;
    }

    public void putBoolean(String key, boolean value) {
        putObject(key, Boolean.valueOf(value));
    }

    public boolean getBoolean(String key) {
        return getBoolean(key, false);
    }

    public boolean getBoolean(String key, boolean defaultValue) {
        Object value = get(key);
        return value instanceof Boolean ? ((Boolean) value).booleanValue() : defaultValue;
    }

    public void putBundle(String key, Bundle value) {
        putObject(key, value);
    }

    public Bundle getBundle(String key) {
        Object value = get(key);
        return value instanceof Bundle ? (Bundle) value : null;
    }

    public void putParcelable(String key, Parcelable value) {
        putObject(key, value);
    }

    public Parcelable getParcelable(String key) {
        Object value = get(key);
        return value instanceof Parcelable ? (Parcelable) value : null;
    }

    public void remove(String key) {
        int i = indexOf(key);
        int last;
        if (i < 0) {
            return;
        }
        last = size - 1;
        keys[i] = keys[last];
        values[i] = values[last];
        keys[last] = null;
        values[last] = null;
        size = last;
    }

    public void clear() {
        int i;
        for (i = 0; i < size; i++) {
            keys[i] = null;
            values[i] = null;
        }
        size = 0;
    }

    private int indexOf(String key) {
        int i;
        if (key == null) {
            return -1;
        }
        for (i = 0; i < size; i++) {
            if (key.equals(keys[i])) {
                return i;
            }
        }
        return -1;
    }

    private void putObject(String key, Object value) {
        int i;
        String[] nextKeys;
        Object[] nextValues;
        if (key == null) {
            return;
        }
        i = indexOf(key);
        if (i >= 0) {
            values[i] = value;
            return;
        }
        if (size == keys.length) {
            nextKeys = new String[keys.length * 2];
            nextValues = new Object[values.length * 2];
            for (i = 0; i < size; i++) {
                nextKeys[i] = keys[i];
                nextValues[i] = values[i];
            }
            keys = nextKeys;
            values = nextValues;
        }
        keys[size] = key;
        values[size] = value;
        size++;
    }
}
