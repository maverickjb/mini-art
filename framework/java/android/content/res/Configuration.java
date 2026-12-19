package android.content.res;

import android.os.LocaleList;
import java.util.Locale;

/** Device configuration AppCompat reads during day/night and resource updates. */
public class Configuration {
    public static final int UI_MODE_TYPE_NORMAL = 0x01;
    public static final int UI_MODE_NIGHT_NO = 0x10;
    public static final int UI_MODE_NIGHT_YES = 0x20;
    public static final int UI_MODE_NIGHT_MASK = 0x30;
    public static final int ORIENTATION_PORTRAIT = 1;
    public static final int ORIENTATION_LANDSCAPE = 2;
    public static final int SCREENLAYOUT_SIZE_NORMAL = 0x02;

    public float fontScale;
    public int mcc;
    public int mnc;
    public Locale locale;
    public int touchscreen;
    public int keyboard;
    public int keyboardHidden;
    public int navigation;
    public int navigationHidden;
    public int orientation;
    public int screenLayout;
    public int uiMode;
    public int screenWidthDp;
    public int screenHeightDp;
    public int smallestScreenWidthDp;
    public int densityDpi;
    public int colorMode;

    public Configuration() {
        setToDefaults();
    }

    public Configuration(Configuration other) {
        setToDefaults();
        setTo(other);
    }

    public void setToDefaults() {
        fontScale = 1.0f;
        mcc = 0;
        mnc = 0;
        locale = Locale.getDefault();
        touchscreen = 1;
        keyboard = 1;
        keyboardHidden = 1;
        navigation = 1;
        navigationHidden = 1;
        orientation = ORIENTATION_PORTRAIT;
        screenLayout = SCREENLAYOUT_SIZE_NORMAL;
        uiMode = UI_MODE_TYPE_NORMAL | UI_MODE_NIGHT_NO;
        screenWidthDp = 360;
        screenHeightDp = 640;
        smallestScreenWidthDp = 360;
        densityDpi = 160;
        colorMode = 0;
    }

    public void setTo(Configuration other) {
        if (other == null) {
            return;
        }
        fontScale = other.fontScale;
        mcc = other.mcc;
        mnc = other.mnc;
        locale = other.locale;
        touchscreen = other.touchscreen;
        keyboard = other.keyboard;
        keyboardHidden = other.keyboardHidden;
        navigation = other.navigation;
        navigationHidden = other.navigationHidden;
        orientation = other.orientation;
        screenLayout = other.screenLayout;
        uiMode = other.uiMode;
        screenWidthDp = other.screenWidthDp;
        screenHeightDp = other.screenHeightDp;
        smallestScreenWidthDp = other.smallestScreenWidthDp;
        densityDpi = other.densityDpi;
        colorMode = other.colorMode;
    }

    public void updateFrom(Configuration delta) {
        if (delta == null) {
            return;
        }
        if (delta.fontScale > 0f) {
            fontScale = delta.fontScale;
        }
        if (delta.mcc != 0) {
            mcc = delta.mcc;
        }
        if (delta.mnc != 0) {
            mnc = delta.mnc;
        }
        if (delta.locale != null) {
            locale = delta.locale;
        }
        if (delta.uiMode != 0) {
            uiMode = delta.uiMode;
        }
        if (delta.orientation != 0) {
            orientation = delta.orientation;
        }
        if (delta.densityDpi != 0) {
            densityDpi = delta.densityDpi;
        }
    }

    public int diff(Configuration other) {
        int changed = 0;
        if (other == null) {
            return 0;
        }
        if (fontScale != other.fontScale) {
            changed |= 0x40000000;
        }
        if (mcc != other.mcc) {
            changed |= 0x0001;
        }
        if (mnc != other.mnc) {
            changed |= 0x0002;
        }
        if (locale != other.locale && (locale == null || !locale.equals(other.locale))) {
            changed |= 0x0004;
        }
        if (uiMode != other.uiMode) {
            changed |= 0x0200;
        }
        if (orientation != other.orientation) {
            changed |= 0x0080;
        }
        if (densityDpi != other.densityDpi) {
            changed |= 0x1000;
        }
        if (screenLayout != other.screenLayout) {
            changed |= 0x0100;
        }
        return changed;
    }

    public boolean equals(Object other) {
        return other instanceof Configuration && diff((Configuration) other) == 0;
    }

    public LocaleList getLocales() {
        Locale current = locale != null ? locale : Locale.getDefault();
        return new LocaleList(current);
    }

    public void setLocales(LocaleList locales) {
        if (locales != null && !locales.isEmpty()) {
            locale = locales.get(0);
        }
    }

    public void setLocale(Locale loc) {
        locale = loc;
    }
}
