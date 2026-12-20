package android.graphics.drawable;

public class InsetDrawable extends DrawableWrapper {
    public InsetDrawable(Drawable drawable, int inset) {
        super(drawable);
    }

    public InsetDrawable(Drawable drawable, int insetLeft, int insetTop, int insetRight,
            int insetBottom) {
        super(drawable);
    }
}
