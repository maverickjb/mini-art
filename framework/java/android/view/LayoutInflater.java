package android.view;

import android.R;
import android.content.Context;
import android.content.res.Resources;
import android.content.res.TypedArray;
import android.util.AttributeSet;
import android.util.XmlAttributeSet;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.TextView;

/**
 * LayoutInflater — AOSP-shaped ownership: Java builds the View tree.
 *
 * Boundary: docs/inflate-boundary.md
 *   C decodes binary XML into {@link InflateNode} + {@link AttributeSet};
 *   this class owns {@link #createViewFromTag}, {@link #rInflate}, attr apply.
 *   platform_* only mirrors an already-built View tree.
 */
public class LayoutInflater {
    private Context mContext;

    /**
     * Decoded layout node (not a View). C builds this from binary XML; Java walks it.
     */
    public static final class InflateNode {
        public String name;
        public XmlAttributeSet attrs;
        public InflateNode firstChild;
        public InflateNode next;
    }

    public LayoutInflater() {
    }

    public LayoutInflater(Context context) {
        mContext = context;
    }

    public Context getContext() {
        return mContext;
    }

    /**
     * Entry used by the native bridge after C has decoded XML into an {@link InflateNode} tree.
     */
    public View inflateTree(InflateNode root) {
        if (root == null) {
            return null;
        }
        View view = createViewFromTag(root.name, root.attrs);
        applyAttributes(view, root.attrs);
        rInflate(root, view);
        return view;
    }

    /**
     * Recurse children under {@code parent} — AOSP {@code rInflate} role.
     */
    public void rInflate(InflateNode node, View parent) {
        if (node == null || parent == null) {
            return;
        }
        for (InflateNode child = node.firstChild; child != null; child = child.next) {
            View view = createViewFromTag(child.name, child.attrs);
            applyAttributes(view, child.attrs);
            rInflate(child, view);
            if (parent instanceof ViewGroup) {
                ((ViewGroup) parent).addView(view);
            }
        }
    }

    /**
     * Tag → View instance (AOSP {@code createViewFromTag} shape; Factory2 later).
     */
    public View createViewFromTag(String name, AttributeSet attrs) {
        return createView(name, mContext);
    }

    /**
     * Class name (layout tag) → constructor. Short names and android.widget.* /
     * android.view.* forms are supported.
     */
    public View createView(String name, Context context) {
        Context ctx = context != null ? context : mContext;
        String simple = simpleName(name);
        if ("Button".equals(simple)) {
            return new Button(ctx);
        }
        if ("TextView".equals(simple) || "EditText".equals(simple)) {
            return new TextView(ctx);
        }
        if ("LinearLayout".equals(simple)) {
            return new LinearLayout(ctx);
        }
        if ("FrameLayout".equals(simple)) {
            return new FrameLayout(ctx);
        }
        if ("RelativeLayout".equals(simple)) {
            return new RelativeLayout(ctx);
        }
        if ("SurfaceView".equals(simple)) {
            return new SurfaceView(ctx);
        }
        if ("View".equals(simple)) {
            return new View(ctx);
        }
        if ("ViewGroup".equals(simple) || "ImageView".equals(simple)) {
            return new ViewGroup(ctx);
        }
        return new ViewGroup(ctx);
    }

