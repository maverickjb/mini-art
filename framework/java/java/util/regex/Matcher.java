package java.util.regex;

/** Matcher over a compiled {@link Pattern}. */
public final class Matcher {
    private Pattern pattern;
    private String text;
    private int searchFrom;
    private int matchStart = -1;
    private int matchEnd = -1;
    private boolean matched;

    Matcher(Pattern pattern, CharSequence text) {
        reset(pattern, text);
    }

    private void reset(Pattern pattern, CharSequence text) {
        this.pattern = pattern;
        this.text = text != null ? text.toString() : "";
        this.searchFrom = 0;
        this.matchStart = -1;
        this.matchEnd = -1;
        this.matched = false;
    }

    public Matcher reset() {
        searchFrom = 0;
        matchStart = -1;
        matchEnd = -1;
        matched = false;
        return this;
    }

    public Matcher reset(CharSequence input) {
        reset(pattern, input);
        return this;
    }

    public Pattern pattern() {
        return pattern;
    }

    public boolean matches() {
        reset();
        int end = pattern.matchAt(text, 0);
        if (end == text.length()) {
            matchStart = 0;
            matchEnd = end;
            matched = true;
            searchFrom = end > 0 ? end : 1;
            return true;
        }
        return false;
    }

    public boolean find() {
        return find(searchFrom);
    }

    public boolean find(int start) {
        if (start < 0 || start > text.length()) {
            throw new IndexOutOfBoundsException("start " + start);
        }
        for (int i = start; i <= text.length(); i++) {
            int end = pattern.matchAt(text, i);
            if (end >= 0) {
                matchStart = i;
                matchEnd = end;
                matched = true;
                searchFrom = end > i ? end : i + 1;
                return true;
            }
        }
        matched = false;
        matchStart = -1;
        matchEnd = -1;
        searchFrom = text.length() + 1;
        return false;
    }

    public String group() {
        if (!matched) {
            throw new IllegalStateException("No match found");
        }
        return text.substring(matchStart, matchEnd);
    }

    public String group(int group) {
        if (group != 0) {
            throw new IndexOutOfBoundsException("No group " + group);
        }
        return group();
    }

    public int start() {
        if (!matched) {
            throw new IllegalStateException("No match found");
        }
        return matchStart;
    }

    public int end() {
        if (!matched) {
            throw new IllegalStateException("No match found");
        }
        return matchEnd;
    }

    public int start(int group) {
        if (group != 0) {
            throw new IndexOutOfBoundsException("No group " + group);
        }
        return start();
    }

    public int end(int group) {
        if (group != 0) {
            throw new IndexOutOfBoundsException("No group " + group);
        }
        return end();
    }

    public String replaceFirst(String replacement) {
        reset();
        if (!find()) {
            return text;
        }
        return text.substring(0, matchStart) + replacement + text.substring(matchEnd);
    }

    public String replaceAll(String replacement) {
        StringBuilder out = new StringBuilder();
        int copied = 0;
        reset();
        while (find()) {
            out.append(text.substring(copied, matchStart));
            out.append(replacement);
            copied = matchEnd;
            if (matchEnd == matchStart) {
                if (copied < text.length()) {
                    out.append(text.charAt(copied));
                    copied++;
                    searchFrom = copied;
                } else {
                    break;
                }
            }
        }
        out.append(text.substring(copied));
        return out.toString();
    }

    public boolean lookingAt() {
        reset();
        int end = pattern.matchAt(text, 0);
        if (end >= 0) {
            matchStart = 0;
            matchEnd = end;
            matched = true;
            searchFrom = end > 0 ? end : 1;
            return true;
        }
        return false;
    }
}
