package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.Map;

class SdkAdEvent extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"SdkAdEvent\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"type\",\"type\":\"string\"},{\"name\":\"params\",\"type\":{\"type\":\"map\",\"values\":\"string\"}},{\"name\":\"timeOffset\",\"type\":\"long\"}]}");
    public CharSequence af;
    public Map<CharSequence, CharSequence> ag;
    public long ah;

    SdkAdEvent() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return this.af;
            case 1:
                return this.ag;
            case 2:
                return Long.valueOf(this.ah);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.af = (CharSequence) obj;
                return;
            case 1:
                this.ag = (Map) obj;
                return;
            case 2:
                this.ah = ((Long) obj).longValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public final void a(CharSequence charSequence) {
        this.af = charSequence;
    }

    public final void a(Map<CharSequence, CharSequence> map) {
        this.ag = map;
    }

    public final void a(Long l) {
        this.ah = l.longValue();
    }

    public static class Builder extends SpecificRecordBuilderBase<SdkAdEvent> implements RecordBuilder<SdkAdEvent> {
        private CharSequence af;
        private Map<CharSequence, CharSequence> ag;
        private long ah;

        private Builder() {
            super(SdkAdEvent.SCHEMA$);
        }

        public CharSequence getType() {
            return this.af;
        }

        public Builder setType(CharSequence charSequence) {
            validate(fields()[0], charSequence);
            this.af = charSequence;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasType() {
            return fieldSetFlags()[0];
        }

        public Builder clearType() {
            this.af = null;
            fieldSetFlags()[0] = false;
            return this;
        }

        public Map<CharSequence, CharSequence> getParams() {
            return this.ag;
        }

        public Builder setParams(Map<CharSequence, CharSequence> map) {
            validate(fields()[1], map);
            this.ag = map;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasParams() {
            return fieldSetFlags()[1];
        }

        public Builder clearParams() {
            this.ag = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        public Long getTimeOffset() {
            return Long.valueOf(this.ah);
        }

        public Builder setTimeOffset(long j) {
            validate(fields()[2], Long.valueOf(j));
            this.ah = j;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasTimeOffset() {
            return fieldSetFlags()[2];
        }

        public Builder clearTimeOffset() {
            fieldSetFlags()[2] = false;
            return this;
        }

        @Override
        public SdkAdEvent build() {
            try {
                SdkAdEvent sdkAdEvent = new SdkAdEvent();
                sdkAdEvent.af = fieldSetFlags()[0] ? this.af : (CharSequence) defaultValue(fields()[0]);
                sdkAdEvent.ag = fieldSetFlags()[1] ? this.ag : (Map) defaultValue(fields()[1]);
                sdkAdEvent.ah = fieldSetFlags()[2] ? this.ah : ((Long) defaultValue(fields()[2])).longValue();
                return sdkAdEvent;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
