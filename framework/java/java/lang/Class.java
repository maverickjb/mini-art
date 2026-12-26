package java.lang;

import java.lang.reflect.Constructor;
import java.lang.reflect.Field;
import java.lang.reflect.Method;

/**
 * Android 9 {@code Class} methods on the {@code getCanonicalName} path. The rest
 * of the class stays out of this dex. Nesting answers are Java over InnerClass
 * metadata stored when the class is loaded.
 */
public final class Class<T> {
    private transient String name;
    private transient Class<?> componentType;

    public String getName() {
        String name = this.name;
        if (name == null)
            this.name = name = getNameNative();
        return name;
    }

    private native String getNameNative();

    public boolean isArray() {
        return getComponentType() != null;
    }

    public Class<?> getComponentType() {
        return componentType;
    }

    public native boolean isInstance(Object obj);

    public native boolean isAssignableFrom(Class<?> cls);

    public native Class<? super T> getSuperclass();

    public String getCanonicalName() {
        if (isArray()) {
            String canonicalName = getComponentType().getCanonicalName();
            if (canonicalName != null)
                return canonicalName + "[]";
            else
                return null;
        }
        if (isLocalOrAnonymousClass())
            return null;
        Class<?> enclosingClass = getEnclosingClass();
        if (enclosingClass == null) {
            return getName();
        } else {
            String enclosingName = enclosingClass.getCanonicalName();
            if (enclosingName == null)
                return null;
            return enclosingName + "." + getSimpleName();
        }
    }

    public boolean isLocalClass() {
        return (getEnclosingMethod() != null || getEnclosingConstructor() != null)
                && !isAnonymousClass();
    }

    private boolean isLocalOrAnonymousClass() {
        return isLocalClass() || isAnonymousClass();
    }

    public Method getEnclosingMethod() {
        if (classNameImpliesTopLevel()) {
            return null;
        }
        return getEnclosingMethodNative();
    }

    private native Method getEnclosingMethodNative();

    public Constructor<?> getEnclosingConstructor() {
        if (classNameImpliesTopLevel()) {
            return null;
        }
        return getEnclosingConstructorNative();
    }

    private native Constructor<?> getEnclosingConstructorNative();

    private boolean classNameImpliesTopLevel() {
        return !getName().contains("$");
    }

    public native Class<?> getEnclosingClass();

    public boolean isAnonymousClass() {
        return hasInnerClassNative() && getInnerClassName() == null;
    }

    private native boolean hasInnerClassNative();

    public String getSimpleName() {
        if (isArray())
            return getComponentType().getSimpleName() + "[]";

        if (isAnonymousClass()) {
            return "";
        }

        if (isMemberClass() || isLocalClass()) {
            return getInnerClassName();
        }

        String simpleName = getName();
        final int dot = simpleName.lastIndexOf(".");
        if (dot > 0) {
            return simpleName.substring(simpleName.lastIndexOf(".") + 1);
        }

        return simpleName;
    }

    public boolean isMemberClass() {
        return getDeclaringClass() != null;
    }

    public static Class<?> forName(String className) throws ClassNotFoundException {
        if (className == null) {
            throw new NullPointerException();
        }
        return forNameNative(className);
    }

    private static native Class<?> forNameNative(String className) throws ClassNotFoundException;

    public Field getField(String name) throws NoSuchFieldException {
        if (name == null) {
            throw new NullPointerException();
        }
        return getFieldNative(name);
    }

    private native Field getFieldNative(String name) throws NoSuchFieldException;

    public Field getDeclaredField(String name) throws NoSuchFieldException {
        if (name == null) {
            throw new NullPointerException();
        }
        return getDeclaredFieldNative(name);
    }

    private native Field getDeclaredFieldNative(String name);

    public Method getMethod(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException {
        if (name == null) {
            throw new NullPointerException();
        }
        return getMethodNative(name, parameterTypes);
    }

    private native Method getMethodNative(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException;

    public Method getDeclaredMethod(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException {
        if (name == null) {
            throw new NullPointerException();
        }
        return getDeclaredMethodNative(name, parameterTypes);
    }

    private native Method getDeclaredMethodNative(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException;

    public boolean isEnum() {
        if (this == Enum.class) {
            return false;
        }
        Class<?> cursor = getSuperclass();
        while (cursor != null) {
            if (cursor == Enum.class) {
                return true;
            }
            cursor = cursor.getSuperclass();
        }
        return false;
    }

    @SuppressWarnings("unchecked")
    public T[] getEnumConstants() {
        if (!isEnum()) {
            return null;
        }
        try {
            Field values = getDeclaredField("$VALUES");
            Object array = values.get(null);
            if (!(array instanceof Object[])) {
                return null;
            }
            return (T[]) ((Object[]) array).clone();
        } catch (Exception e) {
            return null;
        }
    }

    public Class<?> getDeclaringClass() {
        if (getInnerClassName() == null) {
            return null;
        }
        return getEnclosingClass();
    }

    private native String getInnerClassName();
}
