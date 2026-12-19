package android.content;

/** Minimal Intent. Native getters and setters store values on these fields. */
public class Intent {
    String action;
    Object data;
    String type;
    Object component;
    Object categories;
    int flags;

    public Intent() {
    }

    public Intent(String action) {
        this.action = action;
    }

    public Intent(Context context, Class<?> cls) {
        this.component = cls;
    }

    public native String getAction();

    public native Intent setAction(String action);

    public native Object getData();

    public native String getType();

    public native Intent setDataAndType(Object data, String type);

    public native Intent addCategory(String category);

    public native Intent setFlags(int flags);

    public native boolean hasExtra(String name);
}
