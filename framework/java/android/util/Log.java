package android.util;

/** AppCompat logging sink. */
public final class Log {
    public static int v(String tag, String msg) {
        return println(tag, msg);
    }

    public static int d(String tag, String msg) {
        return println(tag, msg);
    }

    public static int i(String tag, String msg) {
        return println(tag, msg);
    }

    public static int w(String tag, String msg) {
        return println(tag, msg);
    }

    public static int e(String tag, String msg) {
        return println(tag, msg);
    }

    public static int d(String tag, String msg, Throwable tr) {
        return println(tag, msg);
    }

    public static int i(String tag, String msg, Throwable tr) {
        return println(tag, msg);
    }

    public static int w(String tag, String msg, Throwable tr) {
        return println(tag, msg);
    }

    public static int e(String tag, String msg, Throwable tr) {
        return println(tag, msg);
    }

    public static int w(String tag, Throwable tr) {
        return println(tag, tr != null ? tr.toString() : "");
    }

    private static int println(String tag, String msg) {
        return 0;
    }
}
