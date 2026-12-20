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
 *
 * Factory2 lets AppCompat remap {@code Button} → {@code AppCompatButton}.
 * Dotted class names (including {@code androidx.*}) load from the APK DEX.
 */
public class LayoutInflater {
    private Context mContext;
    private Factory mFactory;
    private Factory2 mFactory2;
    private boolean mFactorySet;

    /**
     * Decoded layout node (not a View). C builds this from binary XML; Java walks it.
     */
    public static final class InflateNode {
        public String name;
        public XmlAttributeSet attrs;
        public InflateNode firstChild;
        public InflateNode next;
    }

    /** AOSP {@code LayoutInflater.Factory} — no parent. */
    public interface Factory {
        View onCreateView(String name, Context context, AttributeSet attrs);
    }

    /** AOSP {@code LayoutInflater.Factory2} — parent-aware (AppCompat). */
    public interface Factory2 extends Factory {
        View onCreateView(View parent, String name, Context context, AttributeSet attrs);
    }

    public LayoutInflater() {
    }

    public LayoutInflater(Context context) {
        mContext = context;
    }

    public static LayoutInflater from(Context context) {
        return new LayoutInflater(context);
    }

    public LayoutInflater cloneInContext(Context newContext) {
        LayoutInflater clone = new LayoutInflater(newContext);
        if (mFactory2 != null) {
            clone.setFactory2(mFactory2);
        } else if (mFactory != null) {
            clone.setFactory(mFactory);
        }
        return clone;
    }

    public View inflate(int resource, ViewGroup root) {
        return inflate(resource, root, root != null);
    }

    public native View inflate(int resource, ViewGroup root, boolean attachToRoot);

    public Context getContext() {
        return mContext;
    }

    public void setFactory(Factory factory) {
        if (mFactorySet) {
            throw new IllegalStateException("A factory has already been set on this LayoutInflater");
        }
        if (factory == null) {
            throw new NullPointerException("Given factory can not be null");
        }
        mFactorySet = true;
        if (factory instanceof Factory2) {
            mFactory2 = (Factory2) factory;
        }
        mFactory = factory;
    }

    public void setFactory2(Factory2 factory) {
        if (mFactorySet) {
            throw new IllegalStateException("A factory has already been set on this LayoutInflater");
        }
        if (factory == null) {
            throw new NullPointerException("Given factory can not be null");
        }
        mFactorySet = true;
        mFactory = factory;
        mFactory2 = factory;
    }

    /**
     * Allow AppCompat / LayoutInflaterCompat to install over an existing factory.
     * Thin stand-in for AOSP private FactoryMerger.
     */
    public void setFactory2Override(Factory2 factory) {
        if (factory == null) {
            throw new NullPointerException("Given factory can not be null");
        }
        mFactorySet = true;
        mFactory = factory;
        mFactory2 = factory;
    }

    public Factory getFactory() {
        return mFactory;
    }

    public Factory2 getFactory2() {
        return mFactory2;
    }

    /**
     * Entry used by the native bridge after C has decoded XML into an {@link InflateNode} tree.
     */
    public View inflateTree(InflateNode root) {
        if (root == null) {
            return null;
        }
        if ("merge".equals(root.name)) {
            ViewGroup mergeRoot = new FrameLayout(mContext);
            mergeRoot.setTag("merge");
            mergeRoot.setLayoutParams(new ViewGroup.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            rInflate(root, mergeRoot);
            return mergeRoot;
        }
        View view = createViewFromTag(null, root.name, root.attrs);
        applyAttributes(view, root.attrs, null);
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
            if ("include".equals(child.name)) {
                inflateInclude(child, parent);
                continue;
            }
            if ("merge".equals(child.name)) {
                rInflate(child, parent);
                continue;
            }
            View view = createViewFromTag(parent, child.name, child.attrs);
            applyAttributes(view, child.attrs, parent);
            rInflate(child, view);
            if (parent instanceof ViewGroup) {
                ((ViewGroup) parent).addView(view);
            }
        }
    }

