package android.os;

/**
 * Main-thread Handler for Fragment / AppCompat constructors.
 * Posted work runs inline on the mini-art interpreter thread.
 */
public class Handler {
    private final Looper mLooper;

    public Handler() {
        mLooper = Looper.getMainLooper();
    }

    public Handler(Looper looper) {
        mLooper = looper;
    }

    public Looper getLooper() {
        return mLooper;
    }

    public final boolean post(Runnable r) {
        if (r != null) {
            r.run();
        }
        return true;
    }

    public final boolean postDelayed(Runnable r, long delayMillis) {
        return post(r);
    }

    public final boolean postAtFrontOfQueue(Runnable r) {
        return post(r);
    }

    public final void removeCallbacks(Runnable r) {
    }

    public final void removeCallbacksAndMessages(Object token) {
    }

    public final boolean hasCallbacks(Runnable r) {
        return false;
    }
}
