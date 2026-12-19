package android.widget;

import android.content.Context;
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
        super(context, attrs);
    }

    public TextView(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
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
}
