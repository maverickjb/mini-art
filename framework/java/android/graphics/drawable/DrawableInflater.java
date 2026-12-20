package android.graphics.drawable;

import android.content.res.Resources;
import android.util.TypedValue;
import android.util.XmlAttributeSet;
import android.view.LayoutInflater;

/**
 * Inflate the drawable XML tags needed for AppCompat button backgrounds:
 * inset, shape, ripple, and selector. C only decodes the binary XML tree.
 */
public final class DrawableInflater {
    private DrawableInflater() {
    }

    /**
     * API 28 {@code btn_default_material}: ripple wrapping an inset rectangle
     * tinted with {@code ?attr/colorButtonNormal} and {@code ?attr/buttonCornerRadius}.
     * Framework drawable XML is not packaged in the APK.
     */
    public static Drawable inflateFramework(int id, Resources resources, Resources.Theme theme) {
        GradientDrawable shape;
        int tint;
        float radius;

        if (id != 0x01080f01) {
            return null;
        }
        shape = new GradientDrawable();
        shape.setShape(GradientDrawable.RECTANGLE);
        shape.setColor(0xffffffff);
        radius = themeDimension(theme, android.R.attr.buttonCornerRadius);
        if (radius > 0.0f) {
            shape.setCornerRadius(radius);
        }
        tint = themeColor(theme, resources, android.R.attr.colorButtonNormal);
        if (tint != 0) {
            shape.setTint(tint);
        }
        return new RippleDrawable(null, new InsetDrawable(shape, 4, 6, 4, 6), null);
    }

    public static Drawable inflate(LayoutInflater.InflateNode node, Resources resources,
            Resources.Theme theme) {
        if (node == null || node.name == null) {
            return null;
        }
        if ("shape".equals(node.name)) {
            return inflateShape(node, resources, theme);
        }
        if ("inset".equals(node.name)) {
            Drawable child = inflate(node.firstChild, resources, theme);
            return new InsetDrawable(child, dimen(node.attrs, "insetLeft", resources, theme),
                    dimen(node.attrs, "insetTop", resources, theme),
                    dimen(node.attrs, "insetRight", resources, theme),
                    dimen(node.attrs, "insetBottom", resources, theme));
        }
        if ("ripple".equals(node.name)) {
            RippleDrawable ripple = new RippleDrawable(null, null, null);
            for (LayoutInflater.InflateNode child = node.firstChild; child != null;
                    child = child.next) {
                ripple.addDrawable(inflateItem(child, resources, theme));
            }
            return ripple;
        }
        if ("selector".equals(node.name)) {
            StateListDrawable selector = new StateListDrawable();
            for (LayoutInflater.InflateNode child = node.firstChild; child != null;
                    child = child.next) {
                selector.addState(new int[0], inflateItem(child, resources, theme));
            }
            return selector;
        }
        if ("item".equals(node.name)) {
            return inflateItem(node, resources, theme);
        }
        return null;
    }

    private static Drawable inflateItem(LayoutInflater.InflateNode node, Resources resources,
            Resources.Theme theme) {
        int id;

        if (node == null) {
            return null;
        }
        if (node.firstChild != null) {
            return inflate(node.firstChild, resources, theme);
        }
        if (!"item".equals(node.name)) {
            return inflate(node, resources, theme);
        }
        id = resourceId(node.attrs, "drawable", theme);
        if (id != 0 && resources != null) {
            return resources.getDrawable(id, theme);
        }
        return null;
    }

    private static GradientDrawable inflateShape(LayoutInflater.InflateNode node, Resources resources,
            Resources.Theme theme) {
        GradientDrawable shape = new GradientDrawable();
        shape.setShape(GradientDrawable.RECTANGLE);
        for (LayoutInflater.InflateNode child = node.firstChild; child != null; child = child.next) {
            if ("solid".equals(child.name)) {
                shape.setColor(color(child.attrs, "color", resources, theme));
            } else if ("corners".equals(child.name)) {
                shape.setCornerRadius(dimension(child.attrs, "radius", resources, theme));
            }
        }
        if (node.attrs != null && node.attrs.hasAttribute("tint")) {
            shape.setTint(color(node.attrs, "tint", resources, theme));
        }
        return shape;
    }

