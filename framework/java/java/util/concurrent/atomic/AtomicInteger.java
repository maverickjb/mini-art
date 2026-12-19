package java.util.concurrent.atomic;

/** Lifecycle / Activity AndroidX paths use AtomicInteger for counters and IDs. */
public class AtomicInteger {
    private volatile int value;

    public AtomicInteger() {
    }

    public AtomicInteger(int initialValue) {
        value = initialValue;
    }

    public final int get() {
        return value;
    }

    public final void set(int newValue) {
        value = newValue;
    }

    public final int getAndSet(int newValue) {
        int prev = value;
        value = newValue;
        return prev;
    }

    public final boolean compareAndSet(int expect, int update) {
        if (value == expect) {
            value = update;
            return true;
        }
        return false;
    }

    public final int getAndIncrement() {
        return value++;
    }

    public final int getAndDecrement() {
        return value--;
    }

    public final int incrementAndGet() {
        return ++value;
    }

    public final int decrementAndGet() {
        return --value;
    }

    public final int getAndAdd(int delta) {
        int prev = value;
        value += delta;
        return prev;
    }

    public final int addAndGet(int delta) {
        value += delta;
        return value;
    }

    public String toString() {
        return Integer.toString(value);
    }
}
