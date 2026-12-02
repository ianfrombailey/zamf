package com.sessionm.core;

public class Action {
    private int count = 1;
    private boolean known = false;
    private String name;

    Action(String str) {
        this.name = str;
    }

    String getName() {
        return this.name;
    }

    void increment() {
        this.count++;
    }

    void setIsKnown(boolean z) {
        this.known = z;
    }

    boolean isKnown() {
        return this.known;
    }

    int getCount() {
        return this.count;
    }
}
