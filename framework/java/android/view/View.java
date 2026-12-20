package android.view;

import android.content.Context;
import android.content.res.Resources;

/**
 * View measurement and layout follow Android 9. requestLayout bubbles to
 * ViewRootImpl; the platform copies the resulting frames onto LVGL.
 */
public class View {
    public static final int VISIBLE = 0x00000000;
    public static final int INVISIBLE = 0x00000004;
    public static final int GONE = 0x00000008;

    public static final int MEASURED_SIZE_MASK = 0x00ffffff;
    public static final int MEASURED_STATE_MASK = 0xff000000;
    public static final int MEASURED_STATE_TOO_SMALL = 0x01000000;
    public static final int MEASURED_HEIGHT_STATE_SHIFT = 16;

    private static final int PFLAG_MEASURED_DIMENSION_SET = 0x00000800;
    private static final int PFLAG_FORCE_LAYOUT = 0x00001000;
    private static final int PFLAG_LAYOUT_REQUIRED = 0x00002000;
    private static final int PFLAG3_IS_LAID_OUT = 0x4;
    private static final int PFLAG3_MEASURE_NEEDED_BEFORE_LAYOUT = 0x8;

    public interface OnClickListener {
        void onClick(View v);
    }

    protected Context context;
    protected ViewParent mParent;
    protected int mVisibility;
    protected int backgroundColor;
    protected float cornerRadius = -1.0f;
    protected android.graphics.drawable.Drawable mBackground;
    protected android.content.res.ColorStateList mBackgroundTintList;
    protected int mID;
    protected Object mTag;
    protected int mPaddingLeft;
    protected int mPaddingTop;
    protected int mPaddingRight;
    protected int mPaddingBottom;
    protected int mMinWidth;
    protected int mMinHeight;
    protected ViewGroup.LayoutParams mLayoutParams;
    protected OnClickListener mOnClickListener;

    private int mPrivateFlags = PFLAG_FORCE_LAYOUT;
    private int mPrivateFlags3;
    private int mLeft;
    private int mTop;
    private int mRight;
    private int mBottom;
    private int mMeasuredWidth;
    private int mMeasuredHeight;
    private int mOldWidthMeasureSpec = Integer.MIN_VALUE;
    private int mOldHeightMeasureSpec = Integer.MIN_VALUE;

    public View(Context context) {
        this.context = context;
    }

    public View(Context context, android.util.AttributeSet attrs) {
        this(context);
    }

    public View(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        this(context, attrs);
        applyBackgroundFromAttributes(attrs, defStyleAttr);
    }

    /**
     * AOSP View reads {@code android:background} from the AttributeSet / default
     * style and installs that drawable. AppCompat then tints the installed
     * background; a drawable id must not be treated as a color.
     */
    private void applyBackgroundFromAttributes(android.util.AttributeSet attrs, int defStyleAttr) {
        android.content.res.TypedArray styled;
        android.graphics.drawable.Drawable background;

        if (context == null) {
            return;
        }
        styled = context.obtainStyledAttributes(attrs, new int[] { android.R.attr.background },
                defStyleAttr, 0);
        if (styled.hasValue(0)) {
            background = styled.getDrawable(0);
            if (background != null) {
                setBackgroundDrawable(background);
            }
        }
        styled.recycle();
    }

    public void setBackgroundColor(int color) {
        this.backgroundColor = color;
    }

    public void setPadding(int left, int top, int right, int bottom) {
        mPaddingLeft = left;
        mPaddingTop = top;
        mPaddingRight = right;
        mPaddingBottom = bottom;
        requestLayout();
    }

    public void setMinimumWidth(int minWidth) {
        mMinWidth = minWidth;
        requestLayout();
    }

    public void setMinimumHeight(int minHeight) {
        mMinHeight = minHeight;
        requestLayout();
    }

    public void setLayoutParams(ViewGroup.LayoutParams params) {
        mLayoutParams = params;
        requestLayout();
    }

    public ViewGroup.LayoutParams getLayoutParams() {
        return mLayoutParams;
    }

    public void setOnClickListener(OnClickListener listener) {
        mOnClickListener = listener;
    }

    public Context getContext() {
        return context;
    }

    public ViewParent getParent() {
        return mParent;
    }

    void assignParent(ViewParent parent) {
        mParent = parent;
    }

    public void setVisibility(int visibility) {
        mVisibility = visibility;
    }

    public int getVisibility() {
        return mVisibility;
    }

    public void requestLayout() {
        mPrivateFlags |= PFLAG_FORCE_LAYOUT;
        if (mParent != null && !mParent.isLayoutRequested()) {
            mParent.requestLayout();
        }
    }

