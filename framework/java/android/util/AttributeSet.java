package android.util;

/**
 * AOSP-shaped attribute bag for the current XML start tag.
 * mini-art: filled from decoded layout attrs; consumed by {@code LayoutInflater}.
 * Namespace is accepted for API shape; lookups currently match local name only.
 */
public interface AttributeSet {
    int getAttributeCount();

    String getAttributeName(int index);

    String getAttributeValue(String namespace, String name);

    int getAttributeIntValue(String namespace, String name, int defaultValue);

    float getAttributeFloatValue(String namespace, String name, float defaultValue);

    int getAttributeResourceValue(String namespace, String name, int defaultValue);
}
