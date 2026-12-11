package android.view;

import android.content.Context;

/**
 * Child list shaped like Android's ViewGroup: a growable {@code View[]} plus count.
 * Measure/layout stay out of this dex; inflate and the UI backend call these APIs.
 */
public class ViewGroup extends View {
    private static final int ARRAY_CAPACITY_INCREMENT = 12;

    protected View[] mChildren;
    protected int mChildrenCount;

    public ViewGroup(Context context) {
        super(context);
    }

    public void addView(View child) {
        if (child == null) {
            return;
        }
        if (mChildren == null) {
            mChildren = new View[ARRAY_CAPACITY_INCREMENT];
        } else if (mChildrenCount >= mChildren.length) {
            View[] bigger = new View[mChildren.length + ARRAY_CAPACITY_INCREMENT];
            for (int i = 0; i < mChildrenCount; i++) {
                bigger[i] = mChildren[i];
            }
            mChildren = bigger;
        }
        mChildren[mChildrenCount] = child;
        mChildrenCount++;
    }

    public int getChildCount() {
        return mChildrenCount;
    }

    public View getChildAt(int index) {
        if (index < 0 || index >= mChildrenCount || mChildren == null) {
            return null;
        }
        return mChildren[index];
    }
}
