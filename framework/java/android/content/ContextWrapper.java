package android.content;

import android.content.res.Resources;
import android.content.res.TypedArray;
import android.util.AttributeSet;

public class ContextWrapper extends Context {
    Context mBase;

    public ContextWrapper(Context base) {
        mBase = base;
    }

    public Context getBaseContext() {
        return mBase;
    }

    @Override
    public Resources getResources() {
        return mBase != null ? mBase.getResources() : Resources.getSystem();
    }

    @Override
    public Resources.Theme getTheme() {
        return mBase != null ? mBase.getTheme() : getResources().getTheme();
    }

    @Override
    public android.graphics.drawable.Drawable getDrawable(int id) {
        return mBase != null ? mBase.getDrawable(id) : super.getDrawable(id);
    }

    @Override
    public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs) {
        return obtainStyledAttributes(set, attrs, 0, 0);
    }

    @Override
    public TypedArray obtainStyledAttributes(int[] attrs) {
        return obtainStyledAttributes(null, attrs, 0, 0);
    }

    @Override
    public TypedArray obtainStyledAttributes(int resid, int[] attrs) {
        return obtainStyledAttributes(null, attrs, 0, resid);
    }

    @Override
    public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
            int defStyleRes) {
        return getTheme().obtainStyledAttributes(set, attrs, defStyleAttr, defStyleRes);
    }
}
