package java.util.regex;

/**
 * Self-contained regular expression support for String.split/matches/replace.
 * The AOSP String methods call this class; the host JDK Pattern is not on the
 * runtime classpath.
 */
public final class Pattern {
    public static final int UNIX_LINES = 0x01;
    public static final int CASE_INSENSITIVE = 0x02;
    public static final int COMMENTS = 0x04;
    public static final int MULTILINE = 0x08;
    public static final int LITERAL = 0x10;
    public static final int DOTALL = 0x20;
    public static final int UNICODE_CASE = 0x40;
    public static final int CANON_EQ = 0x80;
    public static final int UNICODE_CHARACTER_CLASS = 0x100;

    private final String pattern;
    private final int flags;
    private final Node root;

    private Pattern(String pattern, int flags, Node root) {
        this.pattern = pattern;
        this.flags = flags;
        this.root = root;
    }

    public static Pattern compile(String regex) {
        return compile(regex, 0);
    }

    public static Pattern compile(String regex, int flags) {
        if (regex == null) {
            throw new NullPointerException("regex");
        }
        Parser parser = new Parser(regex, flags);
        Node root = parser.parse();
        return new Pattern(regex, flags, root);
    }

    public static boolean matches(String regex, CharSequence input) {
        return compile(regex).matcher(input).matches();
    }

    public static String quote(String s) {
        if (s == null) {
            throw new NullPointerException("s");
        }
        StringBuilder out = new StringBuilder("\\Q");
        int start = 0;
        while (true) {
            int end = s.indexOf("\\E", start);
            if (end < 0) {
                out.append(s.substring(start));
                break;
            }
            out.append(s.substring(start, end));
            out.append("\\E\\\\E\\Q");
            start = end + 2;
        }
        out.append("\\E");
        return out.toString();
    }

    /** Returning null keeps String.split on the compile/split path. */
    public static String[] fastSplit(String regex, String input, int limit) {
        return null;
    }

    public String pattern() {
        return pattern;
    }

    public int flags() {
        return flags;
    }

    public Matcher matcher(CharSequence input) {
        return new Matcher(this, input);
    }

    public String[] split(CharSequence input) {
        return split(input, 0);
    }

    public String[] split(CharSequence input, int limit) {
        String text = input.toString();
        int index = 0;
        boolean matchLimited = limit > 0;
        String[] collected = new String[4];
        int count = 0;
        Matcher matcher = matcher(text);
        while (!matchLimited || count < limit - 1) {
            if (!matcher.find()) {
                break;
            }
            if (index == 0 && index == matcher.start() && matcher.start() == matcher.end()) {
                continue;
            }
            collected = grow(collected, count + 1);
            collected[count++] = text.substring(index, matcher.start());
            index = matcher.end();
        }
        if (index == 0) {
            return new String[] { text };
        }
        if (!matchLimited || count < limit) {
            collected = grow(collected, count + 1);
            collected[count++] = text.substring(index);
        }
        int resultSize = count;
        if (limit == 0) {
            while (resultSize > 0 && collected[resultSize - 1].length() == 0) {
                resultSize--;
            }
        }
        String[] result = new String[resultSize];
        for (int i = 0; i < resultSize; i++) {
            result[i] = collected[i];
        }
        return result;
    }

    public String[] split(CharSequence input, int limit, boolean withDelimiters) {
        return split(input, limit);
    }

    int matchAt(String text, int start) {
        MatchState state = new MatchState(text, (flags & CASE_INSENSITIVE) != 0,
                (flags & DOTALL) != 0, (flags & MULTILINE) != 0);
        return root.match(state, start, start + 1) ? state.bestEnd : -1;
    }

    private static String[] grow(String[] values, int needed) {
        if (needed <= values.length) {
            return values;
        }
        String[] bigger = new String[values.length * 2];
        for (int i = 0; i < values.length; i++) {
            bigger[i] = values[i];
        }
        return bigger;
    }

    public String toString() {
        return pattern;
    }

    private static final class MatchState {
        final String text;
        final boolean ignoreCase;
        final boolean dotAll;
        final boolean multiline;
        int bestEnd = -1;

        MatchState(String text, boolean ignoreCase, boolean dotAll, boolean multiline) {
            this.text = text;
            this.ignoreCase = ignoreCase;
            this.dotAll = dotAll;
            this.multiline = multiline;
        }

