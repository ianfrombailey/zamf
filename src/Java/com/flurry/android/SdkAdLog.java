package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.List;

class SdkAdLog extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"SdkAdLog\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"sessionId\",\"type\":\"long\"},{\"name\":\"adLogGUID\",\"type\":\"string\"},{\"name\":\"sdkAdEvents\",\"type\":{\"type\":\"array\",\"items\":{\"type\":\"record\",\"name\":\"SdkAdEvent\",\"fields\":[{\"name\":\"type\",\"type\":\"string\"},{\"name\":\"params\",\"type\":{\"type\":\"map\",\"values\":\"string\"}},{\"name\":\"timeOffset\",\"type\":\"long\"}]}}}]}");
    public long bU;
    public CharSequence bV;
    public List<SdkAdEvent> bW;

    SdkAdLog() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return Long.valueOf(this.bU);
            case 1:
                return this.bV;
            case 2:
                return this.bW;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.bU = ((Long) obj).longValue();
                return;
            case 1:
                this.bV = (CharSequence) obj;
                return;
            case 2:
                this.bW = (List) obj;
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public final void b(Long l) {
        this.bU = l.longValue();
    }

    public final void c(CharSequence charSequence) {
        this.bV = charSequence;
    }

    public final void g(List<SdkAdEvent> list) {
        this.bW = list;
    }

    public static class Builder extends SpecificRecordBuilderBase<SdkAdLog> implements RecordBuilder<SdkAdLog> {
        private long bU;
        private CharSequence bV;
        private List<SdkAdEvent> bW;

        private Builder() {
            super(SdkAdLog.SCHEMA$);
        }

        public Long getSessionId() {
            return Long.valueOf(this.bU);
        }

        public Builder setSessionId(long j) {
            validate(fields()[0], Long.valueOf(j));
            this.bU = j;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasSessionId() {
            return fieldSetFlags()[0];
        }

        public Builder clearSessionId() {
            fieldSetFlags()[0] = false;
            return this;
        }

        public CharSequence getAdLogGUID() {
            return this.bV;
        }

        public Builder setAdLogGUID(CharSequence charSequence) {
            validate(fields()[1], charSequence);
            this.bV = charSequence;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasAdLogGUID() {
            return fieldSetFlags()[1];
        }

        public Builder clearAdLogGUID() {
            this.bV = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        public List<SdkAdEvent> getSdkAdEvents() {
            return this.bW;
        }

        public Builder setSdkAdEvents(List<SdkAdEvent> list) {
            validate(fields()[2], list);
            this.bW = list;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasSdkAdEvents() {
            return fieldSetFlags()[2];
        }

        public Builder clearSdkAdEvents() {
            this.bW = null;
            fieldSetFlags()[2] = false;
            return this;
        }

        @Override
        public SdkAdLog build() {
            try {
                SdkAdLog sdkAdLog = new SdkAdLog();
                sdkAdLog.bU = fieldSetFlags()[0] ? this.bU : ((Long) defaultValue(fields()[0])).longValue();
                sdkAdLog.bV = fieldSetFlags()[1] ? this.bV : (CharSequence) defaultValue(fields()[1]);
                sdkAdLog.bW = fieldSetFlags()[2] ? this.bW : (List) defaultValue(fields()[2]);
                return sdkAdLog;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
