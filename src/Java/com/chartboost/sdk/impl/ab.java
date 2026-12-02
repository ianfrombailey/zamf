package com.chartboost.sdk.impl;

import java.util.Iterator;

class ab extends aa {
    private bd<af> a = new bd<>();

    ab() {
    }

    void a(Class cls, af afVar) {
        this.a.a(cls, afVar);
    }

    @Override
    public void a(Object obj, StringBuilder sb) {
        Object objA = x.a(obj);
        if (objA == null) {
            sb.append(" null ");
            return;
        }
        af afVarA = null;
        Iterator<Class<?>> it = bd.a((Class) objA.getClass()).iterator();
        while (it.hasNext()) {
            afVarA = this.a.a((Object) it.next());
            if (afVarA != null) {
                break;
            }
        }
        if (afVarA == null && objA.getClass().isArray()) {
            afVarA = this.a.a((Object) Object[].class);
        }
        if (afVarA == null) {
            throw new RuntimeException("json can't serialize type : " + objA.getClass());
        }
        afVarA.a(objA, sb);
    }
}
