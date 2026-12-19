package android.widget;

import android.content.Context;

/** Framework hierarchy class for mini-art. */
public class Button extends TextView {
    public Button(Context context) {
        super(context);
    }

    public Button(Context context, android.util.AttributeSet attrs) {
        super(context, attrs, android.R.attr.buttonStyle);
    }

    public Button(Context context, android.util.AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);
    }
}
