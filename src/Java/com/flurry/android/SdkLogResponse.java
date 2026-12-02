package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.List;

class SdkLogResponse extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"SdkLogResponse\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"result\",\"type\":\"string\"},{\"name\":\"errors\",\"type\":{\"type\":\"array\",\"items\":\"string\"}}]}");
    public CharSequence w;
    public List<CharSequence> x;

    SdkLogResponse() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return this.w;
            case 1:
                return this.x;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.w = (CharSequence) obj;
                return;
            case 1:
                this.x = (List) obj;
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public final CharSequence getResult() {
        return this.w;
    }

    public final List<CharSequence> getErrors() {
        return this.x;
    }

    public static class Builder extends SpecificRecordBuilderBase<SdkLogResponse> implements RecordBuilder<SdkLogResponse> {
        private CharSequence w;
        private List<CharSequence> x;

        private Builder() {
            super(SdkLogResponse.SCHEMA$);
        }

        public CharSequence getResult() {
            return this.w;
        }

        public Builder setResult(CharSequence charSequence) {
            validate(fields()[0], charSequence);
            this.w = charSequence;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasResult() {
            return fieldSetFlags()[0];
        }

        public Builder clearResult() {
            this.w = null;
            fieldSetFlags()[0] = false;
            return this;
        }

        public List<CharSequence> getErrors() {
            return this.x;
        }

        public Builder setErrors(List<CharSequence> list) {
            validate(fields()[1], list);
            this.x = list;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasErrors() {
            return fieldSetFlags()[1];
        }

        public Builder clearErrors() {
            this.x = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        @Override
        public SdkLogResponse build() {
            try {
                SdkLogResponse sdkLogResponse = new SdkLogResponse();
                sdkLogResponse.w = fieldSetFlags()[0] ? this.w : (CharSequence) defaultValue(fields()[0]);
                sdkLogResponse.x = fieldSetFlags()[1] ? this.x : (List) defaultValue(fields()[1]);
                return sdkLogResponse;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
