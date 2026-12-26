package java.lang;

/** Runtime exception for String bounds checks after those methods moved to Java. */
public class StringIndexOutOfBoundsException extends IndexOutOfBoundsException {
    public StringIndexOutOfBoundsException() {
    }

    public StringIndexOutOfBoundsException(int index) {
        super();
    }

    public StringIndexOutOfBoundsException(String message) {
        super(message);
    }
}
