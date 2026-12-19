package java.util;

/**
 * Constructor-time stand-in for AndroidX Lifecycle. Strong keys are enough
 * until a real collector integration exists; HashMap already runs as DEX.
 */
public class WeakHashMap<K, V> extends AbstractMap<K, V> {
    private final HashMap<K, V> map = new HashMap<K, V>();

    public WeakHashMap() {
    }

    public WeakHashMap(int initialCapacity) {
    }

    public V get(Object key) {
        return map.get(key);
    }

    public V put(K key, V value) {
        return map.put(key, value);
    }

    public V remove(Object key) {
        return map.remove(key);
    }

    public int size() {
        return map.size();
    }

    public boolean isEmpty() {
        return map.isEmpty();
    }

    public void clear() {
        map.clear();
    }

    public Set<Map.Entry<K, V>> entrySet() {
        return map.entrySet();
    }
}
