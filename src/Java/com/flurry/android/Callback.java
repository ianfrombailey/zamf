package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.List;

class Callback extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"Callback\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"event\",\"type\":\"string\"},{\"name\":\"actions\",\"type\":{\"type\":\"array\",\"items\":\"string\"}}]}");
    public CharSequence bJ;
    public List<CharSequence> bK;

    Callback() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return this.bJ;
            case 1:
                return this.bK;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.bJ = (CharSequence) obj;
                return;
            case 1:
                this.bK = (List) obj;
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public final CharSequence getEvent() {
        return this.bJ;
    }

    public final List<CharSequence> getActions() {
        return this.bK;
    }

    public static class Builder extends SpecificRecordBuilderBase<Callback> implements RecordBuilder<Callback> {
        private CharSequence bJ;
        private List<CharSequence> bK;

        private Builder() {
            super(Callback.SCHEMA$);
        }

        public CharSequence getEvent() {
            return this.bJ;
        }

        public Builder setEvent(CharSequence charSequence) {
            validate(fields()[0], charSequence);
            this.bJ = charSequence;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasEvent() {
            return fieldSetFlags()[0];
        }

        public Builder clearEvent() {
            this.bJ = null;
            fieldSetFlags()[0] = false;
            return this;
        }

        public List<CharSequence> getActions() {
            return this.bK;
        }

        public Builder setActions(List<CharSequence> list) {
            validate(fields()[1], list);
            this.bK = list;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasActions() {
            return fieldSetFlags()[1];
        }

        public Builder clearActions() {
            this.bK = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        @Override
        public Callback build() {
            try {
                Callback callback = new Callback();
                callback.bJ = fieldSetFlags()[0] ? this.bJ : (CharSequence) defaultValue(fields()[0]);
                callback.bK = fieldSetFlags()[1] ? this.bK : (List) defaultValue(fields()[1]);
                return callback;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
