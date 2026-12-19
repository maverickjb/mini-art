package java.lang.reflect;

/** Minimal Array.newInstance for Collection.toArray(T[]). */
public final class Array {
    private Array() {
    }

    public static native Object newInstance(Class<?> componentType, int length);
}
