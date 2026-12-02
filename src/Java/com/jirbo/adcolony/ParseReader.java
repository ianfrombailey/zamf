package com.jirbo.adcolony;

import java.io.IOException;
import java.io.InputStream;

class ParseReader {
    int count;
    char[] data;
    int position;

    ParseReader(String data) {
        this.count = data.length();
        this.data = new char[this.count];
        for (int i = 0; i < this.count; i++) {
            char ch = data.charAt(i);
            if ((ch >= ' ' && ch <= '~') || ch == '\n' || ch >= 128) {
                this.data[i] = ch;
            } else {
                this.data[i] = ' ';
            }
        }
    }

    ParseReader(InputStream in) throws IOException {
        StringBuilder buffer = new StringBuilder(in.available());
        int ch = in.read();
        while (ch != -1) {
            if ((ch >= 32 && ch <= 126) || ch == 10 || ch >= 128) {
                buffer.append((char) ch);
            } else {
                buffer.append(' ');
            }
            ch = in.read();
        }
        this.count = buffer.length();
        this.data = new char[this.count];
        buffer.getChars(0, this.count, this.data, 0);
    }

    char peek() {
        return this.data[this.position];
    }

    char read() {
        char[] cArr = this.data;
        int i = this.position;
        this.position = i + 1;
        return cArr[i];
    }

    boolean consume(char ch) {
        if (this.position == this.count || this.data[this.position] != ch) {
            return false;
        }
        this.position++;
        return true;
    }

    void must_consume(char ch) {
        if (!consume(ch)) {
            throw new RuntimeException("'" + ch + "' expected.");
        }
    }

    boolean consume(String st) {
        int len = st.length();
        if (this.position + len > this.count) {
            return false;
        }
        for (int i = 0; i < len; i++) {
            if (st.charAt(i) != this.data[this.position + i]) {
                return false;
            }
        }
        this.position += len;
        return true;
    }

    void must_consume(String st) {
        if (!consume(st)) {
            throw new RuntimeException("\"" + st + "\" expected.");
        }
    }

    void consume_ws() {
        while (this.position != this.count) {
            char ch = this.data[this.position];
            if (ch != ' ' && ch != '\n') {
                return;
            } else {
                this.position++;
            }
        }
    }
}
