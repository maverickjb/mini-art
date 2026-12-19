package android.view;

import android.content.Context;
import android.content.res.Resources;

/**
 * The {@code View(Context)} and {@code setBackgroundColor} path used by a
 * programmatically created widget. The rest of View stays out of this dex.
 */
public class View {
    public static final int VISIBLE = 0x00000000;
    public static final int INVISIBLE = 0x00000004;
    public static final int GONE = 0x00000008;

    public interface OnClickListener {
        void onClick(View v);
    }

    protected Context context;
    protected ViewParent mParent;
    protected int mVisibility;
    protected int backgroundColor;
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

    public View(Context context) {
        this.context = context;
    }

    public View(Context context, android.util.AttributeSet attrs) {
        this(context);
    }

    public View(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        this(context, attrs);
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
    }

    public void setBackgroundDrawable(android.graphics.drawable.Drawable background) {
    }

    public void setBackgroundResource(int resid) {
    }

    public android.graphics.drawable.Drawable getBackground() {
        return null;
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
        return true;
    }

    public boolean isInLayout() {
        return false;
    }

    public int getWidth() {
        return 0;
    }

    public int getHeight() {
        return 0;
    }

    public int getMeasuredWidth() {
        return 0;
    }

    public int getMeasuredHeight() {
        return 0;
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
