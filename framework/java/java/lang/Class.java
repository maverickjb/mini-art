package java.lang;

import java.lang.reflect.Constructor;
import java.lang.reflect.Method;

/**
 * Android 9 {@code Class} methods on the {@code getCanonicalName} path. The rest
 * of the class stays out of this dex. {@code isAnonymousClass} and
 * {@code getEnclosingClass} are native there; they read InnerClass and
 * EnclosingClass metadata stored when the class is loaded.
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

    public native boolean isAnonymousClass();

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

    public static native Class<?> forName(String className) throws ClassNotFoundException;

    public native java.lang.reflect.Field getField(String name) throws NoSuchFieldException;

    public native Method getMethod(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException;

    public native Method getDeclaredMethod(String name, Class<?>... parameterTypes)
            throws NoSuchMethodException;

    public native Class<?> getDeclaringClass();

    private native String getInnerClassName();
}
