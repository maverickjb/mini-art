package android.text.method;

/** Password dots. AppCompat skips all-caps when this is the active transformation. */
public class PasswordTransformationMethod implements TransformationMethod {
    private static final PasswordTransformationMethod INSTANCE = new PasswordTransformationMethod();

    public static PasswordTransformationMethod getInstance() {
        return INSTANCE;
    }
}
