package com.google.common.io;

import com.google.common.base.Preconditions;
import com.google.common.hash.Funnels;
import com.google.common.hash.HashCode;
import com.google.common.hash.HashFunction;
import com.google.common.hash.Hasher;
import java.io.BufferedInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.Reader;
import java.nio.charset.Charset;
import java.util.Arrays;

public abstract class ByteSource {
    private static final int BUF_SIZE = 4096;
    private static final byte[] countBuffer = new byte[4096];

    public abstract InputStream openStream() throws IOException;

    public CharSource asCharSource(Charset charset) {
        return new AsCharSource(charset);
    }

    public BufferedInputStream openBufferedStream() throws IOException {
        InputStream in = openStream();
        return in instanceof BufferedInputStream ? (BufferedInputStream) in : new BufferedInputStream(in);
    }

    public ByteSource slice(long offset, long length) {
        return new SlicedByteSource(offset, length);
    }

    public long size() throws IOException {
        long jCountByReading;
        Closer closer = Closer.create();
        try {
            InputStream in = (InputStream) closer.register(openStream());
            jCountByReading = countBySkipping(in);
            closer.close();
        } catch (IOException e) {
            closer.close();
            Closer closer2 = Closer.create();
            try {
                try {
                    InputStream in2 = (InputStream) closer2.register(openStream());
                    jCountByReading = countByReading(in2);
                    closer2.close();
                } catch (Throwable e2) {
                    throw closer2.rethrow(e2);
                }
            } catch (Throwable th) {
                closer2.close();
                throw th;
            }
        } catch (Throwable th2) {
            closer.close();
            throw th2;
        }
        return jCountByReading;
    }

    private long countBySkipping(InputStream in) throws IOException {
        long count = 0;
        while (true) {
            long skipped = in.skip(Math.min(in.available(), Integer.MAX_VALUE));
            if (skipped <= 0) {
                if (in.read() == -1) {
                    return count;
                }
                count++;
            } else {
                count += skipped;
            }
        }
    }

    private long countByReading(InputStream in) throws IOException {
        long count = 0;
        while (true) {
            long read = in.read(countBuffer);
            if (read != -1) {
                count += read;
            } else {
                return count;
            }
        }
    }

    public long copyTo(OutputStream output) throws IOException {
        Preconditions.checkNotNull(output);
        Closer closer = Closer.create();
        try {
            try {
                InputStream in = (InputStream) closer.register(openStream());
                long jCopy = ByteStreams.copy(in, output);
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

    public long copyTo(ByteSink sink) throws IOException {
        Preconditions.checkNotNull(sink);
        Closer closer = Closer.create();
        try {
            try {
                InputStream in = (InputStream) closer.register(openStream());
                OutputStream out = (OutputStream) closer.register(sink.openStream());
                long jCopy = ByteStreams.copy(in, out);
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

    public byte[] read() throws IOException {
        Closer closer = Closer.create();
        try {
            try {
                InputStream in = (InputStream) closer.register(openStream());
                byte[] byteArray = ByteStreams.toByteArray(in);
                closer.close();
                return byteArray;
            } catch (Throwable e) {
                throw closer.rethrow(e);
            }
        } catch (Throwable th) {
            closer.close();
            throw th;
        }
    }

    public HashCode hash(HashFunction hashFunction) throws IOException {
        Hasher hasher = hashFunction.newHasher();
        copyTo(Funnels.asOutputStream(hasher));
        return hasher.hash();
    }

    /*
        Code decompiled incorrectly, please refer to instructions dump.
    */
    public boolean contentEquals(ByteSource other) throws IOException {
        Preconditions.checkNotNull(other);
        byte[] buf1 = new byte[4096];
        byte[] buf2 = new byte[4096];
        Closer closer = Closer.create();
        try {
            InputStream in1 = (InputStream) closer.register(openStream());
            InputStream in2 = (InputStream) closer.register(other.openStream());
            while (true) {
                int read1 = ByteStreams.read(in1, buf1, 0, 4096);
                int read2 = ByteStreams.read(in2, buf2, 0, 4096);
                if (read1 != read2 || !Arrays.equals(buf1, buf2)) {
                    return false;
                } else if (read1 != 4096) {
                    return true;
                }
            }
        } catch (Throwable e) {
            throw closer.rethrow(e);
        } finally {
            closer.close();
        }
    }

    private final class AsCharSource extends CharSource {
        private final Charset charset;

        private AsCharSource(Charset charset) {
            this.charset = (Charset) Preconditions.checkNotNull(charset);
        }

        @Override
        public Reader openStream() throws IOException {
            return new InputStreamReader(ByteSource.this.openStream(), this.charset);
        }

        public String toString() {
            return ByteSource.this.toString() + ".asCharSource(" + this.charset + ")";
        }
    }

    private final class SlicedByteSource extends ByteSource {
        private final long length;
        private final long offset;

        private SlicedByteSource(long offset, long length) {
            Preconditions.checkArgument(offset >= 0, "offset (%s) may not be negative", Long.valueOf(offset));
            Preconditions.checkArgument(length >= 0, "length (%s) may not be negative", Long.valueOf(length));
            this.offset = offset;
            this.length = length;
        }

        @Override
        public InputStream openStream() throws IOException {
            InputStream in = ByteSource.this.openStream();
            if (this.offset > 0) {
                try {
                    ByteStreams.skipFully(in, this.offset);
                } catch (Throwable e) {
                    Closer closer = Closer.create();
                    closer.register(in);
                    try {
                        throw closer.rethrow(e);
                    } catch (Throwable th) {
                        closer.close();
                        throw th;
                    }
                }
            }
            return ByteStreams.limit(in, this.length);
        }

        @Override
        public ByteSource slice(long offset, long length) {
            Preconditions.checkArgument(offset >= 0, "offset (%s) may not be negative", Long.valueOf(offset));
            Preconditions.checkArgument(length >= 0, "length (%s) may not be negative", Long.valueOf(length));
            long maxLength = this.length - offset;
            return ByteSource.this.slice(this.offset + offset, Math.min(length, maxLength));
        }

        public String toString() {
            return ByteSource.this.toString() + ".slice(" + this.offset + ", " + this.length + ")";
        }
    }
}
