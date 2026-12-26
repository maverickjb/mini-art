package java.lang.ref;

/** AndroidX LifecycleRegistry keeps owners in WeakHashMap / WeakReference. */
public class WeakReference<T> extends Reference<T> {
    public WeakReference(T referent) {
        this.referent = referent;
    }

    public WeakReference(T referent, ReferenceQueue<? super T> q) {
        this.referent = referent;
    }

    @Override
    public T get() {
        return referent;
    }
}
