package java.util.concurrent;

import java.util.AbstractMap;
import java.util.Collection;
import java.util.HashMap;
import java.util.Map;
import java.util.Set;

/**
 * Single-threaded stand-in for AndroidX registries. mini-art has no concurrent
 * mutators, so HashMap storage is enough.
 */
public class ConcurrentHashMap<K, V> extends AbstractMap<K, V> implements ConcurrentMap<K, V> {
    private final HashMap<K, V> map = new HashMap<K, V>();

    public ConcurrentHashMap() {
    }

    public ConcurrentHashMap(int initialCapacity) {
    }

    public ConcurrentHashMap(int initialCapacity, float loadFactor) {
    }

    public ConcurrentHashMap(int initialCapacity, float loadFactor, int concurrencyLevel) {
    }

    public ConcurrentHashMap(Map<? extends K, ? extends V> m) {
        if (m != null) {
            map.putAll(m);
        }
    }

    public V get(Object key) {
        return map.get(key);
    }

    public V put(K key, V value) {
        return map.put(key, value);
    }

    public V putIfAbsent(K key, V value) {
        V existing = map.get(key);
        if (existing != null) {
            return existing;
        }
        if (map.containsKey(key)) {
            return null;
        }
        return map.put(key, value);
    }

    public V remove(Object key) {
        return map.remove(key);
    }

    public boolean remove(Object key, Object value) {
        V existing = map.get(key);
        if (existing == null && !map.containsKey(key)) {
            return false;
        }
        if (existing == value || (existing != null && existing.equals(value))) {
            map.remove(key);
            return true;
        }
        return false;
    }

    public boolean replace(K key, V oldValue, V newValue) {
        V existing = map.get(key);
        if (existing == null && !map.containsKey(key)) {
            return false;
        }
        if (existing == oldValue || (existing != null && existing.equals(oldValue))) {
            map.put(key, newValue);
            return true;
        }
        return false;
    }

    public V replace(K key, V value) {
        if (!map.containsKey(key)) {
            return null;
        }
        return map.put(key, value);
    }

    public boolean containsKey(Object key) {
        return map.containsKey(key);
    }

    public boolean containsValue(Object value) {
        return map.containsValue(value);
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

    public void putAll(Map<? extends K, ? extends V> m) {
        map.putAll(m);
    }

    public Set<K> keySet() {
        return map.keySet();
    }

    public Collection<V> values() {
        return map.values();
    }

    public Set<Map.Entry<K, V>> entrySet() {
        return map.entrySet();
    }

    public V getOrDefault(Object key, V defaultValue) {
        return map.getOrDefault(key, defaultValue);
    }
}
