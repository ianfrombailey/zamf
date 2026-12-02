package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;

class AdViewContainer extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"AdViewContainer\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"viewWidth\",\"type\":\"int\",\"default\":0},{\"name\":\"viewHeight\",\"type\":\"int\",\"default\":0},{\"name\":\"screenWidth\",\"type\":\"int\",\"default\":0},{\"name\":\"screenHeight\",\"type\":\"int\",\"default\":0}]}");
    public int ai;
    public int aj;
    public int ak;
    public int al;

    AdViewContainer() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return Integer.valueOf(this.ai);
            case 1:
                return Integer.valueOf(this.aj);
            case 2:
                return Integer.valueOf(this.ak);
            case 3:
                return Integer.valueOf(this.al);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.ai = ((Integer) obj).intValue();
                return;
            case 1:
                this.aj = ((Integer) obj).intValue();
                return;
            case 2:
                this.ak = ((Integer) obj).intValue();
                return;
            case 3:
                this.al = ((Integer) obj).intValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public static Builder A() {
        return new Builder();
    }

    public static class Builder extends SpecificRecordBuilderBase<AdViewContainer> implements RecordBuilder<AdViewContainer> {
        private int ai;
        private int aj;
        private int ak;
        private int al;

        Builder() {
            this((byte) 0);
        }

        private Builder(byte b) {
            super(AdViewContainer.SCHEMA$);
        }

        public Integer getViewWidth() {
            return Integer.valueOf(this.ai);
        }

        public Builder setViewWidth(int i) {
            validate(fields()[0], Integer.valueOf(i));
            this.ai = i;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasViewWidth() {
            return fieldSetFlags()[0];
        }

        public Builder clearViewWidth() {
            fieldSetFlags()[0] = false;
            return this;
        }

        public Integer getViewHeight() {
            return Integer.valueOf(this.aj);
        }

        public Builder setViewHeight(int i) {
            validate(fields()[1], Integer.valueOf(i));
            this.aj = i;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasViewHeight() {
            return fieldSetFlags()[1];
        }

        public Builder clearViewHeight() {
            fieldSetFlags()[1] = false;
            return this;
        }

        public Integer getScreenWidth() {
            return Integer.valueOf(this.ak);
        }

        public Builder setScreenWidth(int i) {
            validate(fields()[2], Integer.valueOf(i));
            this.ak = i;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasScreenWidth() {
            return fieldSetFlags()[2];
        }

        public Builder clearScreenWidth() {
            fieldSetFlags()[2] = false;
            return this;
        }

        public Integer getScreenHeight() {
            return Integer.valueOf(this.al);
        }

        public Builder setScreenHeight(int i) {
            validate(fields()[3], Integer.valueOf(i));
            this.al = i;
            fieldSetFlags()[3] = true;
            return this;
        }

        public boolean hasScreenHeight() {
            return fieldSetFlags()[3];
        }

        public Builder clearScreenHeight() {
            fieldSetFlags()[3] = false;
            return this;
        }

        @Override
        public AdViewContainer build() {
            try {
                AdViewContainer adViewContainer = new AdViewContainer();
                adViewContainer.ai = fieldSetFlags()[0] ? this.ai : ((Integer) defaultValue(fields()[0])).intValue();
                adViewContainer.aj = fieldSetFlags()[1] ? this.aj : ((Integer) defaultValue(fields()[1])).intValue();
                adViewContainer.ak = fieldSetFlags()[2] ? this.ak : ((Integer) defaultValue(fields()[2])).intValue();
                adViewContainer.al = fieldSetFlags()[3] ? this.al : ((Integer) defaultValue(fields()[3])).intValue();
                return adViewContainer;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
