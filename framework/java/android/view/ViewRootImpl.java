package android.view;

/**
 * First Java traversal host. After the content root is mirrored, this measures
 * and lays out that same tree against the window. C copies the resulting
 * frames onto LVGL; this class computes the View frames.
 */
public final class ViewRootImpl {
    private ViewRootImpl() {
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
}
