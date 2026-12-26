package java.lang.reflect;

/**
 * Reflection object returned by {@code Class.getDeclaredField}. Host natives
 * fill {@code name} and {@code modifiers} from the declaring class.
 */
public final class Field {
    private String name;
    private Class<?> declaringClass;
    private int modifiers;

    public String getName() {
        return name;
    }

    public Class<?> getDeclaringClass() {
        return declaringClass;
    }

    public int getModifiers() {
        return modifiers;
    }

    public int getOffset() {
        return 0;
    }

    public Object get(Object obj) throws IllegalAccessException {
        return getNative(obj);
    }

    private native Object getNative(Object obj) throws IllegalAccessException;
}
