package com.flurry.android;

import com.flurry.org.apache.avro.AvroRuntimeException;
import com.flurry.org.apache.avro.Schema;
import com.flurry.org.apache.avro.data.RecordBuilder;
import com.flurry.org.apache.avro.specific.SpecificRecord;
import com.flurry.org.apache.avro.specific.SpecificRecordBase;
import com.flurry.org.apache.avro.specific.SpecificRecordBuilderBase;
import java.util.List;

class AdFrame extends SpecificRecordBase implements SpecificRecord {
    public static final Schema SCHEMA$ = new Schema.Parser().parse("{\"type\":\"record\",\"name\":\"AdFrame\",\"namespace\":\"com.flurry.android\",\"fields\":[{\"name\":\"binding\",\"type\":\"int\"},{\"name\":\"display\",\"type\":\"string\"},{\"name\":\"content\",\"type\":\"string\"},{\"name\":\"adSpaceLayout\",\"type\":{\"type\":\"record\",\"name\":\"AdSpaceLayout\",\"fields\":[{\"name\":\"adWidth\",\"type\":\"int\"},{\"name\":\"adHeight\",\"type\":\"int\"},{\"name\":\"fix\",\"type\":\"string\"},{\"name\":\"format\",\"type\":\"string\"},{\"name\":\"alignment\",\"type\":\"string\"}]}},{\"name\":\"callbacks\",\"type\":{\"type\":\"array\",\"items\":{\"type\":\"record\",\"name\":\"Callback\",\"fields\":[{\"name\":\"event\",\"type\":\"string\"},{\"name\":\"actions\",\"type\":{\"type\":\"array\",\"items\":\"string\"}}]}}},{\"name\":\"adGuid\",\"type\":\"string\"}]}");
    public int p;
    public CharSequence q;
    public CharSequence r;
    public AdSpaceLayout s;
    public List<Callback> t;
    public CharSequence u;

    AdFrame() {
    }

    @Override
    public Schema getSchema() {
        return SCHEMA$;
    }

    @Override
    public Object get(int i) {
        switch (i) {
            case 0:
                return Integer.valueOf(this.p);
            case 1:
                return this.q;
            case 2:
                return this.r;
            case 3:
                return this.s;
            case 4:
                return this.t;
            case 5:
                return this.u;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    @Override
    public void put(int i, Object obj) {
        switch (i) {
            case 0:
                this.p = ((Integer) obj).intValue();
                return;
            case 1:
                this.q = (CharSequence) obj;
                return;
            case 2:
                this.r = (CharSequence) obj;
                return;
            case 3:
                this.s = (AdSpaceLayout) obj;
                return;
            case 4:
                this.t = (List) obj;
                return;
            case 5:
                this.u = (CharSequence) obj;
                return;
            default:
                throw new AvroRuntimeException("Bad index");
        }
    }

    public final Integer getBinding() {
        return Integer.valueOf(this.p);
    }

    public final CharSequence getDisplay() {
        return this.q;
    }

    public final CharSequence getContent() {
        return this.r;
    }

    public final AdSpaceLayout getAdSpaceLayout() {
        return this.s;
    }

    public final List<Callback> getCallbacks() {
        return this.t;
    }

    public final CharSequence getAdGuid() {
        return this.u;
    }

    public static class Builder extends SpecificRecordBuilderBase<AdFrame> implements RecordBuilder<AdFrame> {
        private int p;
        private CharSequence q;
        private CharSequence r;
        private AdSpaceLayout s;
        private List<Callback> t;
        private CharSequence u;

        private Builder() {
            super(AdFrame.SCHEMA$);
        }

        public Integer getBinding() {
            return Integer.valueOf(this.p);
        }

        public Builder setBinding(int i) {
            validate(fields()[0], Integer.valueOf(i));
            this.p = i;
            fieldSetFlags()[0] = true;
            return this;
        }

        public boolean hasBinding() {
            return fieldSetFlags()[0];
        }

        public Builder clearBinding() {
            fieldSetFlags()[0] = false;
            return this;
        }

        public CharSequence getDisplay() {
            return this.q;
        }

        public Builder setDisplay(CharSequence charSequence) {
            validate(fields()[1], charSequence);
            this.q = charSequence;
            fieldSetFlags()[1] = true;
            return this;
        }

        public boolean hasDisplay() {
            return fieldSetFlags()[1];
        }

        public Builder clearDisplay() {
            this.q = null;
            fieldSetFlags()[1] = false;
            return this;
        }

        public CharSequence getContent() {
            return this.r;
        }

        public Builder setContent(CharSequence charSequence) {
            validate(fields()[2], charSequence);
            this.r = charSequence;
            fieldSetFlags()[2] = true;
            return this;
        }

        public boolean hasContent() {
            return fieldSetFlags()[2];
        }

        public Builder clearContent() {
            this.r = null;
            fieldSetFlags()[2] = false;
            return this;
        }

        public AdSpaceLayout getAdSpaceLayout() {
            return this.s;
        }

        public Builder setAdSpaceLayout(AdSpaceLayout adSpaceLayout) {
            validate(fields()[3], adSpaceLayout);
            this.s = adSpaceLayout;
            fieldSetFlags()[3] = true;
            return this;
        }

        public boolean hasAdSpaceLayout() {
            return fieldSetFlags()[3];
        }

        public Builder clearAdSpaceLayout() {
            this.s = null;
            fieldSetFlags()[3] = false;
            return this;
        }

        public List<Callback> getCallbacks() {
            return this.t;
        }

        public Builder setCallbacks(List<Callback> list) {
            validate(fields()[4], list);
            this.t = list;
            fieldSetFlags()[4] = true;
            return this;
        }

        public boolean hasCallbacks() {
            return fieldSetFlags()[4];
        }

        public Builder clearCallbacks() {
            this.t = null;
            fieldSetFlags()[4] = false;
            return this;
        }

        public CharSequence getAdGuid() {
            return this.u;
        }

        public Builder setAdGuid(CharSequence charSequence) {
            validate(fields()[5], charSequence);
            this.u = charSequence;
            fieldSetFlags()[5] = true;
            return this;
        }

        public boolean hasAdGuid() {
            return fieldSetFlags()[5];
        }

        public Builder clearAdGuid() {
            this.u = null;
            fieldSetFlags()[5] = false;
            return this;
        }

        @Override
        public AdFrame build() {
            try {
                AdFrame adFrame = new AdFrame();
                adFrame.p = fieldSetFlags()[0] ? this.p : ((Integer) defaultValue(fields()[0])).intValue();
                adFrame.q = fieldSetFlags()[1] ? this.q : (CharSequence) defaultValue(fields()[1]);
                adFrame.r = fieldSetFlags()[2] ? this.r : (CharSequence) defaultValue(fields()[2]);
                adFrame.s = fieldSetFlags()[3] ? this.s : (AdSpaceLayout) defaultValue(fields()[3]);
                adFrame.t = fieldSetFlags()[4] ? this.t : (List) defaultValue(fields()[4]);
                adFrame.u = fieldSetFlags()[5] ? this.u : (CharSequence) defaultValue(fields()[5]);
                return adFrame;
            } catch (Exception e) {
                throw new AvroRuntimeException(e);
            }
        }
    }
}
