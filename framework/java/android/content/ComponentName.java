package android.content;

public final class ComponentName {
    private final String mPackage;
    private final String mClass;

    public ComponentName(String pkg, String cls) {
        mPackage = pkg;
        mClass = cls;
    }

    public ComponentName(Context context, Class<?> cls) {
        mPackage = context != null ? context.getPackageName() : "";
        mClass = cls != null ? cls.getName() : "";
    }

    public ComponentName(Context context, String cls) {
        mPackage = context != null ? context.getPackageName() : "";
        mClass = cls;
    }

    public String getPackageName() {
        return mPackage;
    }

    public String getClassName() {
        return mClass;
    }
}