    public boolean isLayoutRequested() {
        return (mPrivateFlags & PFLAG_FORCE_LAYOUT) == PFLAG_FORCE_LAYOUT;
    }

    public void setWillNotDraw(boolean willNotDraw) {
    }

    public void setWillNotCacheDrawing(boolean willNotCacheDrawing) {
    }

    public void setFocusable(boolean focusable) {
    }

    public void setFocusableInTouchMode(boolean focusableInTouchMode) {
    }

    public void setClickable(boolean clickable) {
    }

    public void setLongClickable(boolean longClickable) {
    }

    public void setEnabled(boolean enabled) {
    }

    public boolean isEnabled() {
        return true;
    }

    public void setSelected(boolean selected) {
    }

    public void setActivated(boolean activated) {
    }

    public void setPressed(boolean pressed) {
    }

    public void setBackground(android.graphics.drawable.Drawable background) {
        setBackgroundDrawable(background);
    }

    public void setBackgroundDrawable(android.graphics.drawable.Drawable background) {
        mBackground = background;
        if (mBackgroundTintList != null && background != null) {
            background.setTintList(mBackgroundTintList);
        }
        applyBackgroundDrawable();
    }

    public void setBackgroundTintList(android.content.res.ColorStateList tint) {
        mBackgroundTintList = tint;
        if (mBackground != null) {
            mBackground.setTintList(tint);
            applyBackgroundDrawable();
        }
    }

    public void setBackgroundTintMode(android.graphics.PorterDuff.Mode tintMode) {
        if (mBackground != null) {
            mBackground.setTintMode(tintMode);
        }
    }

    public android.content.res.ColorStateList getBackgroundTintList() {
        return mBackgroundTintList;
    }

    /** Copy the resolved drawable fill and corner radius onto this view. */
    public void applyBackgroundDrawable() {
        int color;
        float radius;

        if (mBackground == null) {
            return;
        }
        color = mBackground.getResolvedColor();
        radius = mBackground.getResolvedCornerRadius();
        if (color != 0) {
            backgroundColor = color;
        }
        if (radius > 0.0f) {
            cornerRadius = radius;
        }
        android.util.Log.i("Drawable", "background color=" + backgroundColor
                + " radius=" + (int) cornerRadius);
    }

    public void setBackgroundResource(int resid) {
        if (context != null && resid != 0) {
            setBackgroundDrawable(context.getDrawable(resid));
        }
    }

    public android.graphics.drawable.Drawable getBackground() {
        return mBackground;
    }

    public android.graphics.drawable.Drawable getForeground() {
        return null;
    }

    public boolean isForegroundInsidePadding() {
        return true;
    }

    public int[] getDrawableState() {
        return new int[0];
    }

    protected void drawableStateChanged() {
    }

    public void setLayoutDirection(int layoutDirection) {
    }

    public int getLayoutDirection() {
        return 0;
    }

    public void setTextDirection(int textDirection) {
    }

    public void setFitsSystemWindows(boolean fitSystemWindows) {
    }

    public boolean getFitsSystemWindows() {
        return false;
    }

    protected boolean fitSystemWindows(android.graphics.Rect insets) {
        return false;
    }

    public void setPaddingRelative(int start, int top, int end, int bottom) {
        setPadding(start, top, end, bottom);
    }

    public int getPaddingLeft() {
        return mPaddingLeft;
    }

    public int getPaddingTop() {
        return mPaddingTop;
    }

    public int getPaddingRight() {
        return mPaddingRight;
    }

    public int getPaddingBottom() {
        return mPaddingBottom;
    }

    public void setImportantForAccessibility(int mode) {
    }

    public void setAlpha(float alpha) {
    }

    public float getAlpha() {
        return 1.0f;
    }

    public void setTag(Object tag) {
        mTag = tag;
    }

    public Object getTag() {
        return mTag;
    }

    public void setTag(int key, Object tag) {
    }

    public Object getTag(int key) {
        return null;
    }

    public void setContentDescription(CharSequence contentDescription) {
    }

    public CharSequence getContentDescription() {
        return null;
    }

    public void setSaveEnabled(boolean enabled) {
    }

    public void setKeepScreenOn(boolean keepScreenOn) {
    }

    public void setSoundEffectsEnabled(boolean soundEffectsEnabled) {
    }

    public void setHapticFeedbackEnabled(boolean hapticFeedbackEnabled) {
    }

    public void setFilterTouchesWhenObscured(boolean enabled) {
    }

    public boolean post(Runnable action) {
        if (action != null) {
            action.run();
        }
        return true;
    }

    public boolean postDelayed(Runnable action, long delayMillis) {
        return post(action);
    }