        boolean same(char a, char b) {
            if (a == b) {
                return true;
            }
            if (!ignoreCase) {
                return false;
            }
            return Character.toLowerCase(a) == Character.toLowerCase(b)
                    || Character.toUpperCase(a) == Character.toUpperCase(b);
        }
    }

    private interface Node {
        boolean match(MatchState state, int pos, int nextMin);
    }

    private static final class Seq implements Node {
        final Node left;
        final Node right;

        Seq(Node left, Node right) {
            this.left = left;
            this.right = right;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            return left.match(state, pos, nextMin) && continueRight(state, nextMin);
        }

        private boolean continueRight(final MatchState state, final int nextMin) {
            // left.match records progress only for atoms; sequences re-enter via Continuation nodes.
            return right.match(state, state.bestEnd, nextMin);
        }
    }

    /**
     * Continuation-free matcher: each node tries to consume and then invoke the rest.
     * Simpler approach used below: compile to a list of instructions and interpret.
     */
    private static final class Empty implements Node {
        public boolean match(MatchState state, int pos, int nextMin) {
            state.bestEnd = pos;
            return pos >= nextMin - 1;
        }
    }

    private abstract static class Atom implements Node {
        abstract boolean accepts(MatchState state, int pos);

        public boolean match(MatchState state, int pos, int nextMin) {
            if (pos < state.text.length() && accepts(state, pos)) {
                state.bestEnd = pos + 1;
                return true;
            }
            return false;
        }
    }

    private static final class Literal extends Atom {
        final char ch;

        Literal(char ch) {
            this.ch = ch;
        }

        boolean accepts(MatchState state, int pos) {
            return state.same(state.text.charAt(pos), ch);
        }
    }

    private static final class Any implements Node {
        public boolean match(MatchState state, int pos, int nextMin) {
            if (pos >= state.text.length()) {
                return false;
            }
            char ch = state.text.charAt(pos);
            if (!state.dotAll && (ch == '\n' || ch == '\r')) {
                return false;
            }
            state.bestEnd = pos + 1;
            return true;
        }
    }

    private static final class CharClass implements Node {
        final boolean[] bits = new boolean[128];
        final boolean negate;
        final boolean[] extra;
        final char[] extraChars;

        CharClass(boolean negate, boolean[] bits, char[] extraChars) {
            this.negate = negate;
            for (int i = 0; i < 128; i++) {
                this.bits[i] = bits[i];
            }
            this.extraChars = extraChars;
            this.extra = null;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            if (pos >= state.text.length()) {
                return false;
            }
            char ch = state.text.charAt(pos);
            boolean hit = contains(ch);
            if (state.ignoreCase) {
                hit = hit || contains(Character.toLowerCase(ch)) || contains(Character.toUpperCase(ch));
            }
            if (hit == negate) {
                return false;
            }
            state.bestEnd = pos + 1;
            return true;
        }

        private boolean contains(char ch) {
            if (ch < 128 && bits[ch]) {
                return true;
            }
            if (extraChars != null) {
                for (int i = 0; i < extraChars.length; i++) {
                    if (extraChars[i] == ch) {
                        return true;
                    }
                }
            }
            return false;
        }
    }

    private static final class Start implements Node {
        public boolean match(MatchState state, int pos, int nextMin) {
            if (pos == 0 || (state.multiline && pos > 0 && state.text.charAt(pos - 1) == '\n')) {
                state.bestEnd = pos;
                return true;
            }
            return false;
        }
    }

    private static final class End implements Node {
        public boolean match(MatchState state, int pos, int nextMin) {
            if (pos == state.text.length()
                    || (state.multiline && pos < state.text.length() && state.text.charAt(pos) == '\n')) {
                state.bestEnd = pos;
                return true;
            }
            return false;
        }
    }

    private static final class Alt implements Node {
        final Node left;
        final Node right;

        Alt(Node left, Node right) {
            this.left = left;
            this.right = right;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            int saved = state.bestEnd;
            if (left.match(state, pos, nextMin)) {
                return true;
            }
            state.bestEnd = saved;
            return right.match(state, pos, nextMin);
        }
    }

    private static final class Repeat implements Node {
        final Node atom;
        final int min;
        final int max;
        final boolean greedy;

