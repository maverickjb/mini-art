package android.view;

import android.content.Context;

/**
 * The {@code View(Context)} and {@code setBackgroundColor} path used by a
 * programmatically created widget. The rest of View stays out of this dex.
 */
public class View {
    public interface OnClickListener {
        void onClick(View v);
    }

    protected Context context;
    protected int backgroundColor;
    protected int mID;
    protected int mPaddingLeft;
    protected int mPaddingTop;
    protected int mPaddingRight;
    protected int mPaddingBottom;
    protected int mMinWidth;
    protected int mMinHeight;
    protected ViewGroup.LayoutParams mLayoutParams;
    protected OnClickListener mOnClickListener;

    public View(Context context) {
        this.context = context;
    }

    public void setBackgroundColor(int color) {
        this.backgroundColor = color;
    }

    public void setPadding(int left, int top, int right, int bottom) {
        mPaddingLeft = left;
        mPaddingTop = top;
        mPaddingRight = right;
        mPaddingBottom = bottom;
    }

    public void setMinimumWidth(int minWidth) {
        mMinWidth = minWidth;
    }

    public void setMinimumHeight(int minHeight) {
        mMinHeight = minHeight;
    }

    public void setLayoutParams(ViewGroup.LayoutParams params) {
        mLayoutParams = params;
    }

    public ViewGroup.LayoutParams getLayoutParams() {
        return mLayoutParams;
    }

    public void setOnClickListener(OnClickListener listener) {
        mOnClickListener = listener;
    }

    public void setId(int id) {
        mID = id;
    }

    public int getId() {
        return mID;
    }

    /**
     * Ask the platform mirror to refresh from Java fields. mini-art binds this
     * to a display sync; it is not a full Android draw pass.
     */
    public void invalidate() {
    }

    /**
     * Look up this view or a descendant by {@code mID}. Id {@code 0} never matches
     * (inflate leaves unset ids at 0). {@link ViewGroup} overrides to walk children.
     */
    public View findViewById(int id) {
        if (id == 0) {
            return null;
        }
        if (mID == id) {
            return this;
        }
        return null;
    }
}