    public void postOnAnimation(Runnable action) {
        post(action);
    }

    public void postOnAnimationDelayed(Runnable action, long delayMillis) {
        post(action);
    }

    public boolean removeCallbacks(Runnable action) {
        return true;
    }

    public View getRootView() {
        View current = this;
        while (current.mParent instanceof View) {
            current = (View) current.mParent;
        }
        return current;
    }

    public android.os.IBinder getWindowToken() {
        return null;
    }

    public boolean isAttachedToWindow() {
        return mParent != null;
    }

    public boolean isLaidOut() {
        return (mPrivateFlags3 & PFLAG3_IS_LAID_OUT) == PFLAG3_IS_LAID_OUT;
    }

    public boolean isInLayout() {
        return false;
    }

    public final int getLeft() {
        return mLeft;
    }

    public final int getTop() {
        return mTop;
    }

    public final int getRight() {
        return mRight;
    }

    public final int getBottom() {
        return mBottom;
    }

    public final int getWidth() {
        return mRight - mLeft;
    }

    public final int getHeight() {
        return mBottom - mTop;
    }

    public final int getMeasuredWidth() {
        return mMeasuredWidth & MEASURED_SIZE_MASK;
    }

    public final int getMeasuredHeight() {
        return mMeasuredHeight & MEASURED_SIZE_MASK;
    }

    public final int getMeasuredWidthAndState() {
        return mMeasuredWidth;
    }

    public final int getMeasuredHeightAndState() {
        return mMeasuredHeight;
    }

    public final int getMeasuredState() {
        return (mMeasuredWidth & MEASURED_STATE_MASK)
                | ((mMeasuredHeight >> 16) & (MEASURED_STATE_MASK >> 16));
    }

    public static int combineMeasuredStates(int curState, int newState) {
        return curState | newState;
    }

    /**
     * Measure this view. The parent supplies the constraints; subclasses
     * implement the measurement in {@link #onMeasure(int, int)}.
     */
    public final void measure(int widthMeasureSpec, int heightMeasureSpec) {
        boolean forceLayout = (mPrivateFlags & PFLAG_FORCE_LAYOUT) == PFLAG_FORCE_LAYOUT;
        boolean specChanged = widthMeasureSpec != mOldWidthMeasureSpec
                || heightMeasureSpec != mOldHeightMeasureSpec;
        if (forceLayout || specChanged) {
            mPrivateFlags &= ~PFLAG_MEASURED_DIMENSION_SET;
            onMeasure(widthMeasureSpec, heightMeasureSpec);
            mPrivateFlags3 &= ~PFLAG3_MEASURE_NEEDED_BEFORE_LAYOUT;
            if ((mPrivateFlags & PFLAG_MEASURED_DIMENSION_SET) != PFLAG_MEASURED_DIMENSION_SET) {
                throw new IllegalStateException(getClass().getName()
                        + "#onMeasure() did not set the measured dimension by calling"
                        + " setMeasuredDimension()");
            }
            mPrivateFlags |= PFLAG_LAYOUT_REQUIRED;
        }
        mOldWidthMeasureSpec = widthMeasureSpec;
        mOldHeightMeasureSpec = heightMeasureSpec;
    }

