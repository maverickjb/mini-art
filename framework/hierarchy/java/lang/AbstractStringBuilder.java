package java.lang;

/**
 * Storage for StringBuilder/StringBuffer natives. mini-art keeps the buffer in
 * {@code value} the same way it does for {@code String}.
 */
abstract class AbstractStringBuilder implements CharSequence {
    char[] value;
    int count;

    public int length() {
        return count;
    }

    public char charAt(int index) {
        return 0;
    }

    public CharSequence subSequence(int start, int end) {
        return null;
    }

    public abstract String toString();
}
