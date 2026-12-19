package java.lang;

/**
 * Hierarchy + field layout for StringBuilder. Append and toString stay native
 * so DEX-first resolution does not run the empty stubs. Constructors are Java
 * because javac rejects native constructors; they seed the native buffer.
 */
public final class StringBuilder extends AbstractStringBuilder {
    public StringBuilder() {
        append("");
    }

    public StringBuilder(int capacity) {
        append("");
    }

    public StringBuilder(String str) {
        append(str);
    }

    public native StringBuilder append(String str);

    public native StringBuilder append(Object obj);

    public native StringBuilder append(char c);

    public native StringBuilder append(int i);

    public native StringBuilder append(double d);

    @Override
    public native String toString();
}
