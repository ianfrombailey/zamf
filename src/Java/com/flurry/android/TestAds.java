package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;

class TestAds extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"TestAds\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"adspacePlacement\",\"type\":\"int\",\"default\":0}]}");
    public int ew;

    TestAds() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return Integer.valueOf(this.ew);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.ew = ((Integer) obj).intValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public static Builder al() {
        return new Builder();
    }

    public static class Builder extends SpecificRecordBuilderBase<TestAds> implements RecordBuilder<TestAds> {
        private int ew;

        Builder() {
            this((byte) 0);
        }

        private Builder(byte b) {
            super(TestAds.SCHEMA$);
        }

        public Integer getAdspacePlacement() {
            return Integer.valueOf(this.ew);
        }

        public Builder setAdspacePlacement(int i) {
            validate(fields()[0], Integer.valueOf(i));
            this.ew = i;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasAdspacePlacement() {
            return fieldSetFlags()[0];
        }

        public Builder clearAdspacePlacement() {
            fieldSetFlags()[0] = false;
            return this;
        }

        @Override
        public TestAds build() {
            try {
                TestAds testAds = new TestAds();
                testAds.ew = fieldSetFlags()[0] ? this.ew : ((Integer) defaultValue(fields()[0])).intValue();
                return testAds;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
