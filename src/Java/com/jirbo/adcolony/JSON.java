package com.jirbo.adcolony;

import java.io.ByteArrayOutputStream;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.PrintStream;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;

public class JSON {
    static JSObject JSTrue = new JSTrueType();
    static JSObject JSFalse = new JSFalseType();
    static JSObject JSNull = new JSNullType();
    static byte[] buffer = new byte[1024];

    public static JSObject parse(String st) {
        try {
            return parse(new ParseReader(st));
        } catch (RuntimeException err) {
            AdColony.logError("Malformed JSON:" + st);
            err.printStackTrace();
            return null;
        }
    }

    public static JSObject parse(InputStream in) throws IOException {
        return parse(new ParseReader(in));
    }

    public static JSObject parse(ParseReader reader) {
        while (true) {
            if (!reader.consume(' ') && !reader.consume('\n')) {
                break;
            }
        }
        switch (reader.peek()) {
            case '\"':
                return new JSString(reader);
            case '-':
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                return new JSNumber(reader);
            case 'I':
                reader.must_consume("Infinity");
                return new JSNumber("Infinity", true);
            case 'N':
                reader.must_consume("NaN");
                return new JSNumber("NaN", true);
            case '[':
                return new JSArray(reader);
            case 'f':
                reader.must_consume("false");
                return JSFalse;
            case 'n':
                reader.must_consume("null");
                return JSFalse;
            case 't':
                reader.must_consume("true");
                return JSTrue;
            case '{':
                return new JSObject(reader);
            default:
                throw new RuntimeException("Unrecognized JSON notation: (char) " + ((int) reader.peek()));
        }
    }

    public static JSObject load(String filename) throws IOException {
        FileInputStream infile = AdColony.openPrivateInputFile(filename + ".x");
        ByteArrayOutputStream builder = new ByteArrayOutputStream(infile.available());
        for (int count = infile.read(buffer, 0, 1024); count >= 0; count = infile.read(buffer, 0, 1024)) {
            builder.write(buffer, 0, count);
        }
        byte[] data = builder.toByteArray();
        infile.close();
        JSObject result = load(data);
        return result;
    }

    public static JSObject load(byte[] data) throws IOException {
        StringBuilder builder = new StringBuilder(data.length);
        int x = 197;
        for (int i : data) {
            int ch = i ^ x;
            x = ch;
            builder.append((char) (ch & 255));
        }
        return parse(builder.toString());
    }

    static boolean is_digit(char ch) {
        return ch >= '0' && ch <= '9';
    }

    static double parseDouble(String st) {
        try {
            return Double.parseDouble(st);
        } catch (NumberFormatException e) {
            return 0.0d;
        }
    }

    static long parseLong(String st) {
        try {
            return Long.parseLong(st);
        } catch (NumberFormatException e) {
            return 0L;
        }
    }

    static int parseInt(String st) {
        try {
            return Integer.parseInt(st);
        } catch (NumberFormatException e) {
            return 0;
        }
    }

    static String toHexString(int n, int digits) {
        int value = n & 15;
        String digit = value < 10 ? "" + value : "" + ((value - 10) + 97);
        return digits == 1 ? digit : toHexString(n >>> 4, digits - 1) + digit;
    }

    public static class JSObject implements Iterable<JSObject> {
        HashMap<String, JSObject> properties;

        JSObject() {
            this.properties = new HashMap<>();
        }

        JSObject(String json_string) {
            this(new ParseReader(json_string));
        }

        JSObject(ParseReader reader) {
            String property_name;
            this.properties = new HashMap<>();
            reader.consume_ws();
            reader.must_consume('{');
            reader.consume_ws();
            if (!reader.consume('}')) {
                boolean first = true;
                while (true) {
                    if (!first && (first || !reader.consume(','))) {
                        break;
                    }
                    first = false;
                    reader.consume_ws();
                    if (reader.peek() == '\"') {
                        property_name = new JSString(reader).value;
                    } else {
                        StringBuilder buffer = new StringBuilder();
                        char ch = reader.read();
                        if ((ch < 'a' || ch > 'z') && ((ch < 'A' || ch > 'Z') && ch != '_')) {
                            throw new RuntimeException("Letter or underscore expected.");
                        }
                        buffer.append(ch);
                        char ch2 = reader.peek();
                        while (true) {
                            if ((ch2 < 'a' || ch2 > 'z') && ((ch2 < 'A' || ch2 > 'Z') && ((ch2 < '0' || ch2 > '9') && ch2 != '_'))) {
                                break;
                            }
                            buffer.append(reader.read());
                            ch2 = reader.peek();
                        }
                        property_name = buffer.toString();
                    }
                    reader.consume_ws();
                    reader.must_consume(':');
                    reader.consume_ws();
                    JSObject value = JSON.parse(reader);
                    set(property_name, value);
                    reader.consume_ws();
                }
                reader.must_consume('}');
            }
        }

