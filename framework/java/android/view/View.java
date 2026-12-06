package android.view;

import android.content.Context;

/**
 * The {@code View(Context)} and {@code setBackgroundColor} path used by a
 * programmatically created widget. The rest of View stays out of this dex.
 */
public class View {
    protected Context context;
    protected int backgroundColor;

    public View(Context context) {
        this.context = context;
    }

    public void setBackgroundColor(int color) {
        this.backgroundColor = color;
    }
}