    private static int themeColor(Resources.Theme theme, Resources resources, int attr) {
        TypedValue value = new TypedValue();
        if (theme == null || !theme.resolveAttribute(attr, value, true)) {
            return 0;
        }
        if (resources != null) {
            return resources.resolveColor(value);
        }
        if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            return value.data;
        }
        return 0;
    }

    private static float themeDimension(Resources.Theme theme, int attr) {
        TypedValue value = new TypedValue();
        if (theme == null || !theme.resolveAttribute(attr, value, true)) {
            return 0.0f;
        }
        if (value.type == TypedValue.TYPE_DIMENSION) {
            return TypedValue.complexToDimension(value.data);
        }
        return (float) value.data;
    }

    private static int resourceId(XmlAttributeSet attrs, String name, Resources.Theme theme) {
        int type;
        TypedValue value;

        if (attrs == null || !attrs.hasAttribute(name)) {
            return 0;
        }
        type = attrs.getAttributeType(name);
        if (type == XmlAttributeSet.TYPE_RESOURCE) {
            return attrs.getAttributeResourceValue(null, name, 0);
        }
        if (type == XmlAttributeSet.TYPE_ATTRIBUTE && theme != null) {
            value = new TypedValue();
            if (theme.resolveAttribute(attrs.getAttributeIntValue(null, name, 0), value, false)
                    && value.type == TypedValue.TYPE_REFERENCE) {
                return value.data;
            }
        }
        return attrs.getAttributeResourceValue(null, name, 0);
    }

    private static int color(XmlAttributeSet attrs, String name, Resources resources,
            Resources.Theme theme) {
        TypedValue value = resolve(attrs, name, resources, theme);
        if (value == null) {
            return 0;
        }
        if (resources != null) {
            return resources.resolveColor(value);
        }
        if (value.type >= TypedValue.TYPE_INT_COLOR_ARGB8
                && value.type <= TypedValue.TYPE_INT_COLOR_RGB4) {
            return value.data;
        }
        return 0;
    }

    private static float dimension(XmlAttributeSet attrs, String name, Resources resources,
            Resources.Theme theme) {
        TypedValue value = resolve(attrs, name, resources, theme);
        if (value == null) {
            return 0.0f;
        }
        if (value.type == TypedValue.TYPE_DIMENSION) {
            return TypedValue.complexToDimension(value.data);
        }
        if (value.type == TypedValue.TYPE_REFERENCE && resources != null) {
            return dimensionFromResources(resources, value.data);
        }
        return (float) value.data;
    }

    private static float dimensionFromResources(Resources resources, int id) {
        TypedValue resolved = new TypedValue();
        try {
            resources.getValue(id, resolved, true);
        } catch (RuntimeException ignored) {
            return 0.0f;
        }
        if (resolved.type == TypedValue.TYPE_DIMENSION) {
            return TypedValue.complexToDimension(resolved.data);
        }
        return (float) resolved.data;
    }

    private static int dimen(XmlAttributeSet attrs, String name, Resources resources,
            Resources.Theme theme) {
        return (int) dimension(attrs, name, resources, theme);
    }

    private static TypedValue resolve(XmlAttributeSet attrs, String name, Resources resources,
            Resources.Theme theme) {
        TypedValue value;
        int type;
        if (attrs == null || !attrs.hasAttribute(name)) {
            return null;
        }
        value = new TypedValue();
        type = attrs.getAttributeType(name);
        if (type == XmlAttributeSet.TYPE_ATTRIBUTE && theme != null) {
            if (!theme.resolveAttribute(attrs.getAttributeIntValue(null, name, 0), value, true)) {
                return null;
            }
            return value;
        }
        if (type == XmlAttributeSet.TYPE_RESOURCE && resources != null) {
            try {
                resources.getValue(attrs.getAttributeResourceValue(null, name, 0), value, true);
            } catch (RuntimeException ignored) {
                return null;
            }
            return value;
        }
        if (type == XmlAttributeSet.TYPE_DIMENSION) {
            value.type = TypedValue.TYPE_DIMENSION;
            value.data = attrs.getAttributeDimensionValue(null, name, 0);
            return value;
        }
        value.type = TypedValue.TYPE_INT_COLOR_ARGB8;
        value.data = attrs.getAttributeIntValue(null, name, 0);
        return value;
    }
}