        public void save(String filename) throws IOException {
            ByteArrayOutputStream writer = new ByteArrayOutputStream();
            save(writer);
            byte[] bytes = writer.toByteArray();
            int x = 197;
            for (int i = 0; i < bytes.length; i++) {
                int ch = bytes[i];
                bytes[i] = (byte) (ch ^ x);
                x = ch;
            }
            FileOutputStream outfile = AdColony.openPrivateOutputFile(filename + ".x");
            outfile.write(bytes);
            outfile.close();
        }

        public void save(OutputStream out) throws IOException {
            PrintStream writer = new PrintStream(out);
            writer.println(toJSON());
            writer.flush();
        }

        @Override
        public Iterator<JSObject> iterator() {
            return this.properties.values().iterator();
        }

        public Iterable<String> keys() {
            return this.properties.keySet();
        }

        public boolean isNull() {
            return this == JSON.JSNull;
        }

        int count() {
            return this.properties.size();
        }

        boolean contains(String key) {
            return this.properties.get(key) != null;
        }

        JSObject find(String key) {
            JSObject result;
            JSObject result2 = this.properties.get(key);
            if (result2 != null) {
                return result2;
            }
            for (JSObject p : this.properties.values()) {
                if (p != null && (result = p.find(key)) != null) {
                    return result;
                }
            }
            return null;
        }

        JSObject get(String property_name) {
            return this.properties.get(property_name);
        }

        void remove(String property_name) {
            if (contains(property_name)) {
                this.properties.remove(property_name);
            }
        }

        void set(String property_name, JSObject new_value) {
            if (new_value == null) {
                new_value = JSON.JSNull;
            }
            this.properties.put(property_name, new_value);
        }

        void set(String property_name, String new_value) {
            set(property_name, new JSString(new_value));
        }

        void set(String property_name, double new_value) {
            set(property_name, new JSNumber(new_value));
        }

        void set(String property_name, long new_value) {
            set(property_name, new JSNumber(new_value));
        }

        void set(String property_name, boolean new_value) {
            if (!new_value) {
                set(property_name, JSON.JSFalse);
            } else {
                set(property_name, JSON.JSTrue);
            }
        }

        JSObject get(int index) {
            return get("" + index);
        }

        void set(int index, JSObject value) {
            set("" + index, value);
        }

        void set(int index, String value) {
            set(index, new JSString(value));
        }

        void set(int index, double value) {
            set(index, new JSNumber(value));
        }

        void set(int index, long value) {
            set(index, new JSNumber(value));
        }

        void set(int index, boolean value) {
            if (!value) {
                set(index, JSON.JSFalse);
            } else {
                set(index, JSON.JSTrue);
            }
        }

        String getString(String key) {
            return get(key).toString();
        }

        double getDouble(String key) {
            return get(key).toDouble();
        }

        long getLong(String key) {
            return get(key).toLong();
        }

        int getInt(String key) {
            return get(key).toInt();
        }

        boolean getBoolean(String key) {
            return get(key).toBoolean();
        }

        String getString(String key, String default_value) {
            if (!contains(key)) {
                return default_value;
            }
            String default_value2 = getString(key);
            return default_value2;
        }

        double getDouble(String key, double default_value) {
            if (!contains(key)) {
                return default_value;
            }
            double default_value2 = getDouble(key);
            return default_value2;
        }

        long getLong(String key, long default_value) {
            if (!contains(key)) {
                return default_value;
            }
            long default_value2 = getLong(key);
            return default_value2;
        }

        int getInt(String key, int default_value) {
            if (!contains(key)) {
                return default_value;
            }
            int default_value2 = getInt(key);
            return default_value2;
        }

        boolean getBoolean(String key, boolean default_value) {
            if (!contains(key)) {
                return default_value;
            }
            boolean default_value2 = getBoolean(key);
            return default_value2;
        }

        JSArray add(JSObject value) {
            throw new RuntimeException("JSObject::add() - not an array.");
        }

        JSArray add(String value) {
            throw new RuntimeException("JSObject::add() - not an array.");
        }

        JSArray add(double value) {
            throw new RuntimeException("JSObject::add() - not an array.");
        }

        JSArray add(boolean value) {
            throw new RuntimeException("JSObject::add() - not an array.");
        }

