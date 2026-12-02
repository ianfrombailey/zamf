package com.google.android.gms.plus.model.people;

import com.google.android.gms.common.data.DataBuffer;
import com.google.android.gms.internal.es;
import com.google.android.gms.internal.k;

public final class PersonBuffer extends DataBuffer<Person> {
    public PersonBuffer(k dataHolder) {
        super(dataHolder);
    }

    @Override
    public Person get(int position) {
        return new es(this.O, position);
    }

}