        Repeat(Node atom, int min, int max, boolean greedy) {
            this.atom = atom;
            this.min = min;
            this.max = max;
            this.greedy = greedy;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            int[] ends = new int[state.text.length() + 2];
            int count = 0;
            int cursor = pos;
            ends[count++] = cursor;
            while (count - 1 < max) {
                int before = state.bestEnd;
                if (!atom.match(state, cursor, nextMin)) {
                    state.bestEnd = before;
                    break;
                }
                int next = state.bestEnd;
                if (next <= cursor) {
                    break;
                }
                cursor = next;
                ends[count++] = cursor;
            }
            if (count - 1 < min) {
                return false;
            }
            if (greedy) {
                state.bestEnd = ends[count - 1];
                return count - 1 >= min;
            }
            state.bestEnd = ends[min];
            return true;
        }
    }

    private static final class Group implements Node {
        final Node inner;

        Group(Node inner) {
            this.inner = inner;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            return inner.match(state, pos, nextMin);
        }
    }

    /**
     * Sequence matching used by the interpreter: left consumes, then right continues
     * from the end left produced. Repeat and Alt restore bestEnd on failure.
     */
    private static final class Concat implements Node {
        final Node[] parts;

        Concat(Node[] parts) {
            this.parts = parts;
        }

        public boolean match(MatchState state, int pos, int nextMin) {
            return matchFrom(state, 0, pos, nextMin);
        }

        private boolean matchFrom(MatchState state, int index, int pos, int nextMin) {
            if (index == parts.length) {
                state.bestEnd = pos;
                return true;
            }
            Node part = parts[index];
            if (part instanceof Repeat) {
                return matchRepeat(state, (Repeat) part, index, pos, nextMin);
            }
            if (part instanceof Alt) {
                int saved = state.bestEnd;
                if (part.match(state, pos, nextMin) && matchFrom(state, index + 1, state.bestEnd, nextMin)) {
                    return true;
                }
                state.bestEnd = saved;
                Alt alt = (Alt) part;
                // Alt.match already tried both sides independently; retry the right branch
                // against the remainder by matching each side explicitly.
                if (alt.left.match(state, pos, nextMin) && matchFrom(state, index + 1, state.bestEnd, nextMin)) {
                    return true;
                }
                state.bestEnd = saved;
                return alt.right.match(state, pos, nextMin)
                        && matchFrom(state, index + 1, state.bestEnd, nextMin);
            }
            if (!part.match(state, pos, nextMin)) {
                return false;
            }
            return matchFrom(state, index + 1, state.bestEnd, nextMin);
        }

        private boolean matchRepeat(MatchState state, Repeat repeat, int index, int pos, int nextMin) {
            int[] ends = new int[state.text.length() + 2];
            int count = 0;
            int cursor = pos;
            ends[count++] = cursor;
            while (count - 1 < repeat.max) {
                int saved = state.bestEnd;
                if (!repeat.atom.match(state, cursor, nextMin) || state.bestEnd <= cursor) {
                    state.bestEnd = saved;
                    break;
                }
                cursor = state.bestEnd;
                ends[count++] = cursor;
            }
            if (count - 1 < repeat.min) {
                return false;
            }
            if (repeat.greedy) {
                for (int n = count - 1; n >= repeat.min; n--) {
                    if (matchFrom(state, index + 1, ends[n], nextMin)) {
                        return true;
                    }
                }
                return false;
            }
            for (int n = repeat.min; n < count; n++) {
                if (matchFrom(state, index + 1, ends[n], nextMin)) {
                    return true;
                }
            }
            return false;
        }
    }

    private static final class Parser {
        final String regex;
        final int flags;
        int pos;

        Parser(String regex, int flags) {
            this.regex = regex;
            this.flags = flags;
        }

        Node parse() {
            if ((flags & LITERAL) != 0) {
                Node[] parts = new Node[regex.length()];
                for (int i = 0; i < regex.length(); i++) {
                    parts[i] = new Literal(regex.charAt(i));
                }
                return new Concat(parts);
            }
            Node node = parseAlt();
            if (pos != regex.length()) {
                throw error("Unexpected '" + regex.charAt(pos) + "'");
            }
            return node;
        }

        Node parseAlt() {
            Node left = parseConcat();
            while (pos < regex.length() && regex.charAt(pos) == '|') {
                pos++;
                left = new Alt(left, parseConcat());
            }
            return left;
        }

