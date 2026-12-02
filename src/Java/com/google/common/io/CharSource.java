package com.google.common.io;

import com.google.common.base.Preconditions;
import com.google.common.collect.ImmutableList;
import com.google.common.collect.Lists;
import java.io.BufferedReader;
import java.io.IOException;
import java.io.Reader;
import java.io.Writer;
import java.util.Collection;
import java.util.List;

public abstract class CharSource {
    public abstract Reader openStream() throws IOException;

    public BufferedReader openBufferedStream() throws IOException {
        Reader reader = openStream();
        return reader instanceof BufferedReader ? (BufferedReader) reader : new BufferedReader(reader);
    }

    public long copyTo(Appendable appendable) throws IOException {
        Preconditions.checkNotNull(appendable);
        Closer closer = Closer.create();
        try {
            try {
                Reader reader = (Reader) closer.register(openStream());
                long jCopy = CharStreams.copy(reader, appendable);
                closer.close();
                return jCopy;
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }

    public long copyTo(CharSink sink) throws IOException {
        Preconditions.checkNotNull(sink);
        Closer closer = Closer.create();
        try {
            try {
                Reader reader = (Reader) closer.register(openStream());
                Writer writer = (Writer) closer.register(sink.openStream());
                long jCopy = CharStreams.copy(reader, writer);
                closer.close();
                return jCopy;
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }

    public String read() throws IOException {
        Closer closer = Closer.create();
        try {
            try {
                Reader reader = (Reader) closer.register(openStream());
                String string = CharStreams.toString(reader);
                closer.close();
                return string;
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }
    
    public String readFirstLine() throws IOException {
        Closer closer = Closer.create();
        try {
            try {
                BufferedReader reader = (BufferedReader) closer.register(openBufferedStream());
                String line = reader.readLine();
                closer.close();
                return line;
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }

    public ImmutableList<String> readLines() throws IOException {
        Closer closer = Closer.create();
        try {
            try {
                BufferedReader reader = (BufferedReader) closer.register(openBufferedStream());
                List<String> result = Lists.newArrayList();
                while (true) {
                    String line = reader.readLine();
                    if (line != null) {
                        result.add(line);
                    } else {
                        ImmutableList<String> immutableListCopyOf = ImmutableList.copyOf((Collection) result);
                        closer.close();
                        return immutableListCopyOf;
                    }
                }
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }
}
