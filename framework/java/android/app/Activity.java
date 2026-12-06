package android.app;

import android.content.ContextThemeWrapper;

/**
 * Android 9 Activity methods used by the running APK. The rest of the class stays
 * out of this dex so the existing Activity natives still run.
 */
public class Activity extends ContextThemeWrapper {
    private Application mApplication;

    static final class NonConfigurationInstances {
        Object activity;
    }

    NonConfigurationInstances mLastNonConfigurationInstances;

    public final Application getApplication() {
        return mApplication;
    }

    public Object getLastNonConfigurationInstance() {
        return mLastNonConfigurationInstances != null
                ? mLastNonConfigurationInstances.activity : null;
    }
}
