package android.view;

import android.content.Context;

/**
 * Sole owner of the live View parent/child tree in mini-art ({@code mChildren}).
 * Inflate and the platform bridge must use {@link #addView}, {@link #getChildCount},
 * and {@link #getChildAt} — C must not keep a parallel child list.
 * Measure/layout stay out of this dex for now.
 */
public class ViewGroup extends View implements ViewParent {
    private static final int ARRAY_CAPACITY_INCREMENT = 12;

    protected View[] mChildren;
    protected int mChildrenCount;

    public static class LayoutParams {
        public static final int FILL_PARENT = -1;
        public static final int MATCH_PARENT = -1;
        public static final int WRAP_CONTENT = -2;

        public int width;
        public int height;

        public LayoutParams(int width, int height) {
            this.width = width;
            this.height = height;
        }

        public LayoutParams(LayoutParams source) {
            this.width = source.width;
            this.height = source.height;
        }
    }

    public static class MarginLayoutParams extends LayoutParams {
        public int leftMargin;
        public int topMargin;
        public int rightMargin;
        public int bottomMargin;
        /** Child layout_gravity; -1 means unset (FrameLayout defaults to top-start). */
        public int gravity = -1;

        public MarginLayoutParams(int width, int height) {
            super(width, height);
        }

        public MarginLayoutParams(LayoutParams source) {
            super(source);
        }

        public MarginLayoutParams(MarginLayoutParams source) {
            super(source);
            this.leftMargin = source.leftMargin;
            this.topMargin = source.topMargin;
            this.rightMargin = source.rightMargin;
            this.bottomMargin = source.bottomMargin;
        }

        public void setMargins(int left, int top, int right, int bottom) {
            leftMargin = left;
            topMargin = top;
            rightMargin = right;
            bottomMargin = bottom;
        }
    }

    public ViewGroup(Context context, android.util.AttributeSet attrs) {
        super(context, attrs);
    }

    public ViewGroup(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }

    public ViewGroup(Context context) {
        super(context);
    }

    public void addView(View child) {
        addView(child, null);
    }

    public void addView(View child, LayoutParams params) {
        if (child == null) {
            return;
        }
        if (params != null) {
            child.setLayoutParams(params);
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
        child.assignParent(this);
    }

    public void removeView(View view) {
        if (view == null || mChildren == null) {
            return;
        }
        for (int i = 0; i < mChildrenCount; i++) {
            if (mChildren[i] == view) {
                for (int j = i; j < mChildrenCount - 1; j++) {
                    mChildren[j] = mChildren[j + 1];
                }
                mChildrenCount--;
                mChildren[mChildrenCount] = null;
                view.assignParent(null);
                return;
            }
        }
    }

    public void removeViewAt(int index) {
        if (mChildren == null || index < 0 || index >= mChildrenCount) {
            return;
        }
        if (mChildren[index] != null) {
            mChildren[index].assignParent(null);
        }
        for (int i = index; i < mChildrenCount - 1; i++) {
            mChildren[i] = mChildren[i + 1];
        }
        mChildrenCount--;
        mChildren[mChildrenCount] = null;
    }

    public void removeAllViews() {
        if (mChildren == null) {
            return;
        }
        for (int i = 0; i < mChildrenCount; i++) {
            if (mChildren[i] != null) {
                mChildren[i].assignParent(null);
                mChildren[i] = null;
            }
        }
        mChildrenCount = 0;
    }

    public void setClipToPadding(boolean clipToPadding) {
    }

    public void setClipChildren(boolean clipChildren) {
    }

    public void setDescendantFocusability(int focusability) {
    }

    public void setMeasureWithLargestChildEnabled(boolean enabled) {
    }

    public void setAddStatesFromChildren(boolean addsStates) {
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

    @Override
    public View findViewById(int id) {
        if (id == 0) {
            return null;
        }
        if (mID == id) {
            return this;
        }
        if (mChildren == null) {
            return null;
        }
        for (int i = 0; i < mChildrenCount; i++) {
            View child = mChildren[i];
            if (child != null) {
                View found = child.findViewById(id);
                if (found != null) {
                    return found;
                }
            }
        }
        return null;
    }
}
