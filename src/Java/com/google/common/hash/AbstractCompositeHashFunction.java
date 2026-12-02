package com.google.common.hash;

import com.google.common.base.Preconditions;
import java.nio.charset.Charset;

abstract class AbstractCompositeHashFunction extends AbstractStreamingHashFunction {
    private static final long serialVersionUID = 0;
    final HashFunction[] functions;

    abstract HashCode makeHash(Hasher[] hasherArr);

    AbstractCompositeHashFunction(HashFunction... functions) {
        for (HashFunction function : functions) {
            Preconditions.checkNotNull(function);
        }
        this.functions = functions;
    }

    @Override
    public Hasher newHasher() {
        final Hasher[] hashers = new Hasher[this.functions.length];
        for (int i = 0; i < hashers.length; i++) {
            hashers[i] = this.functions[i].newHasher();
        }
        return new Hasher() {
            @Override
            public Hasher putByte(byte b) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putByte(b);
                }
                return this;
            }

            @Override
            public Hasher putBytes(byte[] bytes) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putBytes(bytes);
                }
                return this;
            }

            @Override
            public Hasher putBytes(byte[] bytes, int off, int len) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putBytes(bytes, off, len);
                }
                return this;
            }

            @Override
            public Hasher putShort(short s) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putShort(s);
                }
                return this;
            }

            @Override
            public Hasher putInt(int i2) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putInt(i2);
                }
                return this;
            }

            @Override
            public Hasher putLong(long l) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putLong(l);
                }
                return this;
            }

            @Override
            public Hasher putFloat(float f) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putFloat(f);
                }
                return this;
            }

            @Override
            public Hasher putDouble(double d) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putDouble(d);
                }
                return this;
            }

            @Override
            public Hasher putBoolean(boolean b) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putBoolean(b);
                }
                return this;
            }

            @Override
            public Hasher putChar(char c) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putChar(c);
                }
                return this;
            }

            @Override
            public Hasher putString(CharSequence chars) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putString(chars);
                }
                return this;
            }

            @Override
            public Hasher putString(CharSequence chars, Charset charset) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putString(chars, charset);
                }
                return this;
            }

            @Override
            public <T> Hasher putObject(T instance, Funnel<? super T> funnel) {
                Hasher[] arr$ = hashers;
                for (Hasher hasher : arr$) {
                    hasher.putObject(instance, funnel);
                }
                return this;
            }

            @Override
            public HashCode hash() {
                return AbstractCompositeHashFunction.this.makeHash(hashers);
            }
        };
    }
}
