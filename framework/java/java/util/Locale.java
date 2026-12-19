package java.util;

/** Minimal Locale for Configuration and AppCompat day/night. */
public final class Locale implements Cloneable {
    public static final Locale ROOT = new Locale("", "");
    public static final Locale US = new Locale("en", "US");
    public static final Locale ENGLISH = new Locale("en", "");

    private static Locale sDefault = US;

    private final String language;
    private final String country;

    public Locale(String language) {
        this(language, "");
    }

    public Locale(String language, String country) {
        this.language = language != null ? language : "";
        this.country = country != null ? country : "";
    }

    public static Locale getDefault() {
        return sDefault;
    }

    public static void setDefault(Locale locale) {
        if (locale != null) {
            sDefault = locale;
        }
    }

    public static Locale forLanguageTag(String languageTag) {
        if (languageTag == null || languageTag.length() == 0) {
            return ROOT;
        }
        int dash = languageTag.indexOf('-');
        if (dash < 0) {
            return new Locale(languageTag, "");
        }
        return new Locale(languageTag.substring(0, dash), languageTag.substring(dash + 1));
    }

    public String getLanguage() {
        return language;
    }

    public String getCountry() {
        return country;
    }

    public String getDisplayName() {
        if (country.length() == 0) {
            return language;
        }
        return language + "_" + country;
    }

    public Object clone() {
        return new Locale(language, country);
    }

    public boolean equals(Object other) {
        if (!(other instanceof Locale)) {
            return false;
        }
        Locale locale = (Locale) other;
        return language.equals(locale.language) && country.equals(locale.country);
    }

    public int hashCode() {
        return language.hashCode() ^ country.hashCode();
    }

    public String toString() {
        return getDisplayName();
    }

    public String toLanguageTag() {
        if (country.length() == 0) {
            return language;
        }
        return language + "-" + country;
    }
}
