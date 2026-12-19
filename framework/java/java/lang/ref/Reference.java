package java.lang.ref;

/**
 * Minimal {@code java.lang.ref.Reference} so AndroidX Lifecycle can run its
 * DEX constructors. Host GC does not clear referents.
 */
public abstract class Reference<T> {
    T referent;

    Reference() {
    }

    public T get() {
        return referent;
    }

    public void clear() {
        referent = null;
    }
}
