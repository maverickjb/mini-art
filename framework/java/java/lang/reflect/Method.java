package java.lang.reflect;

/**
 * Reflection handle for Class.getMethod. Invocation is a Runtime primitive so
 * mini-art can dispatch the resolved DEX or native method.
 */
public final class Method {
    private String name;
    private String proto;
    private Class<?> declaringClass;
    private boolean accessible;

    public String getName() {
        return name;
    }

    public Class<?> getDeclaringClass() {
        return declaringClass;
    }

    public boolean isAccessible() {
        return accessible;
    }

    public void setAccessible(boolean accessible) {
        this.accessible = accessible;
    }

    public Object invoke(Object receiver, Object[] args)
            throws IllegalAccessException, InvocationTargetException {
        return invokeNative(receiver, args);
    }

    private native Object invokeNative(Object receiver, Object[] args)
            throws IllegalAccessException, InvocationTargetException;
}
