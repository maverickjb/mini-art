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

    public TextView(Context context) {
        super(context);
    }

    public void setText(CharSequence text) {
        this.text = text;
    }

    public CharSequence getText() {
        return text;
    }

    public void setTextSize(float size) {
        this.textSize = size;
    }

    public void setTextColor(int color) {
        this.textColor = color;
    }

    public void setGravity(int gravity) {
        this.gravity = gravity;
    }
}
