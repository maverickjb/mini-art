package java.lang.reflect;

public class InvocationTargetException extends Exception {
    private final Throwable target;

    public InvocationTargetException(Throwable target) {
        this.target = target;
    }

    public Throwable getTargetException() {
        return target;
    }

    public Throwable getCause() {
        return target;
    }
}
