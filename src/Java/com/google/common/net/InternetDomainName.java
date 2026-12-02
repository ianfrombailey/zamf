package com.google.common.net;

import com.google.common.annotations.Beta;
import com.google.common.annotations.GwtCompatible;
import com.google.common.base.Ascii;
import com.google.common.base.CharMatcher;
import com.google.common.base.Joiner;
import com.google.common.base.Objects;
import com.google.common.base.Preconditions;
import com.google.common.base.Splitter;
import com.google.common.collect.ImmutableList;
import java.util.List;

@Beta
@GwtCompatible
public final class InternetDomainName {
    private static final String DOT_REGEX = "\\.";
    private static final int MAX_DOMAIN_PART_LENGTH = 63;
    private static final int MAX_LENGTH = 253;
    private static final int MAX_PARTS = 127;
    private static final int NO_PUBLIC_SUFFIX_FOUND = -1;
    private final String name;
    private final ImmutableList<String> parts;
    private final int publicSuffixIndex;
    private static final CharMatcher DOTS_MATCHER = CharMatcher.anyOf(".。．｡");
    private static final Splitter DOT_SPLITTER = Splitter.on('.');
    private static final Joiner DOT_JOINER = Joiner.on('.');
    private static final CharMatcher DASH_MATCHER = CharMatcher.anyOf("-_");
    private static final CharMatcher PART_CHAR_MATCHER = CharMatcher.JAVA_LETTER_OR_DIGIT.or(DASH_MATCHER);

    InternetDomainName(String name) {
        String name2 = Ascii.toLowerCase(DOTS_MATCHER.replaceFrom(name, '.'));
        name2 = name2.endsWith(".") ? name2.substring(0, name2.length() - 1) : name2;
        Preconditions.checkArgument(name2.length() <= MAX_LENGTH, "Domain name too long: '%s':", name2);
        this.name = name2;
        this.parts = ImmutableList.copyOf(DOT_SPLITTER.split(name2));
        Preconditions.checkArgument(this.parts.size() <= MAX_PARTS, "Domain has too many parts: '%s'", name2);
        Preconditions.checkArgument(validateSyntax(this.parts), "Not a valid domain name: '%s'", name2);
        this.publicSuffixIndex = findPublicSuffix();
    }

    private int findPublicSuffix() {
        int partsSize = this.parts.size();
        for (int i = 0; i < partsSize; i++) {
            String ancestorName = DOT_JOINER.join((Iterable<?>) this.parts.subList(i, partsSize));
            if (!TldPatterns.EXACT.contains(ancestorName)) {
                if (TldPatterns.EXCLUDED.contains(ancestorName)) {
                    return i + 1;
                }
                if (matchesWildcardPublicSuffix(ancestorName)) {
                    return i;
                }
            } else {
                return i;
            }
        }
        return -1;
    }

    @Deprecated
    public static InternetDomainName fromLenient(String domain) {
        return from(domain);
    }

    public static InternetDomainName from(String domain) {
        return new InternetDomainName((String) Preconditions.checkNotNull(domain));
    }

    private static boolean validateSyntax(List<String> parts) {
        int lastIndex = parts.size() - 1;
        if (!validatePart(parts.get(lastIndex), true)) {
            return false;
        }
        for (int i = 0; i < lastIndex; i++) {
            String part = parts.get(i);
            if (!validatePart(part, false)) {
                return false;
            }
        }
        return true;
    }

    private static boolean validatePart(String part, boolean isFinalPart) {
        if (part.length() < 1 || part.length() > MAX_DOMAIN_PART_LENGTH) {
            return false;
        }
        String asciiChars = CharMatcher.ASCII.retainFrom(part);
        if (!PART_CHAR_MATCHER.matchesAllOf(asciiChars) || DASH_MATCHER.matches(part.charAt(0)) || DASH_MATCHER.matches(part.charAt(part.length() - 1))) {
            return false;
        }
        return (isFinalPart && CharMatcher.DIGIT.matches(part.charAt(0))) ? false : true;
    }

    public String name() {
        return this.name;
    }

    public ImmutableList<String> parts() {
        return this.parts;
    }

    public boolean isPublicSuffix() {
        return this.publicSuffixIndex == 0;
    }

    public boolean hasPublicSuffix() {
        return this.publicSuffixIndex != -1;
    }

    public InternetDomainName publicSuffix() {
        if (hasPublicSuffix()) {
            return ancestor(this.publicSuffixIndex);
        }
        return null;
    }

    public boolean isUnderPublicSuffix() {
        return this.publicSuffixIndex > 0;
    }

    public boolean isTopPrivateDomain() {
        return this.publicSuffixIndex == 1;
    }

    public InternetDomainName topPrivateDomain() {
        if (!isTopPrivateDomain()) {
            Preconditions.checkState(isUnderPublicSuffix(), "Not under a public suffix: %s", this.name);
            return ancestor(this.publicSuffixIndex - 1);
        }
        return this;
    }

    public boolean hasParent() {
        return this.parts.size() > 1;
    }

    public InternetDomainName parent() {
        Preconditions.checkState(hasParent(), "Domain '%s' has no parent", this.name);
        return ancestor(1);
    }

    private InternetDomainName ancestor(int levels) {
        return from(DOT_JOINER.join((Iterable<?>) this.parts.subList(levels, this.parts.size())));
    }

    public InternetDomainName child(String leftParts) {
        return from(((String) Preconditions.checkNotNull(leftParts)) + "." + this.name);
    }

    @Deprecated
    public static boolean isValidLenient(String name) {
        return isValid(name);
    }

    public static boolean isValid(String name) {
        try {
            from(name);
            return true;
        } catch (IllegalArgumentException e) {
            return false;
        }
    }

    private static boolean matchesWildcardPublicSuffix(String domain) {
        String[] pieces = domain.split(DOT_REGEX, 2);
        return pieces.length == 2 && TldPatterns.UNDER.contains(pieces[1]);
    }

    public String toString() {
        return Objects.toStringHelper(this).add("name", this.name).toString();
    }

    public boolean equals(Object object) {
        if (object == this) {
            return true;
        }
        if (object instanceof InternetDomainName) {
            InternetDomainName that = (InternetDomainName) object;
            return this.name.equals(that.name);
        }
        return false;
    }

    public int hashCode() {
        return this.name.hashCode();
    }
}
