package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;

class Location extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"Location\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"lat\",\"type\":\"float\",\"default\":0.0},{\"name\":\"lon\",\"type\":\"float\",\"default\":0.0}]}");
    public float eY;
    public float eZ;

    Location() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return Float.valueOf(this.eY);
            case 1:
                return Float.valueOf(this.eZ);
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.eY = ((Float) obj).floatValue();
                return;
            case 1:
                this.eZ = ((Float) obj).floatValue();
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public static Builder as() {
        return new Builder();
    }

    public static class Builder extends SpecificRecordBuilderBase<Location> implements RecordBuilder<Location> {
        private float eY;
        private float eZ;

        Builder() {
            this((byte) 0);
        }

        private Builder(byte b) {
            super(Location.SCHEMA$);
        }

        public Float getLat() {
            return Float.valueOf(this.eY);
        }

        public Builder setLat(float f) {
            validate(fields()[0], Float.valueOf(f));
            this.eY = f;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasLat() {
            return fieldSetFlags()[0];
        }

        public Builder clearLat() {
            fieldSetFlags()[0] = false;
            return this;
        }

        public Float getLon() {
            return Float.valueOf(this.eZ);
        }

        public Builder setLon(float f) {
            validate(fields()[1], Float.valueOf(f));
            this.eZ = f;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasLon() {
            return fieldSetFlags()[1];
        }

        public Builder clearLon() {
            fieldSetFlags()[1] = false;
            return this;
        }

        @Override
        public Location build() {
            try {
                Location location = new Location();
                location.eY = fieldSetFlags()[0] ? this.eY : ((Float) defaultValue(fields()[0])).floatValue();
                location.eZ = fieldSetFlags()[1] ? this.eZ : ((Float) defaultValue(fields()[1])).floatValue();
                return location;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
