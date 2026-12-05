package android.app;

import android.content.ContextThemeWrapper;

/**
 * Android 9 {@code Activity.getApplication}. The rest of the class stays out of this
 * dex so the existing Activity natives still run.
 */
public class Activity extends ContextThemeWrapper {
    private Application mApplication;

    public final Application getApplication() {
        return mApplication;
    }
}
