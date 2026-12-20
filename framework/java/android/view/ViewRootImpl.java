package android.view;

/**
 * Java traversal host. After the content root is mirrored, this measures and
 * lays out that tree against the window. Later {@link View#requestLayout()}
 * calls bubble here, run traversal again, and ask C to copy the new frames.
 */
public final class ViewRootImpl implements ViewParent {
    private static ViewRootImpl sInstance;

    private View mView;
    private int mWidth;
    private int mHeight;
    private boolean mLayoutRequested;
    private boolean mInTraversal;

    private ViewRootImpl() {
    }

    /**
     * Attach {@code view} as the window content root and run the first
     * traversal. Width and height are the display size in pixels.
     */
    public static void setContentRoot(View view, int width, int height) {
        if (sInstance == null) {
            sInstance = new ViewRootImpl();
        }
        sInstance.attach(view, width, height);
    }

    private void attach(View view, int width, int height) {
        mView = view;
        mWidth = width;
        mHeight = height;
        if (view == null) {
            return;
        }
        View top = view;
        while (top.getParent() instanceof View) {
            top = (View) top.getParent();
        }
        top.assignParent(this);
        requestLayout();
    }

    public ViewParent getParent() {
        return null;
    }

    public boolean isLayoutRequested() {
        return mLayoutRequested;
    }

    /**
     * Re-measure and re-layout the content root, then mirror the frames.
     * Requests that arrive during a traversal run one more pass.
     */
    public void requestLayout() {
        if (mView == null) {
            return;
        }
        if (mInTraversal) {
            mLayoutRequested = true;
            return;
        }
        mLayoutRequested = true;
        while (mLayoutRequested) {
            mLayoutRequested = false;
            mInTraversal = true;
            performTraversals(mView, mWidth, mHeight);
            mInTraversal = false;
        }
        dispatchMirror(mView);
    }

    /**
     * Measure and layout {@code view} as a window root of {@code width} x
     * {@code height}. Root MeasureSpecs follow Android 9
     * {@code ViewRootImpl.getRootMeasureSpec}.
     */
    public static void performTraversals(View view, int width, int height) {
        if (view == null) {
            return;
        }
        ViewGroup.LayoutParams lp = view.getLayoutParams();
        int lpWidth = lp != null ? lp.width : ViewGroup.LayoutParams.MATCH_PARENT;
        int lpHeight = lp != null ? lp.height : ViewGroup.LayoutParams.MATCH_PARENT;
        int childWidthMeasureSpec = getRootMeasureSpec(width, lpWidth);
        int childHeightMeasureSpec = getRootMeasureSpec(height, lpHeight);
        view.measure(childWidthMeasureSpec, childHeightMeasureSpec);
        view.layout(0, 0, view.getMeasuredWidth(), view.getMeasuredHeight());
    }

    private static int getRootMeasureSpec(int windowSize, int rootDimension) {
        int measureSpec;
        switch (rootDimension) {
        case ViewGroup.LayoutParams.MATCH_PARENT:
            measureSpec = View.MeasureSpec.makeMeasureSpec(windowSize, View.MeasureSpec.EXACTLY);
            break;
        case ViewGroup.LayoutParams.WRAP_CONTENT:
            measureSpec = View.MeasureSpec.makeMeasureSpec(windowSize, View.MeasureSpec.AT_MOST);
            break;
        default:
            measureSpec = View.MeasureSpec.makeMeasureSpec(rootDimension, View.MeasureSpec.EXACTLY);
            break;
        }
        return measureSpec;
    }

    /** C copies the Java frames onto the LVGL mirror. */
    private native void dispatchMirror(View root);
}
