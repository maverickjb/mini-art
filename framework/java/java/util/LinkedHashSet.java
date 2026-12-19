package java.util;

/**
 * Insertion-ordered set backed by {@link LinkedHashMap}. AndroidX and Kotlin
 * construct this from the boot classpath; the aosp-libcore drop in this tree
 * does not include {@code LinkedHashSet.java}.
 */
public class LinkedHashSet<E> extends AbstractSet<E> implements Cloneable, java.io.Serializable {
    private static final Object PRESENT = new Object();
    private final LinkedHashMap<E, Object> map;

    public LinkedHashSet() {
        map = new LinkedHashMap<E, Object>();
    }

    public LinkedHashSet(int initialCapacity) {
        map = new LinkedHashMap<E, Object>(initialCapacity);
    }

    public LinkedHashSet(int initialCapacity, float loadFactor) {
        map = new LinkedHashMap<E, Object>(initialCapacity, loadFactor);
    }

    public LinkedHashSet(Collection<? extends E> c) {
        map = new LinkedHashMap<E, Object>(Math.max(2 * c.size(), 11));
        addAll(c);
    }

    public Iterator<E> iterator() {
        return map.keySet().iterator();
    }

    public int size() {
        return map.size();
    }

    public boolean isEmpty() {
        return map.isEmpty();
    }

    public boolean contains(Object o) {
        return map.containsKey(o);
    }

    public boolean add(E e) {
        return map.put(e, PRESENT) == null;
    }

    public boolean remove(Object o) {
        return map.remove(o) == PRESENT;
    }

    public void clear() {
        map.clear();
    }
}
