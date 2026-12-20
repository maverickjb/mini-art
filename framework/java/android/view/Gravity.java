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

    public static final int RELATIVE_LAYOUT_DIRECTION = 0x00800000;
    public static final int START = RELATIVE_LAYOUT_DIRECTION | LEFT;
    public static final int END = RELATIVE_LAYOUT_DIRECTION | RIGHT;

    public static final int HORIZONTAL_GRAVITY_MASK = AXIS_SPECIFIED | AXIS_PULL_BEFORE
            | AXIS_PULL_AFTER;
    public static final int VERTICAL_GRAVITY_MASK = (AXIS_SPECIFIED | AXIS_PULL_BEFORE
            | AXIS_PULL_AFTER) << 4;
    public static final int RELATIVE_HORIZONTAL_GRAVITY_MASK = START | END;

    /**
     * Convert START/END into LEFT/RIGHT for the given layout direction.
     * Direction {@code 0} is LTR.
     */
    public static int getAbsoluteGravity(int gravity, int layoutDirection) {
        int result = gravity;
        if ((result & RELATIVE_LAYOUT_DIRECTION) > 0) {
            if ((result & START) == START) {
                result &= ~START;
                if (layoutDirection == 1) {
                    result |= RIGHT;
                } else {
                    result |= LEFT;
                }
            } else if ((result & END) == END) {
                result &= ~END;
                if (layoutDirection == 1) {
                    result |= LEFT;
                } else {
                    result |= RIGHT;
                }
            }
            result &= ~RELATIVE_LAYOUT_DIRECTION;
        }
        return result;
    }

    private Gravity() {
    }
}
