package android.util;

/**
 * Display metrics for the current 480x800 window. Density is 1, so layout
 * pixels match display pixels.
 */
public class DisplayMetrics {
    public static final int DENSITY_LOW = 120;
    public static final int DENSITY_MEDIUM = 160;
    public static final int DENSITY_TV = 213;
    public static final int DENSITY_HIGH = 240;
    public static final int DENSITY_DEFAULT = DENSITY_MEDIUM;
    public static final int DENSITY_DEVICE_STABLE = DENSITY_DEFAULT;
    public static final int DENSITY_XHIGH = 320;
    public static final int DENSITY_XXHIGH = 480;
    public static final int DENSITY_XXXHIGH = 640;

    public int widthPixels = 480;
    public int heightPixels = 800;
    public float density = 1.0f;
    public int densityDpi = DENSITY_DEFAULT;
    public float scaledDensity = 1.0f;
    public float xdpi = 160.0f;
    public float ydpi = 160.0f;

    public int noncompatWidthPixels = 480;
    public int noncompatHeightPixels = 800;
    public float noncompatDensity = 1.0f;
    public int noncompatDensityDpi = DENSITY_DEFAULT;
    public float noncompatScaledDensity = 1.0f;
    public float noncompatXdpi = 160.0f;
    public float noncompatYdpi = 160.0f;

    public void setTo(DisplayMetrics o) {
        if (this == o) {
            return;
        }
        widthPixels = o.widthPixels;
        heightPixels = o.heightPixels;
        density = o.density;
        densityDpi = o.densityDpi;
        scaledDensity = o.scaledDensity;
        xdpi = o.xdpi;
        ydpi = o.ydpi;
        noncompatWidthPixels = o.noncompatWidthPixels;
        noncompatHeightPixels = o.noncompatHeightPixels;
        noncompatDensity = o.noncompatDensity;
        noncompatDensityDpi = o.noncompatDensityDpi;
        noncompatScaledDensity = o.noncompatScaledDensity;
        noncompatXdpi = o.noncompatXdpi;
        noncompatYdpi = o.noncompatYdpi;
    }

    public void setToDefaults() {
        widthPixels = 480;
        heightPixels = 800;
        density = 1.0f;
        densityDpi = DENSITY_DEFAULT;
        scaledDensity = 1.0f;
        xdpi = 160.0f;
        ydpi = 160.0f;
        noncompatWidthPixels = widthPixels;
        noncompatHeightPixels = heightPixels;
        noncompatDensity = density;
        noncompatDensityDpi = densityDpi;
        noncompatScaledDensity = scaledDensity;
        noncompatXdpi = xdpi;
        noncompatYdpi = ydpi;
    }

    @Override
    public boolean equals(Object o) {
        return o instanceof DisplayMetrics && equals((DisplayMetrics) o);
    }

    public boolean equals(DisplayMetrics other) {
        return other != null
                && widthPixels == other.widthPixels
                && heightPixels == other.heightPixels
                && density == other.density
                && densityDpi == other.densityDpi
                && scaledDensity == other.scaledDensity
                && xdpi == other.xdpi
                && ydpi == other.ydpi;
    }

    @Override
    public int hashCode() {
        return widthPixels * 31 + heightPixels;
    }
}
