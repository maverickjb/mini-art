package android.widget;

import android.R;
import android.content.Context;
import android.content.res.TypedArray;
import android.view.View;

/**
 * The constructor and setters used when an activity builds a TextView in code.
 */
public class TextView extends View {
    protected CharSequence text;
    protected float textSize;
    protected int textColor;
    protected int gravity;
    protected boolean allCaps;

    public TextView(Context context) {
        super(context);
    }

    public TextView(Context context, android.util.AttributeSet attrs) {
        this(context, attrs, 0);
    }

    public TextView(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
        applyTextAllCaps(context, attrs, defStyleAttr);
    }

    /**
     * Framework TextView reads textAllCaps from the text appearance named by the
     * default style, then from the widget attributes. AppCompatButton relies on
     * that for the Material button appearance.
     */
    private void applyTextAllCaps(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        if (context == null) {
            return;
        }
        TypedArray appearance = context.obtainStyledAttributes(attrs,
                new int[] { 0x01010034 }, defStyleAttr, 0);
        int appearanceId = appearance.getResourceId(0, 0);
        appearance.recycle();
        if (appearanceId != 0) {
            TypedArray textAppearance = context.obtainStyledAttributes(appearanceId,
                    new int[] { R.attr.textAllCaps });
            if (textAppearance.hasValue(0)) {
                setAllCaps(textAppearance.getBoolean(0, false));
            }
            textAppearance.recycle();
        }
        TypedArray direct = context.obtainStyledAttributes(attrs,
                new int[] { R.attr.textAllCaps }, defStyleAttr, 0);
        if (direct.hasValue(0)) {
            setAllCaps(direct.getBoolean(0, false));
        }
        direct.recycle();
    }

    public void setText(CharSequence text) {
        this.text = text;
        invalidate();
    }

    public CharSequence getText() {
        return text;
    }

    public void setTextSize(float size) {
        this.textSize = size;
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

    public int getCompoundPaddingTop() {
        return getPaddingTop();
    }

    public int getCompoundPaddingBottom() {
        return getPaddingBottom();
    }

    public void forceLayout() {
    }

    public void setFilters(android.text.InputFilter[] filters) {
    }

    public void setTextAppearance(android.content.Context context, int resId) {
    }
}