    private void inflateInclude(InflateNode node, View parent) {
        int layoutId = 0;
        View view;

        if (node.attrs != null) {
            layoutId = node.attrs.getAttributeResourceValue(null, "layout", 0);
            if (layoutId == 0) {
                layoutId = node.attrs.getAttributeIntValue(null, "layout", 0);
            }
        }
        if (layoutId == 0) {
            return;
        }
        view = inflate(layoutId, null);
        applyAttributes(view, node.attrs, parent);
        /*
         * A merged include has no root size of its own. Keep the synthetic
         * parent match-parent so nested match-parent children stay visible.
         */
        if (view != null && "merge".equals(view.getTag())) {
            view.setLayoutParams(new ViewGroup.LayoutParams(
                    ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        }
        if (parent instanceof ViewGroup) {
            ((ViewGroup) parent).addView(view);
        }
    }

    /**
     * Tag → View: Factory2 / Factory first, then stock or class-name inflate.
     */
    public View createViewFromTag(View parent, String name, AttributeSet attrs) {
        View view = null;
        Context ctx = mContext;
        if (mFactory2 != null) {
            view = mFactory2.onCreateView(parent, name, ctx, attrs);
        } else if (mFactory != null) {
            view = mFactory.onCreateView(name, ctx, attrs);
        }
        if (view == null) {
            view = onCreateView(parent, name, attrs);
        }
        if (view == null) {
            view = createView(name, null, attrs);
        }
        return view;
    }

    /** Legacy two-arg entry; prefer parent-aware overload. */
    public View createViewFromTag(String name, AttributeSet attrs) {
        return createViewFromTag(null, name, attrs);
    }

    /**
     * Overridable hook (AOSP PhoneLayoutInflater filters). Default: null → fall through.
     */
    protected View onCreateView(View parent, String name, AttributeSet attrs) {
        return onCreateView(name, attrs);
    }

    protected View onCreateView(String name, AttributeSet attrs) {
        return null;
    }

    /**
     * AOSP-shaped createView: optional prefix + class load for dotted names /
     * {@code androidx.*}. Stock short names use framework constructors.
     */
    public View createView(String name, String prefix, AttributeSet attrs) {
        Context ctx = mContext;
        if (name == null) {
            return new ViewGroup(ctx);
        }
        String full = name;
        if (prefix != null && name.indexOf('.') < 0) {
            full = prefix + name;
        }
        if (full.indexOf('.') >= 0) {
            View loaded = createViewFromClass(full, ctx, attrs);
            if (loaded != null) {
                return loaded;
            }
        }
        return createStockView(simpleName(full), ctx, attrs);
    }

    /**
     * Class name (layout tag) → constructor. Short names and android.widget.* /
     * android.view.* / androidx.* forms are supported.
     */
    public View createView(String name, Context context) {
        Context ctx = context != null ? context : mContext;
        if (name != null && name.indexOf('.') >= 0) {
            View loaded = createViewFromClass(name, ctx, null);
            if (loaded != null) {
                return loaded;
            }
        }
        return createStockView(simpleName(name), ctx, null);
    }

    /**
     * Load {@code className} from the runtime class linker (APK or framework DEX)
     * and invoke {@code (Context, AttributeSet)} or {@code (Context)}.
     */
    public native View createViewFromClass(String className, Context context, AttributeSet attrs);

    private View createStockView(String simple, Context ctx, AttributeSet attrs) {
        if ("Button".equals(simple)) {
            return attrs != null ? new Button(ctx, attrs) : new Button(ctx);
        }
        if ("TextView".equals(simple) || "EditText".equals(simple)) {
            return attrs != null ? new TextView(ctx, attrs) : new TextView(ctx);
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
        applyAttributes(view, attrs, null);
    }

    public void applyAttributes(View view, AttributeSet attrs, View parent) {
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
        if (viewTa.hasValue(R.styleable.View_minWidth)) {
            view.setMinimumWidth(viewTa.getDimensionPixelSize(R.styleable.View_minWidth, 0));
        }
        if (viewTa.hasValue(R.styleable.View_minHeight)) {
            view.setMinimumHeight(viewTa.getDimensionPixelSize(R.styleable.View_minHeight, 0));
        }

        if (view instanceof LinearLayout) {
            LinearLayout linear = (LinearLayout) view;
            if (xmlAttrs != null && xmlAttrs.hasAttribute("orientation")) {
                linear.setOrientation(attrs.getAttributeIntValue(null, "orientation",
                        LinearLayout.VERTICAL));
            }
            if (xmlAttrs != null && xmlAttrs.hasAttribute("gravity")) {
                linear.setGravity(attrs.getAttributeIntValue(null, "gravity", 0));
            }
            if (xmlAttrs != null && xmlAttrs.hasAttribute("weightSum")) {
                linear.setWeightSum(attrs.getAttributeFloatValue(null, "weightSum", -1.0f));
            }
            if (xmlAttrs != null && xmlAttrs.hasAttribute("background")) {
                applyBackgroundAttribute(view, attrs, theme, 0);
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
            int defStyleAttr = (view instanceof Button) ? R.attr.buttonStyle : R.attr.textViewStyle;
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
            if (view.getBackground() != null) {
                /* Constructor already installed the drawable; AppCompat may have tinted it. */
                view.applyBackgroundDrawable();
            } else if (a.hasValue(R.styleable.TextView_background)) {
                android.graphics.drawable.Drawable background =
                        a.getDrawable(R.styleable.TextView_background);
                if (background != null) {
                    view.setBackgroundDrawable(background);
                }
            }
            a.recycle();
        } else if (xmlAttrs != null && xmlAttrs.hasAttribute("background")) {
            applyBackgroundAttribute(view, attrs, theme, 0);
        }

        viewTa.recycle();

        ViewGroup.LayoutParams params;
        if (parent instanceof ViewGroup) {
            params = ((ViewGroup) parent).generateLayoutParams(attrs);
        } else {
            params = rootLayoutParams(view, attrs);
        }
        view.setLayoutParams(params);
    }

    private void applyBackgroundAttribute(View view, AttributeSet attrs, Resources.Theme theme,
            int defStyleAttr) {
        TypedArray styled = theme.obtainStyledAttributes(attrs, new int[] { R.attr.background },
                defStyleAttr, 0);
        android.graphics.drawable.Drawable background = styled.getDrawable(0);
        if (background != null) {
            view.setBackgroundDrawable(background);
        }
        styled.recycle();
    }

    /** Root has no parent group, so it keeps margin params for the platform mirror. */
    private static ViewGroup.LayoutParams rootLayoutParams(View view, AttributeSet attrs) {
        int width = attrs.getAttributeIntValue(null, "layout_width",
                ViewGroup.LayoutParams.WRAP_CONTENT);
        int height = attrs.getAttributeIntValue(null, "layout_height",
                ViewGroup.LayoutParams.WRAP_CONTENT);
        ViewGroup.MarginLayoutParams params = new ViewGroup.MarginLayoutParams(width, height);
        if (view instanceof ViewGroup) {
            ((ViewGroup) view).readMarginLayoutParams(params, attrs);
        }
        return params;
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
