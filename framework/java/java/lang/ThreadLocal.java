package java.lang;

/**
 * Single-thread stand-in for {@code java.lang.ThreadLocal}. mini-art runs the
 * activity on one interpreter thread, so the value lives on the ThreadLocal.
 */
public class ThreadLocal<T> {
    private T value;
    private boolean initialized;

    public ThreadLocal() {
    }

    protected T initialValue() {
        return null;
    }

    public T get() {
        if (!initialized) {
            value = initialValue();
            initialized = true;
        }
        return value;
    }

    public void set(T value) {
        this.value = value;
        initialized = true;
    }

    public void remove() {
        value = null;
        initialized = false;
    }
}