        double toDouble() {
            return JSON.parseDouble(toString());
        }

        long toLong() {
            return JSON.parseLong(toString());
        }

        int toInt() {
            return (int) toLong();
        }

        boolean toBoolean() {
            return true;
        }

        public String toString() {
            StringBuilder buffer = new StringBuilder();
            toJSON(buffer);
            return buffer.toString();
        }

        String toJSON() {
            StringBuilder buffer = new StringBuilder();
            toJSON(buffer);
            return buffer.toString();
        }

        void toJSON(StringBuilder buffer) {
            buffer.append('{');
            boolean first = true;
            for (String key : this.properties.keySet()) {
                if (first) {
                    first = false;
                } else {
                    buffer.append(',');
                }
                buffer.append("\"" + key + "\":");
                this.properties.get(key).toJSON(buffer);
            }
            buffer.append('}');
        }
    }

    static class JSArray extends JSObject {
        ArrayList<JSObject> data;

        JSArray() {
            this.data = new ArrayList<>();
        }

        JSArray(String json_string) {
            this(new ParseReader(json_string));
        }

        JSArray(ParseReader reader) {
            this.data = new ArrayList<>();
            reader.consume_ws();
            reader.must_consume('[');
            reader.consume_ws();
            if (!reader.consume(']')) {
                boolean first = true;
                while (true) {
                    if (!first && (first || !reader.consume(','))) {
                        break;
                    }
                    first = false;
                    reader.consume_ws();
                    add(JSON.parse(reader));
                    reader.consume_ws();
                }
                reader.must_consume(']');
            }
        }

        @Override
        public Iterator<JSObject> iterator() {
            return this.data.iterator();
        }

        @Override
        public Iterable<String> keys() {
            int capacity = this.data.size() + this.properties.size();
            ArrayList<String> result = new ArrayList<>(capacity);
            int size = this.data.size();
            for (String key : this.properties.keySet()) {
                result.add(key);
            }
            for (int i = 0; i < size; i++) {
                result.add("" + i);
            }
            return result;
        }

        @Override
        int count() {
            return this.data.size();
        }

        void clear() {
            this.data.clear();
        }

        @Override
        JSArray add(JSObject value) {
            if (value == null) {
                value = JSON.JSNull;
            }
            this.data.add(value);
            return this;
        }

        @Override
        JSArray add(String value) {
            return add(new JSString(value));
        }

        @Override
        JSArray add(double value) {
            return add(new JSNumber(value));
        }

        @Override
        JSArray add(boolean value) {
            return value ? add(JSON.JSTrue) : add(JSON.JSFalse);
        }

        @Override
        JSObject get(String property_name) {
            JSObject result = super.get(property_name);
            if (result == null) {
                if (JSON.is_digit(property_name.charAt(0))) {
                    return get(JSON.parseInt(property_name));
                }
                return null;
            }
            return result;
        }

        @Override
        JSObject find(String key) {
            JSObject result;
            JSObject result2 = super.find(key);
            if (result2 != null) {
                return result2;
            }
            for (JSObject v : this.data) {
                if (v != null && (result = v.find(key)) != null) {
                    return result;
                }
            }
            return null;
        }

        @Override
        void set(String property_name, JSObject new_value) {
            if (JSON.is_digit(property_name.charAt(0))) {
                set(JSON.parseInt(property_name), new_value);
            } else {
                super.set(property_name, new_value);
            }
        }

        @Override
        JSObject get(int index) {
            return index < 0 ? get("" + index) : this.data.get(index);
        }

        String getString(int index, String default_value) {
            JSObject obj;
            return (index < 0 || index >= count() || (obj = this.data.get(index)) == null) ? default_value : obj.toString();
        }

        @Override
        void set(int index, JSObject value) {
            if (value == null) {
                value = JSON.JSNull;
            }
            if (index < 0) {
                set("" + index, value);
                return;
            }
            while (this.data.size() <= index) {
                this.data.add(null);
            }
            this.data.set(index, value);
        }

        @Override
        void set(int index, String new_value) {
            set(index, new JSString(new_value));
        }

        @Override
        void set(int index, double new_value) {
            set(index, new JSNumber(new_value));
        }

        @Override
        void set(int index, long new_value) {
            set(index, new JSNumber(new_value));
        }

        @Override
        void set(int index, boolean new_value) {
            if (!new_value) {
                set(index, JSON.JSFalse);
            } else {
                set(index, JSON.JSTrue);
            }
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append('[');
            boolean first = true;
            for (JSObject value : this.data) {
                if (first) {
                    first = false;
                } else {
                    buffer.append(',');
                }
                value.toJSON(buffer);
            }
            buffer.append(']');
        }
    }