    /**
     * Default measurement uses the suggested minimum, unless the MeasureSpec
     * supplies a size. Subclasses override this and must call
     * {@link #setMeasuredDimension(int, int)}.
     */
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        setMeasuredDimension(getDefaultSize(getSuggestedMinimumWidth(), widthMeasureSpec),
                getDefaultSize(getSuggestedMinimumHeight(), heightMeasureSpec));
    }

    protected final void setMeasuredDimension(int measuredWidth, int measuredHeight) {
        mMeasuredWidth = measuredWidth;
        mMeasuredHeight = measuredHeight;
        mPrivateFlags |= PFLAG_MEASURED_DIMENSION_SET;
    }

    public static int resolveSize(int size, int measureSpec) {
        return resolveSizeAndState(size, measureSpec, 0) & MEASURED_SIZE_MASK;
    }

    public static int resolveSizeAndState(int size, int measureSpec, int childMeasuredState) {
        int specMode = MeasureSpec.getMode(measureSpec);
        int specSize = MeasureSpec.getSize(measureSpec);
        int result;
        switch (specMode) {
        case MeasureSpec.AT_MOST:
            if (specSize < size) {
                result = specSize | MEASURED_STATE_TOO_SMALL;
            } else {
                result = size;
            }
            break;
        case MeasureSpec.EXACTLY:
            result = specSize;
            break;
        case MeasureSpec.UNSPECIFIED:
        default:
            result = size;
            break;
        }
        return result | (childMeasuredState & MEASURED_STATE_MASK);
    }

    public static int getDefaultSize(int size, int measureSpec) {
        int result = size;
        int specMode = MeasureSpec.getMode(measureSpec);
        int specSize = MeasureSpec.getSize(measureSpec);
        switch (specMode) {
        case MeasureSpec.UNSPECIFIED:
            result = size;
            break;
        case MeasureSpec.AT_MOST:
        case MeasureSpec.EXACTLY:
            result = specSize;
            break;
        default:
            break;
        }
        return result;
    }

    protected int getSuggestedMinimumHeight() {
        return mMinHeight;
    }

    protected int getSuggestedMinimumWidth() {
        return mMinWidth;
    }

    public void forceLayout() {
        mPrivateFlags |= PFLAG_FORCE_LAYOUT;
    }

    /**
     * Assign this view's frame, then let {@link #onLayout} place children.
     * Coordinates are relative to the parent.
     */
    public void layout(int l, int t, int r, int b) {
        if ((mPrivateFlags3 & PFLAG3_MEASURE_NEEDED_BEFORE_LAYOUT) != 0) {
            onMeasure(mOldWidthMeasureSpec, mOldHeightMeasureSpec);
            mPrivateFlags3 &= ~PFLAG3_MEASURE_NEEDED_BEFORE_LAYOUT;
        }

        boolean changed = setFrame(l, t, r, b);
        if (changed || (mPrivateFlags & PFLAG_LAYOUT_REQUIRED) == PFLAG_LAYOUT_REQUIRED) {
            onLayout(changed, l, t, r, b);
            mPrivateFlags &= ~PFLAG_LAYOUT_REQUIRED;
        }
        mPrivateFlags &= ~PFLAG_FORCE_LAYOUT;
        mPrivateFlags3 |= PFLAG3_IS_LAID_OUT;
    }

    protected void onLayout(boolean changed, int left, int top, int right, int bottom) {
    }

    protected boolean setFrame(int left, int top, int right, int bottom) {
        if (mLeft == left && mTop == top && mRight == right && mBottom == bottom) {
            return false;
        }
        mLeft = left;
        mTop = top;
        mRight = right;
        mBottom = bottom;
        return true;
    }

    /**
     * A MeasureSpec packs a size and a constraint mode into one int.
     * The parent passes these values to {@link View#measure(int, int)}.
     */
    public static class MeasureSpec {
        private static final int MODE_SHIFT = 30;
        private static final int MODE_MASK = 0x3 << MODE_SHIFT;

        public static final int UNSPECIFIED = 0 << MODE_SHIFT;
        public static final int EXACTLY = 1 << MODE_SHIFT;
        public static final int AT_MOST = 2 << MODE_SHIFT;

        public static int makeMeasureSpec(int size, int mode) {
            return (size & ~MODE_MASK) | (mode & MODE_MASK);
        }

        public static int getMode(int measureSpec) {
            return measureSpec & MODE_MASK;
        }

        public static int getSize(int measureSpec) {
            return measureSpec & ~MODE_MASK;
        }

        private MeasureSpec() {
        }
    }

    public void setSystemUiVisibility(int visibility) {
    }

    public int getSystemUiVisibility() {
        return 0;
    }

    public void setOnSystemUiVisibilityChangeListener(OnSystemUiVisibilityChangeListener listener) {
    }

    public interface OnSystemUiVisibilityChangeListener {
        void onSystemUiVisibilityChange(int visibility);
    }

    public void addOnAttachStateChangeListener(OnAttachStateChangeListener listener) {
    }

    public void removeOnAttachStateChangeListener(OnAttachStateChangeListener listener) {
    }

    public interface OnAttachStateChangeListener {
        void onViewAttachedToWindow(View v);

        void onViewDetachedFromWindow(View v);
    }

    public void setOnApplyWindowInsetsListener(OnApplyWindowInsetsListener listener) {
    }

    public interface OnApplyWindowInsetsListener {
        WindowInsets onApplyWindowInsets(View v, WindowInsets insets);
    }

    public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        return insets;
    }

    public void requestApplyInsets() {
    }

    public void jumpDrawablesToCurrentState() {
    }

    protected void onFinishInflate() {
    }

    public void setTranslationX(float translationX) {
    }

    public void setTranslationY(float translationY) {
    }

    public void setElevation(float elevation) {
    }

    public void setClipToOutline(boolean clipToOutline) {
    }

    public Resources getResources() {
        return context != null ? context.getResources() : Resources.getSystem();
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
     * Declared native so DEX-first resolution does not run an empty body and
     * skip the C binding.
     */
    public native void invalidate();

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
