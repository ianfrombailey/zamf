package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;

class FrequencyCapInfo extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"FrequencyCapInfo\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"idHash\",\"type\":\"string\",\"default\":\"null\"},{\"name\":\"serveTime\",\"type\":\"long\"},{\"name\":\"expirationTime\",\"type\":\"long\"},{\"name\":\"views\",\"type\":\"int\"},{\"name\":\"newCap\",\"type\":\"int\"},{\"name\":\"previousCap\",\"type\":\"int\"},{\"name\":\"previousCapType\",\"type\":\"int\"}]}");
    public CharSequence W;
    public long X;
    public int Y;
    public int Z;
    public int aa;
    public long ab;
    public int df;

    FrequencyCapInfo() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return this.W;
            case 1:
                return Long.valueOf(this.X);
            case 2:
                return Long.valueOf(this.ab);
            case 3:
                return Integer.valueOf(this.df);
            case 4:
                return Integer.valueOf(this.Y);
            case 5:
                return Integer.valueOf(this.Z);
            case 6:
                return Integer.valueOf(this.aa);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.W = (CharSequence) obj;
                return;
            case 1:
                this.X = ((Long) obj).longValue();
                return;
            case 2:
                this.ab = ((Long) obj).longValue();
                return;
            case 3:
                this.df = ((Integer) obj).intValue();
                return;
            case 4:
                this.Y = ((Integer) obj).intValue();
                return;
            case 5:
                this.Z = ((Integer) obj).intValue();
                return;
            case 6:
                this.aa = ((Integer) obj).intValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public static Builder ak() {
        return new Builder();
    }

    public static class Builder extends SpecificRecordBuilderBase<FrequencyCapInfo> implements RecordBuilder<FrequencyCapInfo> {
        private CharSequence W;
        private long X;
        private int Y;
        private int Z;
        private int aa;
        private long ab;
        private int df;

        Builder() {
            this((byte) 0);
        }

        private Builder(byte b) {
            super(FrequencyCapInfo.SCHEMA$);
        }

        public CharSequence getIdHash() {
            return this.W;
        }

        public Builder setIdHash(CharSequence charSequence) {
            validate(fields()[0], charSequence);
            this.W = charSequence;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasIdHash() {
            return fieldSetFlags()[0];
        }

        public Builder clearIdHash() {
            this.W = null;
            fieldSetFlags()[0] = false;
            return this;
        }

        public Long getServeTime() {
            return Long.valueOf(this.X);
        }

        public Builder setServeTime(long j) {
            validate(fields()[1], Long.valueOf(j));
            this.X = j;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasServeTime() {
            return fieldSetFlags()[1];
        }

        public Builder clearServeTime() {
            fieldSetFlags()[1] = false;
            return this;
        }

        public Long getExpirationTime() {
            return Long.valueOf(this.ab);
        }

        public Builder setExpirationTime(long j) {
            validate(fields()[2], Long.valueOf(j));
            this.ab = j;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasExpirationTime() {
            return fieldSetFlags()[2];
        }

        public Builder clearExpirationTime() {
            fieldSetFlags()[2] = false;
            return this;
        }

        public Integer getViews() {
            return Integer.valueOf(this.df);
        }

        public Builder setViews(int i) {
            validate(fields()[3], Integer.valueOf(i));
            this.df = i;
            fieldSetFlags()[3] = true;
            return this;
        }

        public boolean hasViews() {
            return fieldSetFlags()[3];
        }

        public Builder clearViews() {
            fieldSetFlags()[3] = false;
            return this;
        }

        public Integer getNewCap() {
            return Integer.valueOf(this.Y);
        }

        public Builder setNewCap(int i) {
            validate(fields()[4], Integer.valueOf(i));
            this.Y = i;
            fieldSetFlags()[4] = true;
            return this;
        }

        public boolean hasNewCap() {
            return fieldSetFlags()[4];
        }

        public Builder clearNewCap() {
            fieldSetFlags()[4] = false;
            return this;
        }

        public Integer getPreviousCap() {
            return Integer.valueOf(this.Z);
        }

        public Builder setPreviousCap(int i) {
            validate(fields()[5], Integer.valueOf(i));
            this.Z = i;
            fieldSetFlags()[5] = true;
            return this;
        }

        public boolean hasPreviousCap() {
            return fieldSetFlags()[5];
        }

        public Builder clearPreviousCap() {
            fieldSetFlags()[5] = false;
            return this;
        }

        public Integer getPreviousCapType() {
            return Integer.valueOf(this.aa);
        }

        public Builder setPreviousCapType(int i) {
            validate(fields()[6], Integer.valueOf(i));
            this.aa = i;
            fieldSetFlags()[6] = true;
            return this;
        }

        public boolean hasPreviousCapType() {
            return fieldSetFlags()[6];
        }

        public Builder clearPreviousCapType() {
            fieldSetFlags()[6] = false;
            return this;
        }

        @Override
        public FrequencyCapInfo build() {
            try {
                FrequencyCapInfo frequencyCapInfo = new FrequencyCapInfo();
                frequencyCapInfo.W = fieldSetFlags()[0] ? this.W : (CharSequence) defaultValue(fields()[0]);
                frequencyCapInfo.X = fieldSetFlags()[1] ? this.X : ((Long) defaultValue(fields()[1])).longValue();
                frequencyCapInfo.ab = fieldSetFlags()[2] ? this.ab : ((Long) defaultValue(fields()[2])).longValue();
                frequencyCapInfo.df = fieldSetFlags()[3] ? this.df : ((Integer) defaultValue(fields()[3])).intValue();
                frequencyCapInfo.Y = fieldSetFlags()[4] ? this.Y : ((Integer) defaultValue(fields()[4])).intValue();
                frequencyCapInfo.Z = fieldSetFlags()[5] ? this.Z : ((Integer) defaultValue(fields()[5])).intValue();
                frequencyCapInfo.aa = fieldSetFlags()[6] ? this.aa : ((Integer) defaultValue(fields()[6])).intValue();
                return frequencyCapInfo;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