    static class JSString extends JSObject {
        String value;

        JSString(String value) {
            this.value = value;
        }

        JSString(ParseReader reader) {
            StringBuilder buffer = new StringBuilder();
            reader.consume_ws();
            reader.must_consume('\"');
            while (!reader.consume('\"')) {
                char ch = reader.read();
                if (ch == '\\') {
                    switch (reader.read()) {
                        case '\"':
                            buffer.append('\"');
                            break;
                        case '/':
                            buffer.append('/');
                            break;
                        case '\\':
                            buffer.append('\\');
                            break;
                        case 'b':
                            buffer.append('\b');
                            break;
                        case 'f':
                            buffer.append('\f');
                            break;
                        case 'n':
                            buffer.append('\n');
                            break;
                        case 'r':
                            buffer.append('\r');
                            break;
                        case 't':
                            buffer.append('\t');
                            break;
                        case 'u':
                            int n = (reader.read() - '0') + 0;
                            buffer.append((char) ((((((n << 16) + (reader.read() - '0')) << 16) + (reader.read() - '0')) << 16) + (reader.read() - '0')));
                            break;
                    }
                } else {
                    buffer.append(ch);
                }
            }
            this.value = buffer.toString();
        }

        @Override
        public String toString() {
            return this.value;
        }

        @Override
        boolean toBoolean() {
            return (this.value.length() == 0 || this.value == "0" || this.value == "false") ? false : true;
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append('\"');
            int len = this.value.length();
            for (int i = 0; i < len; i++) {
                char ch = this.value.charAt(i);
                switch (ch) {
                    case '\b':
                        buffer.append("\\b");
                        break;
                    case '\t':
                        buffer.append("\\t");
                        break;
                    case '\n':
                        buffer.append("\\n");
                        break;
                    case '\f':
                        buffer.append("\\f");
                        break;
                    case '\r':
                        buffer.append("\\r");
                        break;
                    case '\"':
                        buffer.append("\\\"");
                        break;
                    case '/':
                        buffer.append("\\/");
                        break;
                    case '\\':
                        buffer.append("\\\\");
                        break;
                    default:
                        if (ch < ' ' || ch > '~') {
                            buffer.append("\\u" + JSON.toHexString(ch, 4));
                        } else {
                            buffer.append(ch);
                        }
                        break;
                }
            }
            buffer.append('\"');
        }
    }

    public static class JSNumber extends JSObject {
        boolean is_double;
        String value;

        JSNumber(double value) {
            this.value = "" + value;
            this.is_double = true;
        }

        JSNumber(long value) {
            this.value = "" + value;
        }

        JSNumber(String value, boolean is_double) {
            this.value = value;
            this.is_double = is_double;
        }

        JSNumber(ParseReader reader) {
            StringBuilder buffer = new StringBuilder();
            reader.consume_ws();
            if (reader.consume('-')) {
                if (reader.consume("Infinity")) {
                    this.value = "-Infinity";
                    this.is_double = true;
                    return;
                }
                buffer.append('-');
            }
            while (JSON.is_digit(reader.peek())) {
                buffer.append(reader.read());
            }
            if (reader.consume('.')) {
                this.is_double = true;
                buffer.append('.');
                while (JSON.is_digit(reader.peek())) {
                    buffer.append(reader.read());
                }
            }
            if (reader.consume('e') || reader.consume('E')) {
                this.is_double = true;
                buffer.append('e');
                if (reader.consume('-')) {
                    buffer.append('-');
                } else if (reader.consume('+')) {
                    buffer.append('+');
                }
                while (JSON.is_digit(reader.peek())) {
                    buffer.append(reader.read());
                }
            }
            this.value = buffer.toString();
        }

        @Override
        long toLong() {
            return this.is_double ? (long) toDouble() : super.toLong();
        }

        @Override
        boolean toBoolean() {
            return toDouble() != 0.0d;
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append(this.value);
        }
    }

    static class JSTrueType extends JSObject {
        JSTrueType() {
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append("true");
        }

        @Override
        boolean toBoolean() {
            return true;
        }
    }

    static class JSFalseType extends JSObject {
        JSFalseType() {
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append("false");
        }

        @Override
        boolean toBoolean() {
            return false;
        }
    }

    static class JSNullType extends JSObject {
        JSNullType() {
        }

        @Override
        void toJSON(StringBuilder buffer) {
            buffer.append("null");
        }

        @Override
        boolean toBoolean() {
            return false;
        }
    }
}
