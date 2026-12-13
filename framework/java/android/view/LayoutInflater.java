package android.view;

import android.content.Context;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.widget.TextView;

/**
 * LayoutInflater — target is AOSP API 28 Framework ownership.
 *
 * Boundary: docs/inflate-boundary.md
 *   C decodes binary XML; this class (Java) must own tag→class, recurse, attrs.
 *   platform_* only mirrors an already-built View tree.
 *
 * Today: {@link #createView} + {@link #applyParsedAttrs}; C still walks XmlView.
 * Next: {@code AttributeSet}, then {@code createViewFromTag} / {@code rInflate};
 * delete {@link ParsedAttrs} and the C tree walk. Do not add more ParsedAttrs fields.
 */
public class LayoutInflater {
    private Context mContext;

    public LayoutInflater() {
    }

    public LayoutInflater(Context context) {
        mContext = context;
    }

    public Context getContext() {
        return mContext;
    }

    /**
     * DELETE TARGET: bridge bag filled by C from XmlView.
     * Not AttributeSet — freeze schema; new attrs wait for AttributeSet.
     */
    public static final class ParsedAttrs {
        public int id;
        public String text;
        public int paddingLeft;
        public int paddingTop;
        public int paddingRight;
        public int paddingBottom;
        public int gravity;
        public boolean hasGravity;
        public int textColor;
        public boolean hasTextColor;
        public float textSize;
        public boolean hasTextSize;
        public int background;
        public boolean hasBackground;
        public boolean hasOrientation;
        public boolean horizontal;
        public int layoutWidth = ViewGroup.LayoutParams.WRAP_CONTENT;
        public int layoutHeight = ViewGroup.LayoutParams.WRAP_CONTENT;
        public int marginLeft;
        public int marginTop;
        public int marginRight;
        public int marginBottom;
        public float weight;
        public boolean hasWeight;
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
        /* Unknown tag: container fallback (same as former C descriptor_for_element). */
        return new ViewGroup(ctx);
    }

    /**
     * DELETE TARGET with {@link ParsedAttrs}: apply via AttributeSet / View ctors later.
     */
    public void applyParsedAttrs(View view, ParsedAttrs attrs) {
        if (view == null || attrs == null) {
            return;
        }
        if (attrs.id != 0) {
            view.setId(attrs.id);
        }
        view.setPadding(attrs.paddingLeft, attrs.paddingTop, attrs.paddingRight,
                attrs.paddingBottom);
        if (attrs.hasBackground) {
            view.setBackgroundColor(attrs.background);
        }
        if (view instanceof LinearLayout) {
            LinearLayout linear = (LinearLayout) view;
            if (attrs.hasOrientation) {
                linear.setOrientation(
                        attrs.horizontal ? LinearLayout.HORIZONTAL : LinearLayout.VERTICAL);
            }
            if (attrs.hasGravity) {
                linear.setGravity(attrs.gravity);
            }
        } else if (view instanceof TextView) {
            TextView textView = (TextView) view;
            if (attrs.text != null) {
                textView.setText(attrs.text);
            }
            if (attrs.hasTextColor) {
                textView.setTextColor(attrs.textColor);
            }
            if (attrs.hasTextSize) {
                textView.setTextSize(attrs.textSize);
            }
            if (attrs.hasGravity) {
                textView.setGravity(attrs.gravity);
            }
        }
        ViewGroup.MarginLayoutParams params;
        if (attrs.hasWeight) {
            LinearLayout.LayoutParams linearParams =
                    new LinearLayout.LayoutParams(attrs.layoutWidth, attrs.layoutHeight,
                            attrs.weight);
            params = linearParams;
        } else {
            params = new ViewGroup.MarginLayoutParams(attrs.layoutWidth, attrs.layoutHeight);
        }
        params.setMargins(attrs.marginLeft, attrs.marginTop, attrs.marginRight,
                attrs.marginBottom);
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
