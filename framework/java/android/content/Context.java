package android.content;

import android.content.pm.PackageManager;
import android.content.res.Resources;
import android.content.res.TypedArray;
import android.util.AttributeSet;

/** Framework hierarchy class for mini-art. */
public class Context {
    private static final PackageManager sPackageManager = new PackageManager();
    Resources resources;
    Resources.Theme theme;
    int themeId;

    public Resources getResources() {
        return Resources.getSystem();
    }

    public PackageManager getPackageManager() {
        return sPackageManager;
    }

    public native String getPackageName();

    public Resources.Theme getTheme() {
        return getResources().getTheme();
    }

    public android.graphics.drawable.Drawable getDrawable(int id) {
        return getResources().getDrawable(id, getTheme());
    }

    /** Restricted profiles cannot load custom fonts. mini-art is unrestricted. */
    public boolean isRestricted() {
        return false;
    }

    public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs) {
        return obtainStyledAttributes(set, attrs, 0, 0);
    }

    public TypedArray obtainStyledAttributes(int[] attrs) {
        return obtainStyledAttributes(null, attrs, 0, 0);
    }

    public TypedArray obtainStyledAttributes(int resid, int[] attrs) {
        return obtainStyledAttributes(null, attrs, 0, resid);
    }

    public TypedArray obtainStyledAttributes(AttributeSet set, int[] attrs, int defStyleAttr,
            int defStyleRes) {
        return getTheme().obtainStyledAttributes(set, attrs, defStyleAttr, defStyleRes);
    }
}
