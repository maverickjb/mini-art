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
    protected OnClickListener mOnClickListener;

    public View(Context context) {
        this.context = context;
    }

    public void setBackgroundColor(int color) {
        this.backgroundColor = color;
    }

    public void setOnClickListener(OnClickListener listener) {
        mOnClickListener = listener;
    }
}
