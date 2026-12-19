package android.app;

import android.content.ComponentName;
import android.content.ContextThemeWrapper;
import android.content.Intent;
import android.view.LayoutInflater;
import android.view.View;
import android.view.Window;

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
    /** Filled by the native {@code getWindow} path. */
    Window window;
    /** Filled by the native {@code getIntent} path. */
    Intent intent;
    private FragmentManager mFragmentManager;

    static final class NonConfigurationInstances {
        Object activity;
    }

    NonConfigurationInstances mLastNonConfigurationInstances;

    public final Application getApplication() {
        return mApplication;
    }

    public ComponentName getComponentName() {
        return new ComponentName(getPackageName(), getClass().getName());
    }

    public FragmentManager getFragmentManager() {
        if (mFragmentManager == null) {
            mFragmentManager = new FragmentManager();
        }
        return mFragmentManager;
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

    public final CharSequence getTitle() {
        return "";
    }
}
