package android.app;

import android.content.ContextThemeWrapper;
import android.view.LayoutInflater;
import android.view.View;

/**
 * Android 9 Activity methods used by the running APK. The rest of the class stays
 * out of this dex so the existing Activity natives still run.
 */
public class Activity extends ContextThemeWrapper {
    private Application mApplication;
    /** Content root from {@code setContentView}; used by {@link #findViewById}. */
    View mContentView;
    /** Cached inflater; Factory2 must stick across {@code setContentView}. */
    LayoutInflater layoutInflater;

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

    public View findViewById(int id) {
        if (mContentView != null) {
            return mContentView.findViewById(id);
        }
        return null;
    }
}
