package android.widget;

import android.R;
import android.content.Context;
import android.content.res.TypedArray;
import android.graphics.Paint;
import android.view.View;
import android.view.View.MeasureSpec;

/**
 * The constructor and setters used when an activity builds a TextView in code.
 */
public class TextView extends View {
    protected CharSequence text;
    protected float textSize;
    protected int textColor;
    protected int gravity;
    protected boolean allCaps;
    private final Paint mTextPaint = new Paint();

    public TextView(Context context) {
        this(context, null);
    }

    public TextView(Context context, android.util.AttributeSet attrs) {
        this(context, attrs, android.R.attr.textViewStyle);
    }

    public TextView(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        applyTextAppearanceFromAttributes(context, attrs, defStyleAttr);
    }

    /**
     * AOSP TextView reads {@code textAppearance} first, then lets widget
     * attributes override size, color, and all-caps.
     */
    private void applyTextAppearanceFromAttributes(Context context, android.util.AttributeSet attrs,
            int defStyleAttr) {
        if (context == null) {
            return;
        }
        TypedArray appearance = context.obtainStyledAttributes(attrs,
                new int[] { R.attr.textAppearance }, defStyleAttr, 0);
        int appearanceId = appearance.getResourceId(0, 0);
        appearance.recycle();
        if (appearanceId != 0) {
            setTextAppearance(context, appearanceId);
        }
        TypedArray direct = context.obtainStyledAttributes(attrs,
                new int[] { R.attr.textSize, R.attr.textColor, R.attr.textAllCaps, R.attr.gravity,
                        R.attr.fontFamily },
                defStyleAttr, 0);
        applyTextAppearanceValues(direct);
        direct.recycle();
        android.util.Log.i("Styled", "applied textSize=" + (int) textSize
                + " textColor=" + textColor
                + " textAllCaps=" + (allCaps ? 1 : 0)
                + " appearance=" + appearanceId);
    }

    private void applyTextAppearanceValues(TypedArray appearance) {
        if (appearance == null) {
            return;
        }
        if (appearance.hasValue(0)) {
            setTextSize(appearance.getDimension(0, textSize));
        }
        if (appearance.hasValue(1)) {
            setTextColor(appearance.getColor(1, textColor));
        }
        if (appearance.hasValue(2)) {
            setAllCaps(appearance.getBoolean(2, false));
        }
        if (appearance.hasValue(3)) {
            setGravity(appearance.getInt(3, gravity));
        }
        if (appearance.hasValue(4)) {
            String family = appearance.getString(4);
            if (family != null) {
                setTypeface(android.graphics.Typeface.create(family, android.graphics.Typeface.NORMAL));
            }
        }
    }

    public void setText(CharSequence text) {
        this.text = text;
        requestLayout();
        invalidate();
    }

    public CharSequence getText() {
        return text;
    }

    public void setTextSize(float size) {
        this.textSize = size;
        requestLayout();
        invalidate();
    }

    public void setTextColor(int color) {
        this.textColor = color;
        invalidate();
    }

    public void setGravity(int gravity) {
        this.gravity = gravity;
    }

    public void setAllCaps(boolean allCaps) {
        this.allCaps = allCaps;
        requestLayout();
        invalidate();
    }

    public void setTextSize(int unit, float size) {
        setTextSize(size);
    }

    public float getTextSize() {
        return textSize;
    }

    public void setTextColor(android.content.res.ColorStateList colors) {
        if (colors != null) {
            setTextColor(colors.getDefaultColor());
        }
    }

    public void setHintTextColor(android.content.res.ColorStateList colors) {
    }

    public void setLinkTextColor(android.content.res.ColorStateList colors) {
    }

    public void setTypeface(android.graphics.Typeface typeface) {
    }

    public void setTypeface(android.graphics.Typeface typeface, int style) {
        setTypeface(typeface);
    }

    public android.text.method.TransformationMethod getTransformationMethod() {
        return null;
    }

    public void setTransformationMethod(android.text.method.TransformationMethod method) {
    }

    public android.graphics.drawable.Drawable[] getCompoundDrawables() {
        return new android.graphics.drawable.Drawable[] { null, null, null, null };
    }

    public android.graphics.drawable.Drawable[] getCompoundDrawablesRelative() {
        return getCompoundDrawables();
    }

    public void setCompoundDrawables(android.graphics.drawable.Drawable left,
            android.graphics.drawable.Drawable top, android.graphics.drawable.Drawable right,
            android.graphics.drawable.Drawable bottom) {
    }

    public void setCompoundDrawablesWithIntrinsicBounds(android.graphics.drawable.Drawable left,
            android.graphics.drawable.Drawable top, android.graphics.drawable.Drawable right,
            android.graphics.drawable.Drawable bottom) {
    }

    public void setCompoundDrawablesRelativeWithIntrinsicBounds(
            android.graphics.drawable.Drawable start, android.graphics.drawable.Drawable top,
            android.graphics.drawable.Drawable end, android.graphics.drawable.Drawable bottom) {
    }

    public void setTextLocales(android.os.LocaleList locales) {
    }

    public boolean setFontVariationSettings(String fontVariationSettings) {
        return false;
    }

