package android.graphics.drawable;

public abstract class Drawable {
    public int getMinimumWidth() {
        return 0;
    }

    public int getMinimumHeight() {
        return 0;
    }

    public void setTint(int tintColor) {
    }
}
