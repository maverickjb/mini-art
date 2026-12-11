package android.view;

/** Axis gravity bits used by View, LinearLayout, and Toast. */
public final class Gravity {
    public static final int NO_GRAVITY = 0x0000;
    public static final int AXIS_SPECIFIED = 0x0001;
    public static final int AXIS_PULL_BEFORE = 0x0002;
    public static final int AXIS_PULL_AFTER = 0x0004;

    public static final int LEFT = 0x0003;
    public static final int RIGHT = 0x0005;
    public static final int CENTER_HORIZONTAL = 0x0001;
    public static final int FILL_HORIZONTAL = 0x0007;

    public static final int TOP = 0x0030;
    public static final int BOTTOM = 0x0050;
    public static final int CENTER_VERTICAL = 0x0010;
    public static final int FILL_VERTICAL = 0x0070;

    public static final int CENTER = CENTER_VERTICAL | CENTER_HORIZONTAL;

    private Gravity() {
    }
}
