package android.text;

/** Input constraint AppCompatButton forwards through setFilters. */
public interface InputFilter {
    CharSequence filter(CharSequence source, int start, int end, Object dest, int dstart, int dend);
}
