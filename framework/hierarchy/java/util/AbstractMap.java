package java.util;

/** Hierarchy stub for framework.dex; method bodies are not used by mini-art. */
public abstract class AbstractMap<K, V> implements Map<K, V> {
    transient Set<K> keySet;
    transient Collection<V> values;

    public AbstractMap() {
    }
}
