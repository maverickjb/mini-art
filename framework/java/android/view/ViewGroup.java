package android.view;

import android.R;
import android.content.Context;
import android.content.res.TypedArray;
import android.util.AttributeSet;
import android.util.XmlAttributeSet;

/**
 * Sole owner of the live View parent/child tree in mini-art ({@code mChildren}).
 * Inflate and the platform bridge must use {@link #addView}, {@link #getChildCount},
 * and {@link #getChildAt} — C must not keep a parallel child list.
 * Child measurement helpers live here. Group {@code onMeasure}/{@code onLayout}
 * stay with each layout class.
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
            this.gravity = source.gravity;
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
        if (params == null) {
            params = child.getLayoutParams();
            if (params == null) {
                params = generateDefaultLayoutParams();
            }
        }
        if (!checkLayoutParams(params)) {
            params = generateLayoutParams(params);
        }
        child.setLayoutParams(params);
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
        requestLayout();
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

    /**
     * Measure every child that is not {@link #GONE}.
     */
    protected void measureChildren(int widthMeasureSpec, int heightMeasureSpec) {
        for (int i = 0; i < mChildrenCount; i++) {
            View child = mChildren[i];
            if (child != null && child.getVisibility() != GONE) {
                measureChild(child, widthMeasureSpec, heightMeasureSpec);
            }
        }
    }

    protected void measureChild(View child, int parentWidthMeasureSpec, int parentHeightMeasureSpec) {
        LayoutParams lp = child.getLayoutParams();
        int childWidthMeasureSpec = getChildMeasureSpec(parentWidthMeasureSpec,
                mPaddingLeft + mPaddingRight, lp.width);
        int childHeightMeasureSpec = getChildMeasureSpec(parentHeightMeasureSpec,
                mPaddingTop + mPaddingBottom, lp.height);
        child.measure(childWidthMeasureSpec, childHeightMeasureSpec);
    }

    protected void measureChildWithMargins(View child, int parentWidthMeasureSpec, int widthUsed,
            int parentHeightMeasureSpec, int heightUsed) {
        MarginLayoutParams lp = (MarginLayoutParams) child.getLayoutParams();
        int childWidthMeasureSpec = getChildMeasureSpec(parentWidthMeasureSpec,
                mPaddingLeft + mPaddingRight + lp.leftMargin + lp.rightMargin + widthUsed, lp.width);
        int childHeightMeasureSpec = getChildMeasureSpec(parentHeightMeasureSpec,
                mPaddingTop + mPaddingBottom + lp.topMargin + lp.bottomMargin + heightUsed, lp.height);
        child.measure(childWidthMeasureSpec, childHeightMeasureSpec);
    }

    /**
     * Combine this group's MeasureSpec with one child dimension.
     */
    public static int getChildMeasureSpec(int spec, int padding, int childDimension) {
        int specMode = MeasureSpec.getMode(spec);
        int specSize = MeasureSpec.getSize(spec);
        int size = Math.max(0, specSize - padding);
        int resultSize = 0;
        int resultMode = 0;

        switch (specMode) {
        case MeasureSpec.EXACTLY:
            if (childDimension >= 0) {
                resultSize = childDimension;
                resultMode = MeasureSpec.EXACTLY;
            } else if (childDimension == LayoutParams.MATCH_PARENT) {
                resultSize = size;
                resultMode = MeasureSpec.EXACTLY;
            } else if (childDimension == LayoutParams.WRAP_CONTENT) {
                resultSize = size;
                resultMode = MeasureSpec.AT_MOST;
            }
            break;
        case MeasureSpec.AT_MOST:
            if (childDimension >= 0) {
                resultSize = childDimension;
                resultMode = MeasureSpec.EXACTLY;
            } else if (childDimension == LayoutParams.MATCH_PARENT) {
                resultSize = size;
                resultMode = MeasureSpec.AT_MOST;
            } else if (childDimension == LayoutParams.WRAP_CONTENT) {
                resultSize = size;
                resultMode = MeasureSpec.AT_MOST;
            }
            break;
        case MeasureSpec.UNSPECIFIED:
            if (childDimension >= 0) {
                resultSize = childDimension;
                resultMode = MeasureSpec.EXACTLY;
            } else if (childDimension == LayoutParams.MATCH_PARENT) {
                resultSize = size;
                resultMode = MeasureSpec.UNSPECIFIED;
            } else if (childDimension == LayoutParams.WRAP_CONTENT) {
                resultSize = size;
                resultMode = MeasureSpec.UNSPECIFIED;
            }
            break;
        default:
            break;
        }
        return MeasureSpec.makeMeasureSpec(resultSize, resultMode);
    }

    /**
     * Layout params for a child inflated into this group. Subclasses return
     * their own {@link LayoutParams} type.
     */
    public LayoutParams generateLayoutParams(AttributeSet attrs) {
        MarginLayoutParams lp = new MarginLayoutParams(readLayoutDimension(attrs, "layout_width"),
                readLayoutDimension(attrs, "layout_height"));
        readMarginLayoutParams(lp, attrs);
        return lp;
    }

    protected LayoutParams generateDefaultLayoutParams() {
        return new MarginLayoutParams(LayoutParams.WRAP_CONTENT, LayoutParams.WRAP_CONTENT);
    }

    protected LayoutParams generateLayoutParams(LayoutParams p) {
        if (p instanceof MarginLayoutParams) {
            return new MarginLayoutParams((MarginLayoutParams) p);
        }
        return new MarginLayoutParams(p);
    }

    protected boolean checkLayoutParams(LayoutParams p) {
        return p != null;
    }

    protected static int readLayoutDimension(AttributeSet attrs, String name) {
        if (attrs == null) {
            return LayoutParams.WRAP_CONTENT;
        }
        return attrs.getAttributeIntValue(null, name, LayoutParams.WRAP_CONTENT);
    }

    public void readMarginLayoutParams(MarginLayoutParams lp, AttributeSet attrs) {
        if (lp == null || attrs == null || context == null) {
            return;
        }
        TypedArray viewTa = context.obtainStyledAttributes(attrs, R.styleable.View, 0, 0);
        int marginL = 0;
        int marginT = 0;
        int marginR = 0;
        int marginB = 0;
        if (viewTa.hasValue(R.styleable.View_layout_margin)) {
            int margin = viewTa.getDimensionPixelSize(R.styleable.View_layout_margin, 0);
            marginL = marginT = marginR = marginB = margin;
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginLeft)) {
            marginL = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginLeft, marginL);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginTop)) {
            marginT = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginTop, marginT);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginRight)) {
            marginR = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginRight, marginR);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginBottom)) {
            marginB = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginBottom, marginB);
        }
        viewTa.recycle();
        lp.setMargins(marginL, marginT, marginR, marginB);
        if (attrs instanceof XmlAttributeSet
                && ((XmlAttributeSet) attrs).hasAttribute("layout_gravity")) {
            lp.gravity = attrs.getAttributeIntValue(null, "layout_gravity", -1);
        }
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
