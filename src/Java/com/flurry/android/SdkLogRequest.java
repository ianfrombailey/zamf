package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.List;

class SdkLogRequest extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"SdkLogRequest\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"apiKey\",\"type\":\"string\"},{\"name\":\"adReportedIds\",\"type\":{\"type\":\"array\",\"items\":{\"type\":\"record\",\"name\":\"AdReportedId\",\"fields\":[{\"name\":\"type\",\"type\":\"int\"},{\"name\":\"id\",\"type\":\"bytes\"}]}}},{\"name\":\"sdkAdLogs\",\"type\":{\"type\":\"array\",\"items\":{\"type\":\"record\",\"name\":\"SdkAdLog\",\"fields\":[{\"name\":\"sessionId\",\"type\":\"long\"},{\"name\":\"adLogGUID\",\"type\":\"string\"},{\"name\":\"sdkAdEvents\",\"type\":{\"type\":\"array\",\"items\":{\"type\":\"record\",\"name\":\"SdkAdEvent\",\"fields\":[{\"name\":\"type\",\"type\":\"string\"},{\"name\":\"params\",\"type\":{\"type\":\"map\",\"values\":\"string\"}},{\"name\":\"timeOffset\",\"type\":\"long\"}]}}}]}}},{\"name\":\"agentTimestamp\",\"type\":\"long\"},{\"name\":\"testDevice\",\"type\":\"boolean\",\"default\":false}]}");
    public CharSequence bX;
    public List<AdReportedId> ca;
    public boolean cc;
    public List<SdkAdLog> dl;
    public long dm;

    SdkLogRequest() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return this.bX;
            case 1:
                return this.ca;
            case 2:
                return this.dl;
            case 3:
                return Long.valueOf(this.dm);
            case 4:
                return Boolean.valueOf(this.cc);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.bX = (CharSequence) obj;
                return;
            case 1:
                this.ca = (List) obj;
                return;
            case 2:
                this.dl = (List) obj;
                return;
            case 3:
                this.dm = ((Long) obj).longValue();
                return;
            case 4:
                this.cc = ((Boolean) obj).booleanValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public static Builder aa() {
        return new Builder();
    }

    public static class Builder extends SpecificRecordBuilderBase<SdkLogRequest> implements RecordBuilder<SdkLogRequest> {
        private CharSequence bX;
        private List<AdReportedId> ca;
        private boolean cc;
        private List<SdkAdLog> dl;
        private long dm;

        Builder() {
            this((byte) 0);
        }

        private Builder(byte b) {
            super(SdkLogRequest.SCHEMA$);
        }

        public CharSequence getApiKey() {
            return this.bX;
        }

        public Builder setApiKey(CharSequence charSequence) {
            validate(fields()[0], charSequence);
            this.bX = charSequence;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasApiKey() {
            return fieldSetFlags()[0];
        }

        public Builder clearApiKey() {
            this.bX = null;
            fieldSetFlags()[0] = false;
            return this;
        }

        public List<AdReportedId> getAdReportedIds() {
            return this.ca;
        }

        public Builder setAdReportedIds(List<AdReportedId> list) {
            validate(fields()[1], list);
            this.ca = list;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasAdReportedIds() {
            return fieldSetFlags()[1];
        }

        public Builder clearAdReportedIds() {
            this.ca = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        public List<SdkAdLog> getSdkAdLogs() {
            return this.dl;
        }

        public Builder setSdkAdLogs(List<SdkAdLog> list) {
            validate(fields()[2], list);
            this.dl = list;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasSdkAdLogs() {
            return fieldSetFlags()[2];
        }

        public Builder clearSdkAdLogs() {
            this.dl = null;
            fieldSetFlags()[2] = false;
            return this;
        }

        public Long getAgentTimestamp() {
            return Long.valueOf(this.dm);
        }

        public Builder setAgentTimestamp(long j) {
            validate(fields()[3], Long.valueOf(j));
            this.dm = j;
            fieldSetFlags()[3] = true;
            return this;
        }

        public boolean hasAgentTimestamp() {
            return fieldSetFlags()[3];
        }

        public Builder clearAgentTimestamp() {
            fieldSetFlags()[3] = false;
            return this;
        }

        public Boolean getTestDevice() {
            return Boolean.valueOf(this.cc);
        }

        public Builder setTestDevice(boolean z) {
            validate(fields()[4], Boolean.valueOf(z));
            this.cc = z;
            fieldSetFlags()[4] = true;
            return this;
        }

        public boolean hasTestDevice() {
            return fieldSetFlags()[4];
        }

        public Builder clearTestDevice() {
            fieldSetFlags()[4] = false;
            return this;
        }

        @Override
        public SdkLogRequest build() {
            try {
                SdkLogRequest sdkLogRequest = new SdkLogRequest();
                sdkLogRequest.bX = fieldSetFlags()[0] ? this.bX : (CharSequence) defaultValue(fields()[0]);
                sdkLogRequest.ca = fieldSetFlags()[1] ? this.ca : (List) defaultValue(fields()[1]);
                sdkLogRequest.dl = fieldSetFlags()[2] ? this.dl : (List) defaultValue(fields()[2]);
                sdkLogRequest.dm = fieldSetFlags()[3] ? this.dm : ((Long) defaultValue(fields()[3])).longValue();
                sdkLogRequest.cc = fieldSetFlags()[4] ? this.cc : ((Boolean) defaultValue(fields()[4])).booleanValue();
                return sdkLogRequest;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
