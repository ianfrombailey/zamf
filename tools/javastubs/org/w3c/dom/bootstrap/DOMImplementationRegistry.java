package org.w3c.dom.bootstrap;

import org.w3c.dom.DOMImplementation;

// compile-only stub: the members jackson's DOMSerializer uses (a jdk class android lacks).
public final class DOMImplementationRegistry {
    private DOMImplementationRegistry() {
    }

    public static DOMImplementationRegistry newInstance() throws ClassNotFoundException, InstantiationException,
        IllegalAccessException, ClassCastException {
        throw new RuntimeException("stub");
    }

    public DOMImplementation getDOMImplementation(String features) {
        throw new RuntimeException("stub");
    }
}