    public int getAutoSizeTextType() {
        return 0;
    }

    public int getAutoSizeStepGranularity() {
        return -1;
    }

    public int getAutoSizeMinTextSize() {
        return -1;
    }

    public int getAutoSizeMaxTextSize() {
        return -1;
    }

    public int[] getAutoSizeTextAvailableSizes() {
        return new int[0];
    }

    public void setAutoSizeTextTypeWithDefaults(int autoSizeTextType) {
    }

    public void setAutoSizeTextTypeUniformWithConfiguration(int autoSizeMinTextSize,
            int autoSizeMaxTextSize, int autoSizeStepGranularity, int unit) {
    }

    public void setAutoSizeTextTypeUniformWithPresetSizes(int[] presetSizes, int unit) {
    }

    public int getMaxLines() {
        return Integer.MAX_VALUE;
    }

    public int getTotalPaddingLeft() {
        return getPaddingLeft();
    }

    public int getTotalPaddingRight() {
        return getPaddingRight();
    }

    public int getCompoundPaddingLeft() {
        return getPaddingLeft();
    }

    public int getCompoundPaddingRight() {
        return getPaddingRight();
    }

    public int getCompoundPaddingTop() {
        return getPaddingTop();
    }

    public int getCompoundPaddingBottom() {
        return getPaddingBottom();
    }

    /**
     * Wrap-content size is the platform glyph box plus padding, then the
     * suggested minimum. Unset text size uses the same 28 px default the
     * display uses for labels.
     */
    @Override
    protected void onMeasure(int widthMeasureSpec, int heightMeasureSpec) {
        int widthMode = MeasureSpec.getMode(widthMeasureSpec);
        int heightMode = MeasureSpec.getMode(heightMeasureSpec);
        int widthSize = MeasureSpec.getSize(widthMeasureSpec);
        int heightSize = MeasureSpec.getSize(heightMeasureSpec);
        int padH = getCompoundPaddingLeft() + getCompoundPaddingRight();
        int padV = getCompoundPaddingTop() + getCompoundPaddingBottom();
        String shown = measuredText();
        float size = textSize > 0.0f ? textSize : 28.0f;
        int maxContent = -1;
        int textWidth;
        int textHeight;
        int width;
        int height;
        Paint.FontMetrics metrics;

        mTextPaint.setTextSize(size);
        if (widthMode != MeasureSpec.UNSPECIFIED) {
            maxContent = widthSize - padH;
            if (maxContent < 0) {
                maxContent = 0;
            }
        }
        textWidth = ceilPx(mTextPaint.measureText(shown, maxContent));
        textHeight = ceilPx(mTextPaint.measureTextHeight(shown, maxContent));
        metrics = mTextPaint.getFontMetrics();
        if (textHeight <= 0) {
            textHeight = ceilPx(metrics.descent - metrics.ascent);
        }

        if (widthMode == MeasureSpec.EXACTLY) {
            width = widthSize;
        } else {
            width = textWidth + padH;
            width = Math.max(width, getSuggestedMinimumWidth());
            if (widthMode == MeasureSpec.AT_MOST) {
                width = Math.min(width, widthSize);
            }
        }

        if (heightMode == MeasureSpec.EXACTLY) {
            height = heightSize;
        } else {
            height = textHeight + padV;
            height = Math.max(height, getSuggestedMinimumHeight());
            if (heightMode == MeasureSpec.AT_MOST) {
                height = Math.min(height, heightSize);
            }
        }
        setMeasuredDimension(width, height);
    }

    private String measuredText() {
        String shown = text != null ? text.toString() : "";
        if (!allCaps || shown.length() == 0) {
            return shown;
        }
        /* String.toUpperCase is a no-op here: CaseMapper returns the input. */
        StringBuilder upper = new StringBuilder();
        for (int i = 0; i < shown.length(); i++) {
            char c = shown.charAt(i);
            if (c >= 'a' && c <= 'z') {
                c = (char) (c - ('a' - 'A'));
            }
            upper.append(c);
        }
        return upper.toString();
    }

    private static int ceilPx(float value) {
        int truncated = (int) value;
        if (value > truncated) {
            return truncated + 1;
        }
        return truncated;
    }

    @Override
    public void forceLayout() {
        super.forceLayout();
    }

    public void setFilters(android.text.InputFilter[] filters) {
    }

    public void setTextAppearance(android.content.Context context, int resId) {
        if (context == null || resId == 0) {
            return;
        }
        TypedArray appearance = context.obtainStyledAttributes(resId,
                new int[] { R.attr.textSize, R.attr.textColor, R.attr.textAllCaps, R.attr.gravity,
                        R.attr.fontFamily });
        android.util.Log.i("Styled", "appearance=" + resId
                + " textSize=" + (appearance.hasValue(0)
                        ? appearance.getDimensionPixelSize(0, 0) : -1)
                + " textColor=" + (appearance.hasValue(1)
                        ? appearance.getColor(1, 0) : 0)
                + " textAllCaps=" + (appearance.hasValue(2)
                        && appearance.getBoolean(2, false) ? 1 : 0)
                + " fontFamily=" + appearance.getString(4));
        applyTextAppearanceValues(appearance);
        appearance.recycle();
    }
}
