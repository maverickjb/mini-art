package android.view;

/** Parent of a View. ViewGroup is the usual implementation. */
public interface ViewParent {
    ViewParent getParent();

    void requestLayout();

    boolean isLayoutRequested();
}