    /**
     * Apply decoded attrs through View / LayoutParams setters (not a frozen field bag).
     */
    public void applyAttributes(View view, AttributeSet attrs) {
        if (view == null || attrs == null) {
            return;
        }
        XmlAttributeSet xmlAttrs = attrs instanceof XmlAttributeSet ? (XmlAttributeSet) attrs : null;

        int id = attrs.getAttributeResourceValue(null, "id", 0);
        if (id == 0) {
            id = attrs.getAttributeIntValue(null, "id", 0);
        }
        if (id != 0) {
            view.setId(id);
        }

        Resources.Theme theme = mContext != null ? mContext.getTheme()
                : Resources.getSystem().getTheme();
        /*
         * Padding / margins: TypedArray owns @dimen and complex dimension coerce.
         * C only stores TYPE_RESOURCE / TYPE_DIMENSION on AttributeSet.
         */
        TypedArray viewTa = theme.obtainStyledAttributes(attrs, R.styleable.View, 0, 0);
        int padL = viewTa.getDimensionPixelSize(R.styleable.View_paddingLeft, 0);
        int padT = viewTa.getDimensionPixelSize(R.styleable.View_paddingTop, 0);
        int padR = viewTa.getDimensionPixelSize(R.styleable.View_paddingRight, 0);
        int padB = viewTa.getDimensionPixelSize(R.styleable.View_paddingBottom, 0);
        if (viewTa.hasValue(R.styleable.View_padding)) {
            int pad = viewTa.getDimensionPixelSize(R.styleable.View_padding, 0);
            padL = padT = padR = padB = pad;
        }
        view.setPadding(padL, padT, padR, padB);

        if (view instanceof LinearLayout) {
            LinearLayout linear = (LinearLayout) view;
            if (xmlAttrs != null && xmlAttrs.hasAttribute("orientation")) {
                linear.setOrientation(attrs.getAttributeIntValue(null, "orientation",
                        LinearLayout.VERTICAL));
            }
            if (xmlAttrs != null && xmlAttrs.hasAttribute("gravity")) {
                linear.setGravity(attrs.getAttributeIntValue(null, "gravity", 0));
            }
            if (xmlAttrs != null && xmlAttrs.hasAttribute("background")) {
                view.setBackgroundColor(attrs.getAttributeIntValue(null, "background", 0));
            }
        } else if (view instanceof TextView) {
            TextView textView = (TextView) view;
            String text = attrs.getAttributeValue(null, "text");
            if (text != null) {
                textView.setText(text);
            }
            /*
             * Theme / TypedArray: AttributeSet (+ merged style=) only — no invented
             * buttonStyle colors. textSize may be @dimen / complex dimension.
             */
            int defStyleAttr = (view instanceof Button) ? R.attr.buttonStyle : 0;
            TypedArray a = theme.obtainStyledAttributes(attrs, R.styleable.TextView, defStyleAttr,
                    0);
            if (a.hasValue(R.styleable.TextView_textColor)) {
                textView.setTextColor(a.getColor(R.styleable.TextView_textColor, 0));
            }
            if (a.hasValue(R.styleable.TextView_textSize)) {
                textView.setTextSize(a.getDimension(R.styleable.TextView_textSize, 28.0f));
            }
            if (a.hasValue(R.styleable.TextView_gravity)) {
                textView.setGravity(a.getInt(R.styleable.TextView_gravity, 0));
            }
            if (a.hasValue(R.styleable.TextView_textAllCaps)) {
                textView.setAllCaps(a.getBoolean(R.styleable.TextView_textAllCaps, false));
            }
            if (a.hasValue(R.styleable.TextView_background)) {
                view.setBackgroundColor(a.getColor(R.styleable.TextView_background, 0));
            }
            a.recycle();
        } else if (xmlAttrs != null && xmlAttrs.hasAttribute("background")) {
            view.setBackgroundColor(attrs.getAttributeIntValue(null, "background", 0));
        }

        int width = attrs.getAttributeIntValue(null, "layout_width",
                ViewGroup.LayoutParams.WRAP_CONTENT);
        int height = attrs.getAttributeIntValue(null, "layout_height",
                ViewGroup.LayoutParams.WRAP_CONTENT);
        int marginL = 0;
        int marginT = 0;
        int marginR = 0;
        int marginB = 0;
        if (viewTa.hasValue(R.styleable.View_layout_margin)) {
            int m = viewTa.getDimensionPixelSize(R.styleable.View_layout_margin, 0);
            marginL = marginT = marginR = marginB = m;
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginLeft)) {
            marginL = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginLeft, marginL);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginTop)) {
            marginT = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginTop, marginT);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginRight)) {
            marginR = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginRight, marginR);
        }
        if (viewTa.hasValue(R.styleable.View_layout_marginBottom)) {
            marginB = viewTa.getDimensionPixelSize(R.styleable.View_layout_marginBottom, marginB);
        }
        viewTa.recycle();

        ViewGroup.MarginLayoutParams params;
        if (xmlAttrs != null && xmlAttrs.hasAttribute("layout_weight")) {
            float weight = attrs.getAttributeFloatValue(null, "layout_weight", 0.0f);
            params = new LinearLayout.LayoutParams(width, height, weight);
        } else {
            params = new ViewGroup.MarginLayoutParams(width, height);
        }
        params.setMargins(marginL, marginT, marginR, marginB);
        if (xmlAttrs != null && xmlAttrs.hasAttribute("layout_gravity")) {
            params.gravity = attrs.getAttributeIntValue(null, "layout_gravity", -1);
        }
        view.setLayoutParams(params);
    }

    private static String simpleName(String name) {
        if (name == null || name.length() == 0) {
            return "";
        }
        int slash = name.lastIndexOf('/');
        int dot = name.lastIndexOf('.');
        int cut = slash > dot ? slash : dot;
        if (cut >= 0 && cut + 1 < name.length()) {
            return name.substring(cut + 1);
        }
        return name;
    }
}
