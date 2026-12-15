package android.content;

import android.content.res.Resources;

/** Framework hierarchy class for mini-art. */
public class ContextThemeWrapper extends ContextWrapper {
    private Resources.Theme mTheme;
    private int mThemeResource;

    public ContextThemeWrapper() {
        super(null);
    }

    public ContextThemeWrapper(Context base) {
        super(base);
    }

    public ContextThemeWrapper(Context base, int themeResId) {
        super(base);
        mThemeResource = themeResId;
    }

    @Override
    public Resources.Theme getTheme() {
        if (mTheme == null) {
            mTheme = getResources().newTheme();
            if (mThemeResource != 0) {
                mTheme.applyStyle(mThemeResource, true);
            }
        }
        return mTheme;
    }

    public void setTheme(int resid) {
        if (mThemeResource != resid) {
            mThemeResource = resid;
            mTheme = null;
        }
    }
}
