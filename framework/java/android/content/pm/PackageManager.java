package android.content.pm;

import android.content.ComponentName;

/** Minimal PackageManager for AppCompat manifest queries. */
public class PackageManager {
    public static final int GET_ACTIVITIES = 0x00000001;
    public static final int GET_META_DATA = 0x00000080;
    public static final int MATCH_DEFAULT_ONLY = 0x00010000;

    public ActivityInfo getActivityInfo(ComponentName component, int flags) {
        ActivityInfo info = new ActivityInfo();
        info.packageName = component != null ? component.getPackageName() : "";
        info.name = component != null ? component.getClassName() : "";
        info.configChanges = 0;
        info.applicationInfo = getApplicationInfo(info.packageName, flags);
        return info;
    }

    public ApplicationInfo getApplicationInfo(String packageName, int flags) {
        ApplicationInfo info = new ApplicationInfo();
        info.packageName = packageName;
        info.targetSdkVersion = 28;
        return info;
    }

    public boolean hasSystemFeature(String name) {
        return false;
    }

    public static class NameNotFoundException extends Exception {
        public NameNotFoundException() {
        }

        public NameNotFoundException(String name) {
            super(name);
        }
    }
}
