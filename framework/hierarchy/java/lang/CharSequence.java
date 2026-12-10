package java.lang;

/** Hierarchy stub for framework.dex; method bodies are not used by mini-art. */
public interface CharSequence {
    int length();

    char charAt(int index);

    CharSequence subSequence(int start, int end);

    String toString();
}
