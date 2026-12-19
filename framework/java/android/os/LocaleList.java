package android.os;

import java.util.Locale;

/** Ordered locale list AppCompat reads from {@code Configuration.getLocales}. */
public final class LocaleList {
    private static LocaleList sDefault = new LocaleList(Locale.getDefault());
    private final Locale[] mList;

    public LocaleList(Locale... list) {
        if (list == null || list.length == 0) {
            mList = new Locale[0];
            return;
        }
        mList = new Locale[list.length];
        for (int i = 0; i < list.length; i++) {
            mList[i] = list[i] != null ? list[i] : Locale.getDefault();
        }
    }

    public static LocaleList getDefault() {
        return sDefault;
    }

    public static LocaleList getAdjustedDefault() {
        return sDefault;
    }

    public static void setDefault(LocaleList locales) {
        if (locales != null && !locales.isEmpty()) {
            sDefault = locales;
            Locale.setDefault(locales.get(0));
        }
    }

    public static LocaleList forLanguageTags(String list) {
        if (list == null || list.length() == 0) {
            return new LocaleList();
        }
        String[] tags = list.split(",");
        Locale[] locales = new Locale[tags.length];
        for (int i = 0; i < tags.length; i++) {
            locales[i] = Locale.forLanguageTag(tags[i]);
        }
        return new LocaleList(locales);
    }

    public static boolean matchesLanguageAndScript(Locale supported, Locale desired) {
        return supported != null && desired != null
                && supported.getLanguage().equals(desired.getLanguage());
    }

    public Locale get(int index) {
        return mList[index];
    }

    public int size() {
        return mList.length;
    }

    public boolean isEmpty() {
        return mList.length == 0;
    }

    public int indexOf(Locale locale) {
        for (int i = 0; i < mList.length; i++) {
            if (mList[i].equals(locale)) {
                return i;
            }
        }
        return -1;
    }

    public Locale getFirstMatch(String[] supported) {
        if (supported == null) {
            return null;
        }
        for (int i = 0; i < mList.length; i++) {
            String tag = mList[i].toLanguageTag();
            for (int j = 0; j < supported.length; j++) {
                if (tag.equals(supported[j]) || mList[i].getLanguage().equals(supported[j])) {
                    return mList[i];
                }
            }
        }
        return mList.length > 0 ? mList[0] : null;
    }

    public String toLanguageTags() {
        StringBuilder tags = new StringBuilder();
        for (int i = 0; i < mList.length; i++) {
            if (i > 0) {
                tags.append(',');
            }
            tags.append(mList[i].toLanguageTag());
        }
        return tags.toString();
    }

    public boolean equals(Object other) {
        if (other == this) {
            return true;
        }
        if (!(other instanceof LocaleList)) {
            return false;
        }
        LocaleList list = (LocaleList) other;
        if (list.mList.length != mList.length) {
            return false;
        }
        for (int i = 0; i < mList.length; i++) {
            if (!mList[i].equals(list.mList[i])) {
                return false;
            }
        }
        return true;
    }

    public int hashCode() {
        int hash = 1;
        for (int i = 0; i < mList.length; i++) {
            hash = 31 * hash + mList[i].hashCode();
        }
        return hash;
    }

    public String toString() {
        return "[" + toLanguageTags() + "]";
    }
}
