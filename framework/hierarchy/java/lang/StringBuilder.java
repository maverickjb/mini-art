package java.lang;

/**
 * Hierarchy + field layout for StringBuilder. Method bodies are natives.
 */
public final class StringBuilder extends AbstractStringBuilder {
    public StringBuilder() {
    }

    public StringBuilder(int capacity) {
    }

    public StringBuilder(String str) {
    }

    public StringBuilder append(String str) {
        return this;
    }

    public StringBuilder append(Object obj) {
        return this;
    }

    public StringBuilder append(char c) {
        return this;
    }

    public StringBuilder append(int i) {
        return this;
    }

    public StringBuilder append(double d) {
        return this;
    }

    @Override
    public String toString() {
        return null;
    }
}
