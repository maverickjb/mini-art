package android.os;

/** Host Looper for {@code ArchTaskExecutor.isMainThread}. */
public class Looper {
    Thread mThread;

    public static native Looper getMainLooper();

    public static Looper myLooper() {
        return getMainLooper();
    }
}