        Node parseConcat() {
            Node[] parts = new Node[4];
            int count = 0;
            while (pos < regex.length()) {
                char ch = regex.charAt(pos);
                if (ch == '|' || ch == ')') {
                    break;
                }
                parts = growNodes(parts, count + 1);
                parts[count++] = parseQuantified();
            }
            if (count == 0) {
                return new Concat(new Node[0]);
            }
            Node[] exact = new Node[count];
            for (int i = 0; i < count; i++) {
                exact[i] = parts[i];
            }
            return new Concat(exact);
        }

        Node parseQuantified() {
            Node atom = parseAtom();
            if (pos >= regex.length()) {
                return atom;
            }
            char ch = regex.charAt(pos);
            int min;
            int max;
            if (ch == '*') {
                min = 0;
                max = Integer.MAX_VALUE;
                pos++;
            } else if (ch == '+') {
                min = 1;
                max = Integer.MAX_VALUE;
                pos++;
            } else if (ch == '?') {
                min = 0;
                max = 1;
                pos++;
            } else if (ch == '{') {
                int saved = pos;
                pos++;
                int start = pos;
                while (pos < regex.length() && regex.charAt(pos) >= '0' && regex.charAt(pos) <= '9') {
                    pos++;
                }
                if (pos == start) {
                    pos = saved;
                    return atom;
                }
                min = parseInt(regex, start, pos);
                max = min;
                if (pos < regex.length() && regex.charAt(pos) == ',') {
                    pos++;
                    int maxStart = pos;
                    while (pos < regex.length() && regex.charAt(pos) >= '0' && regex.charAt(pos) <= '9') {
                        pos++;
                    }
                    max = pos == maxStart ? Integer.MAX_VALUE : parseInt(regex, maxStart, pos);
                }
                if (pos >= regex.length() || regex.charAt(pos) != '}') {
                    throw error("Unclosed counted quantifier");
                }
                pos++;
            } else {
                return atom;
            }
            boolean greedy = true;
            if (pos < regex.length() && regex.charAt(pos) == '?') {
                greedy = false;
                pos++;
            } else if (pos < regex.length() && regex.charAt(pos) == '+') {
                pos++;
            }
            return new Repeat(atom, min, max, greedy);
        }

        Node parseAtom() {
            if (pos >= regex.length()) {
                throw error("Unexpected end of pattern");
            }
            char ch = regex.charAt(pos++);
            switch (ch) {
                case '.':
                    return new Any();
                case '^':
                    return new Start();
                case '$':
                    return new End();
                case '(':
                    Node inner = parseAlt();
                    if (pos >= regex.length() || regex.charAt(pos) != ')') {
                        throw error("Unclosed group");
                    }
                    pos++;
                    return new Group(inner);
                case '[':
                    return parseClass();
                case '\\':
                    return parseEscape();
                case '*':
                case '+':
                case '?':
                    throw error("Dangling quantifier");
                default:
                    return new Literal(ch);
            }
        }

        Node parseEscape() {
            if (pos >= regex.length()) {
                throw error("Trailing backslash");
            }
            char ch = regex.charAt(pos++);
            switch (ch) {
                case 'd':
                    return classOf("0123456789", false);
                case 'D':
                    return classOf("0123456789", true);
                case 's':
                    return classOf(" \t\n\r\f", false);
                case 'S':
                    return classOf(" \t\n\r\f", true);
                case 'w':
                    return wordClass(false);
                case 'W':
                    return wordClass(true);
                case 'n':
                    return new Literal('\n');
                case 't':
                    return new Literal('\t');
                case 'r':
                    return new Literal('\r');
                case 'f':
                    return new Literal('\f');
                case 'Q':
                    int end = regex.indexOf("\\E", pos);
                    String quoted = end < 0 ? regex.substring(pos) : regex.substring(pos, end);
                    pos = end < 0 ? regex.length() : end + 2;
                    Node[] parts = new Node[quoted.length()];
                    for (int i = 0; i < quoted.length(); i++) {
                        parts[i] = new Literal(quoted.charAt(i));
                    }
                    return new Group(new Concat(parts));
                default:
                    return new Literal(ch);
            }
        }

