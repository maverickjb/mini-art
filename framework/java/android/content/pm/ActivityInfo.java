package android.content.pm;

import android.os.Bundle;

public class ActivityInfo {
    public static final int CONFIG_UI_MODE = 0x0200;

    public String packageName;
    public String name;
    public int configChanges;
    public ApplicationInfo applicationInfo;
    public Bundle metaData;
    public boolean exported;
    public String parentActivityName;
    public String permission;
}