        Node parseClass() {
            boolean negate = false;
            if (pos < regex.length() && regex.charAt(pos) == '^') {
                negate = true;
                pos++;
            }
            boolean[] bits = new boolean[128];
            char[] extra = new char[8];
            int extraCount = 0;
            boolean first = true;
            while (pos < regex.length()) {
                char ch = regex.charAt(pos);
                if (ch == ']' && !first) {
                    pos++;
                    return finishClass(negate, bits, extra, extraCount);
                }
                first = false;
                pos++;
                if (ch == '\\') {
                    if (pos >= regex.length()) {
                        throw error("Trailing backslash in class");
                    }
                    ch = regex.charAt(pos++);
                    if (ch == 'd' || ch == 'D' || ch == 's' || ch == 'S' || ch == 'w' || ch == 'W') {
                        addPredefined(bits, ch);
                        continue;
                    }
                    if (ch == 'n') {
                        ch = '\n';
                    } else if (ch == 't') {
                        ch = '\t';
                    } else if (ch == 'r') {
                        ch = '\r';
                    }
                }
                if (pos + 1 < regex.length() && regex.charAt(pos) == '-' && regex.charAt(pos + 1) != ']') {
                    pos++;
                    char end = regex.charAt(pos++);
                    if (end == '\\' && pos < regex.length()) {
                        end = regex.charAt(pos++);
                    }
                    if (end < ch) {
                        throw error("Illegal range");
                    }
                    for (char c = ch; c <= end; c++) {
                        extraCount = addChar(bits, extra, extraCount, c);
                        if (c == 0xffff) {
                            break;
                        }
                    }
                } else {
                    extraCount = addChar(bits, extra, extraCount, ch);
                }
            }
            throw error("Unclosed character class");
        }

        void addPredefined(boolean[] bits, char kind) {
            String chars;
            boolean negateKind = kind == 'D' || kind == 'S' || kind == 'W';
            if (kind == 'd' || kind == 'D') {
                chars = "0123456789";
            } else if (kind == 's' || kind == 'S') {
                chars = " \t\n\r\f";
            } else {
                for (char c = '0'; c <= '9'; c++) {
                    bits[c] = !negateKind;
                }
                for (char c = 'A'; c <= 'Z'; c++) {
                    bits[c] = !negateKind;
                }
                for (char c = 'a'; c <= 'z'; c++) {
                    bits[c] = !negateKind;
                }
                bits['_'] = !negateKind;
                if (negateKind) {
                    for (int i = 0; i < 128; i++) {
                        bits[i] = !bits[i];
                    }
                }
                return;
            }
            for (int i = 0; i < chars.length(); i++) {
                bits[chars.charAt(i)] = true;
            }
            if (negateKind) {
                for (int i = 0; i < 128; i++) {
                    bits[i] = !bits[i];
                }
            }
        }

        PatternSyntaxException error(String message) {
            return new PatternSyntaxException(message, regex, pos);
        }
    }

    private static Node classOf(String chars, boolean negate) {
        boolean[] bits = new boolean[128];
        for (int i = 0; i < chars.length(); i++) {
            bits[chars.charAt(i)] = true;
        }
        return new CharClass(negate, bits, null);
    }

    private static Node wordClass(boolean negate) {
        boolean[] bits = new boolean[128];
        for (char c = '0'; c <= '9'; c++) {
            bits[c] = true;
        }
        for (char c = 'A'; c <= 'Z'; c++) {
            bits[c] = true;
        }
        for (char c = 'a'; c <= 'z'; c++) {
            bits[c] = true;
        }
        bits['_'] = true;
        return new CharClass(negate, bits, null);
    }

    private static Node finishClass(boolean negate, boolean[] bits, char[] extra, int extraCount) {
        char[] chars = null;
        if (extraCount > 0) {
            chars = new char[extraCount];
            for (int i = 0; i < extraCount; i++) {
                chars[i] = extra[i];
            }
        }
        return new CharClass(negate, bits, chars);
    }

    private static int addChar(boolean[] bits, char[] extra, int extraCount, char ch) {
        if (ch < 128) {
            bits[ch] = true;
            return extraCount;
        }
        return extraCount;
    }

    private static Node[] growNodes(Node[] values, int needed) {
        if (needed <= values.length) {
            return values;
        }
        Node[] bigger = new Node[values.length * 2];
        for (int i = 0; i < values.length; i++) {
            bigger[i] = values[i];
        }
        return bigger;
    }

    private static int parseInt(String text, int start, int end) {
        int value = 0;
        for (int i = start; i < end; i++) {
            value = value * 10 + (text.charAt(i) - '0');
        }
        return value;
    }
}
