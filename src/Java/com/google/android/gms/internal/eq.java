package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.plus.model.people.Person;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Set;

public final class eq extends an implements ae, Person {
    public static final er CREATOR = new er();
    private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
    private final int T;
    private String bm;
    private String hE;
    private final Set<Integer> hS;
    private String iT;
    private a iU;
    private String iV;
    private String iW;
    private int iX;
    private b iY;
    private String iZ;
    private String iw;
    private List<c> ja;
    private String jb;
    private int jc;
    private boolean jd;
    private d je;
    private boolean jf;
    private String jg;
    private e jh;
    private String ji;
    private int jj;
    private List<g> jk;
    private List<h> jl;
    private int jm;
    private int jn;
    private String jo;
    private List<i> jp;
    private boolean jq;

    public static final class a extends an implements ae, Person.AgeRange {
        public static final ei CREATOR = new ei();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private final Set<Integer> hS;
        private int jr;
        private int js;

        static {
            hR.put("max", an.a.c("max", 2));
            hR.put("min", an.a.c("min", 3));
        }

        public a() {
            this.T = 1;
            this.hS = new HashSet();
        }

        a(Set<Integer> set, int i, int i2, int i3) {
            this.hS = set;
            this.T = i;
            this.jr = i2;
            this.js = i3;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return Integer.valueOf(this.jr);
                case 3:
                    return Integer.valueOf(this.js);
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public eq.a cd() {
            return this;
        }

        @Override
        public int describeContents() {
            ei eiVar = CREATOR;
            return 0;
        }

        @Override
        public Object freeze() {
            return cd();
        }

        @Override
        public int getMax() {
            return this.jr;
        }

        @Override
        public int getMin() {
            return this.js;
        }

        @Override
        public boolean hasMax() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasMin() {
            return this.hS.contains(3);
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            ei eiVar = CREATOR;
            ei.a(this, out, flags);
        }
    }

    public static final class b extends an implements ae, Person.Cover {
        public static final ej CREATOR = new ej();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private final Set<Integer> hS;
        private a jt;
        private eq$b$b ju;
        private int jv;

        public static final class a extends an implements ae, Person.Cover.CoverInfo {
            public static final ek CREATOR = new ek();
            private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
            private final int T;
            private final Set<Integer> hS;
            private int jw;
            private int jx;

            static {
                hR.put("leftImageOffset", an.a.c("leftImageOffset", 2));
                hR.put("topImageOffset", an.a.c("topImageOffset", 3));
            }

            public a() {
                this.T = 1;
                this.hS = new HashSet();
            }

            a(Set<Integer> set, int i, int i2, int i3) {
                this.hS = set;
                this.T = i;
                this.jw = i2;
                this.jx = i3;
            }

            @Override
            public HashMap<String, an.a<?, ?>> G() {
                return hR;
            }

            @Override
            protected boolean a(an.a aVar) {
                return this.hS.contains(Integer.valueOf(aVar.N()));
            }

            @Override
            protected Object b(an.a aVar) {
                switch (aVar.N()) {
                    case 2:
                        return Integer.valueOf(this.jw);
                    case 3:
                        return Integer.valueOf(this.jx);
                    default:
                        throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
                }
            }

            Set<Integer> by() {
                return this.hS;
            }

            public eq.b.a ch() {
                return this;
            }

            @Override
            public int describeContents() {
                ek ekVar = CREATOR;
                return 0;
            }

            public boolean equals(Object obj) {
                if (!(obj instanceof eq.b.a)) {
                    return false;
                }
                if (this == obj) {
                    return true;
                }
                eq.b.a aVar = (eq.b.a) obj;
                for (an.a<?, ?> aVar2 : hR.values()) {
                    if (a(aVar2)) {
                        if (!aVar.a(aVar2) || !b(aVar2).equals(aVar.b(aVar2))) {
                            return false;
                        }
                    } else if (aVar.a(aVar2)) {
                        return false;
                    }
                }
                return true;
            }

            @Override
            public Object freeze() {
                return ch();
            }

            @Override
            public int getLeftImageOffset() {
                return this.jw;
            }

            @Override
            public int getTopImageOffset() {
                return this.jx;
            }

            @Override
            public boolean hasLeftImageOffset() {
                return this.hS.contains(2);
            }

            @Override
            public boolean hasTopImageOffset() {
                return this.hS.contains(3);
            }

            public int hashCode() {
                int iHashCode = 0;
                Iterator<an.a<?, ?>> it = hR.values().iterator();
                while (true) {
                    int i = iHashCode;
                    if (!it.hasNext()) {
                        return i;
                    }
                    an.a<?, ?> next = it.next();
                    if (a(next)) {
                        iHashCode = b(next).hashCode() + i + next.N();
                    } else {
                        iHashCode = i;
                    }
                }
            }

            @Override
            protected Object j(String str) {
                return null;
            }

            @Override
            protected boolean k(String str) {
                return false;
            }

            int u() {
                return this.T;
            }

            @Override
            public void writeToParcel(Parcel out, int flags) {
                ek ekVar = CREATOR;
                ek.a(this, out, flags);
            }
        }

        static {
            hR.put("coverInfo", an.a.a("coverInfo", 2, a.class));
            hR.put("coverPhoto", an.a.a("coverPhoto", 3, eq$b$b.class));
            hR.put("layout", an.a.a("layout", 4, new ak().b("banner", 0), false));
        }

        public b() {
            this.T = 1;
            this.hS = new HashSet();
        }

        b(Set<Integer> set, int i, a aVar, eq$b$b c0038b, int i2) {
            this.hS = set;
            this.T = i;
            this.jt = aVar;
            this.ju = c0038b;
            this.jv = i2;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return this.jt;
                case 3:
                    return this.ju;
                case 4:
                    return Integer.valueOf(this.jv);
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        a ce() {
            return this.jt;
        }

        eq$b$b cf() {
            return this.ju;
        }

        public eq.b cg() {
            return this;
        }

        @Override
        public int describeContents() {
            ej ejVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof eq.b)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            eq.b bVar = (eq.b) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!bVar.a(aVar) || !b(aVar).equals(bVar.b(aVar))) {
                        return false;
                    }
                } else if (bVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return cg();
        }

        @Override
        public Person.Cover.CoverInfo getCoverInfo() {
            return this.jt;
        }

        @Override
        public Person.Cover.CoverPhoto getCoverPhoto() {
            return this.ju;
        }

        @Override
        public int getLayout() {
            return this.jv;
        }

        @Override
        public boolean hasCoverInfo() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasCoverPhoto() {
            return this.hS.contains(3);
        }

        @Override
        public boolean hasLayout() {
            return this.hS.contains(4);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            ej ejVar = CREATOR;
            ej.a(this, out, flags);
        }
    }

    public static final class c extends an implements ae, Person.Emails {
        public static final em CREATOR = new em();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private int bi;
        private final Set<Integer> hS;
        private boolean jy;
        private String mValue;

        static {
            hR.put("primary", an.a.e("primary", 2));
            hR.put("type", an.a.a("type", 3, new ak().b("home", 0).b("work", 1).b("other", 2), false));
            hR.put("value", an.a.f("value", 4));
        }

        public c() {
            this.T = 1;
            this.hS = new HashSet();
        }

        c(Set<Integer> set, int i, boolean z, int i2, String str) {
            this.hS = set;
            this.T = i;
            this.jy = z;
            this.bi = i2;
            this.mValue = str;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return Boolean.valueOf(this.jy);
                case 3:
                    return Integer.valueOf(this.bi);
                case 4:
                    return this.mValue;
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public c cj() {
            return this;
        }

        @Override
        public int describeContents() {
            em emVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof c)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            c cVar = (c) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!cVar.a(aVar) || !b(aVar).equals(cVar.b(aVar))) {
                        return false;
                    }
                } else if (cVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return cj();
        }

        @Override
        public int getType() {
            return this.bi;
        }

        @Override
        public String getValue() {
            return this.mValue;
        }

        @Override
        public boolean hasPrimary() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasType() {
            return this.hS.contains(3);
        }

        @Override
        public boolean hasValue() {
            return this.hS.contains(4);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        public boolean isPrimary() {
            return this.jy;
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            em emVar = CREATOR;
            em.a(this, out, flags);
        }
    }

    public static final class d extends an implements ae, Person.Image {
        public static final en CREATOR = new en();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private String hE;
        private final Set<Integer> hS;

        static {
            hR.put("url", an.a.f("url", 2));
        }

        public d() {
            this.T = 1;
            this.hS = new HashSet();
        }

        public d(String str) {
            this.hS = new HashSet();
            this.T = 1;
            this.hE = str;
            this.hS.add(2);
        }

        d(Set<Integer> set, int i, String str) {
            this.hS = set;
            this.T = i;
            this.hE = str;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return this.hE;
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public d ck() {
            return this;
        }

        @Override
        public int describeContents() {
            en enVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof d)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            d dVar = (d) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!dVar.a(aVar) || !b(aVar).equals(dVar.b(aVar))) {
                        return false;
                    }
                } else if (dVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return ck();
        }

        @Override
        public String getUrl() {
            return this.hE;
        }

        @Override
        public boolean hasUrl() {
            return this.hS.contains(2);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            en enVar = CREATOR;
            en.a(this, out, flags);
        }
    }

    public static final class e extends an implements ae, Person.Name {
        public static final eo CREATOR = new eo();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private final Set<Integer> hS;
        private String ir;
        private String iu;
        private String jA;
        private String jB;
        private String jC;
        private String jz;

        static {
            hR.put("familyName", an.a.f("familyName", 2));
            hR.put("formatted", an.a.f("formatted", 3));
            hR.put("givenName", an.a.f("givenName", 4));
            hR.put("honorificPrefix", an.a.f("honorificPrefix", 5));
            hR.put("honorificSuffix", an.a.f("honorificSuffix", 6));
            hR.put("middleName", an.a.f("middleName", 7));
        }

        public e() {
            this.T = 1;
            this.hS = new HashSet();
        }

        e(Set<Integer> set, int i, String str, String str2, String str3, String str4, String str5, String str6) {
            this.hS = set;
            this.T = i;
            this.ir = str;
            this.jz = str2;
            this.iu = str3;
            this.jA = str4;
            this.jB = str5;
            this.jC = str6;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return this.ir;
                case 3:
                    return this.jz;
                case 4:
                    return this.iu;
                case 5:
                    return this.jA;
                case 6:
                    return this.jB;
                case 7:
                    return this.jC;
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public e cl() {
            return this;
        }

        @Override
        public int describeContents() {
            eo eoVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof e)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            e eVar = (e) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!eVar.a(aVar) || !b(aVar).equals(eVar.b(aVar))) {
                        return false;
                    }
                } else if (eVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return cl();
        }

        @Override
        public String getFamilyName() {
            return this.ir;
        }

        @Override
        public String getFormatted() {
            return this.jz;
        }

        @Override
        public String getGivenName() {
            return this.iu;
        }

        @Override
        public String getHonorificPrefix() {
            return this.jA;
        }

        @Override
        public String getHonorificSuffix() {
            return this.jB;
        }

        @Override
        public String getMiddleName() {
            return this.jC;
        }

        @Override
        public boolean hasFamilyName() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasFormatted() {
            return this.hS.contains(3);
        }

        @Override
        public boolean hasGivenName() {
            return this.hS.contains(4);
        }

        @Override
        public boolean hasHonorificPrefix() {
            return this.hS.contains(5);
        }

        @Override
        public boolean hasHonorificSuffix() {
            return this.hS.contains(6);
        }

        @Override
        public boolean hasMiddleName() {
            return this.hS.contains(7);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            eo eoVar = CREATOR;
            eo.a(this, out, flags);
        }
    }

    public static class f {
        public static int C(String str) {
            if (str.equals("person")) {
                return 0;
            }
            if (str.equals("page")) {
                return 1;
            }
            throw new IllegalArgumentException("Unknown objectType string: " + str);
        }
    }

    public static final class g extends an implements ae, Person.Organizations {
        public static final ep CREATOR = new ep();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private int bi;
        private String ch;
        private String gl;
        private final Set<Integer> hS;
        private String iH;
        private String iq;
        private String jD;
        private String jE;
        private boolean jy;
        private String mName;

        static {
            hR.put("department", an.a.f("department", 2));
            hR.put("description", an.a.f("description", 3));
            hR.put("endDate", an.a.f("endDate", 4));
            hR.put("location", an.a.f("location", 5));
            hR.put("name", an.a.f("name", 6));
            hR.put("primary", an.a.e("primary", 7));
            hR.put("startDate", an.a.f("startDate", 8));
            hR.put("title", an.a.f("title", 9));
            hR.put("type", an.a.a("type", 10, new ak().b("work", 0).b("school", 1), false));
        }

        public g() {
            this.T = 1;
            this.hS = new HashSet();
        }

        g(Set<Integer> set, int i, String str, String str2, String str3, String str4, String str5, boolean z, String str6, String str7, int i2) {
            this.hS = set;
            this.T = i;
            this.jD = str;
            this.ch = str2;
            this.iq = str3;
            this.jE = str4;
            this.mName = str5;
            this.jy = z;
            this.iH = str6;
            this.gl = str7;
            this.bi = i2;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return this.jD;
                case 3:
                    return this.ch;
                case 4:
                    return this.iq;
                case 5:
                    return this.jE;
                case 6:
                    return this.mName;
                case 7:
                    return Boolean.valueOf(this.jy);
                case 8:
                    return this.iH;
                case 9:
                    return this.gl;
                case 10:
                    return Integer.valueOf(this.bi);
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public g cm() {
            return this;
        }

        @Override
        public int describeContents() {
            ep epVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof g)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            g gVar = (g) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!gVar.a(aVar) || !b(aVar).equals(gVar.b(aVar))) {
                        return false;
                    }
                } else if (gVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return cm();
        }

        @Override
        public String getDepartment() {
            return this.jD;
        }

        @Override
        public String getDescription() {
            return this.ch;
        }

        @Override
        public String getEndDate() {
            return this.iq;
        }

        @Override
        public String getLocation() {
            return this.jE;
        }

        @Override
        public String getName() {
            return this.mName;
        }

        @Override
        public String getStartDate() {
            return this.iH;
        }

        @Override
        public String getTitle() {
            return this.gl;
        }

        @Override
        public int getType() {
            return this.bi;
        }

        @Override
        public boolean hasDepartment() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasDescription() {
            return this.hS.contains(3);
        }

        @Override
        public boolean hasEndDate() {
            return this.hS.contains(4);
        }

        @Override
        public boolean hasLocation() {
            return this.hS.contains(5);
        }

        @Override
        public boolean hasName() {
            return this.hS.contains(6);
        }

        @Override
        public boolean hasPrimary() {
            return this.hS.contains(7);
        }

        @Override
        public boolean hasStartDate() {
            return this.hS.contains(8);
        }

        @Override
        public boolean hasTitle() {
            return this.hS.contains(9);
        }

        @Override
        public boolean hasType() {
            return this.hS.contains(10);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        public boolean isPrimary() {
            return this.jy;
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            ep epVar = CREATOR;
            ep.a(this, out, flags);
        }
    }

    public static final class h extends an implements ae, Person.PlacesLived {
        public static final et CREATOR = new et();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private final Set<Integer> hS;
        private boolean jy;
        private String mValue;

        static {
            hR.put("primary", an.a.e("primary", 2));
            hR.put("value", an.a.f("value", 3));
        }

        public h() {
            this.T = 1;
            this.hS = new HashSet();
        }

        h(Set<Integer> set, int i, boolean z, String str) {
            this.hS = set;
            this.T = i;
            this.jy = z;
            this.mValue = str;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return Boolean.valueOf(this.jy);
                case 3:
                    return this.mValue;
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public h cn() {
            return this;
        }

        @Override
        public int describeContents() {
            et etVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof h)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            h hVar = (h) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!hVar.a(aVar) || !b(aVar).equals(hVar.b(aVar))) {
                        return false;
                    }
                } else if (hVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return cn();
        }

        @Override
        public String getValue() {
            return this.mValue;
        }

        @Override
        public boolean hasPrimary() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasValue() {
            return this.hS.contains(3);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        public boolean isPrimary() {
            return this.jy;
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            et etVar = CREATOR;
            et.a(this, out, flags);
        }
    }

    public static final class i extends an implements ae, Person.Urls {
        public static final eu CREATOR = new eu();
        private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
        private final int T;
        private int bi;
        private final Set<Integer> hS;
        private boolean jy;
        private String mValue;

        static {
            hR.put("primary", an.a.e("primary", 2));
            hR.put("type", an.a.a("type", 3, new ak().b("home", 0).b("work", 1).b("blog", 2).b("profile", 3).b("other", 4), false));
            hR.put("value", an.a.f("value", 4));
        }

        public i() {
            this.T = 1;
            this.hS = new HashSet();
        }

        i(Set<Integer> set, int i, boolean z, int i2, String str) {
            this.hS = set;
            this.T = i;
            this.jy = z;
            this.bi = i2;
            this.mValue = str;
        }

        @Override
        public HashMap<String, an.a<?, ?>> G() {
            return hR;
        }

        @Override
        protected boolean a(an.a aVar) {
            return this.hS.contains(Integer.valueOf(aVar.N()));
        }

        @Override
        protected Object b(an.a aVar) {
            switch (aVar.N()) {
                case 2:
                    return Boolean.valueOf(this.jy);
                case 3:
                    return Integer.valueOf(this.bi);
                case 4:
                    return this.mValue;
                default:
                    throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            }
        }

        Set<Integer> by() {
            return this.hS;
        }

        public i co() {
            return this;
        }

        @Override
        public int describeContents() {
            eu euVar = CREATOR;
            return 0;
        }

        public boolean equals(Object obj) {
            if (!(obj instanceof i)) {
                return false;
            }
            if (this == obj) {
                return true;
            }
            i iVar = (i) obj;
            for (an.a<?, ?> aVar : hR.values()) {
                if (a(aVar)) {
                    if (!iVar.a(aVar) || !b(aVar).equals(iVar.b(aVar))) {
                        return false;
                    }
                } else if (iVar.a(aVar)) {
                    return false;
                }
            }
            return true;
        }

        @Override
        public Object freeze() {
            return co();
        }

        @Override
        public int getType() {
            return this.bi;
        }

        @Override
        public String getValue() {
            return this.mValue;
        }

        @Override
        public boolean hasPrimary() {
            return this.hS.contains(2);
        }

        @Override
        public boolean hasType() {
            return this.hS.contains(3);
        }

        @Override
        public boolean hasValue() {
            return this.hS.contains(4);
        }

        public int hashCode() {
            int iHashCode = 0;
            Iterator<an.a<?, ?>> it = hR.values().iterator();
            while (true) {
                int i = iHashCode;
                if (!it.hasNext()) {
                    return i;
                }
                an.a<?, ?> next = it.next();
                if (a(next)) {
                    iHashCode = b(next).hashCode() + i + next.N();
                } else {
                    iHashCode = i;
                }
            }
        }

        @Override
        public boolean isPrimary() {
            return this.jy;
        }

        @Override
        protected Object j(String str) {
            return null;
        }

        @Override
        protected boolean k(String str) {
            return false;
        }

        int u() {
            return this.T;
        }

        @Override
        public void writeToParcel(Parcel out, int flags) {
            eu euVar = CREATOR;
            eu.a(this, out, flags);
        }
    }

    static {
        hR.put("aboutMe", an.a.f("aboutMe", 2));
        hR.put("ageRange", an.a.a("ageRange", 3, a.class));
        hR.put("birthday", an.a.f("birthday", 4));
        hR.put("braggingRights", an.a.f("braggingRights", 5));
        hR.put("circledByCount", an.a.c("circledByCount", 6));
        hR.put("cover", an.a.a("cover", 7, b.class));
        hR.put("currentLocation", an.a.f("currentLocation", 8));
        hR.put("displayName", an.a.f("displayName", 9));
        hR.put("emails", an.a.b("emails", 10, c.class));
        hR.put("etag", an.a.f("etag", 11));
        hR.put("gender", an.a.a("gender", 12, new ak().b("male", 0).b("female", 1).b("other", 2), false));
        hR.put("hasApp", an.a.e("hasApp", 13));
        hR.put("id", an.a.f("id", 14));
        hR.put("image", an.a.a("image", 15, d.class));
        hR.put("isPlusUser", an.a.e("isPlusUser", 16));
        hR.put("language", an.a.f("language", 18));
        hR.put("name", an.a.a("name", 19, e.class));
        hR.put("nickname", an.a.f("nickname", 20));
        hR.put("objectType", an.a.a("objectType", 21, new ak().b("person", 0).b("page", 1), false));
        hR.put("organizations", an.a.b("organizations", 22, g.class));
        hR.put("placesLived", an.a.b("placesLived", 23, h.class));
        hR.put("plusOneCount", an.a.c("plusOneCount", 24));
        hR.put("relationshipStatus", an.a.a("relationshipStatus", 25, new ak().b("single", 0).b("in_a_relationship", 1).b("engaged", 2).b("married", 3).b("its_complicated", 4).b("open_relationship", 5).b("widowed", 6).b("in_domestic_partnership", 7).b("in_civil_union", 8), false));
        hR.put("tagline", an.a.f("tagline", 26));
        hR.put("url", an.a.f("url", 27));
        hR.put("urls", an.a.b("urls", 28, i.class));
        hR.put("verified", an.a.e("verified", 29));
    }

    public eq() {
        this.T = 1;
        this.hS = new HashSet();
    }

    public eq(String str, String str2, d dVar, int i2, String str3) {
        this.T = 1;
        this.hS = new HashSet();
        this.bm = str;
        this.hS.add(9);
        this.iw = str2;
        this.hS.add(14);
        this.je = dVar;
        this.hS.add(15);
        this.jj = i2;
        this.hS.add(21);
        this.hE = str3;
        this.hS.add(27);
    }

    eq(Set<Integer> set, int i2, String str, a aVar, String str2, String str3, int i3, b bVar, String str4, String str5, List<c> list, String str6, int i4, boolean z, String str7, d dVar, boolean z2, String str8, e eVar, String str9, int i5, List<g> list2, List<h> list3, int i6, int i7, String str10, String str11, List<i> list4, boolean z3) {
        this.hS = set;
        this.T = i2;
        this.iT = str;
        this.iU = aVar;
        this.iV = str2;
        this.iW = str3;
        this.iX = i3;
        this.iY = bVar;
        this.iZ = str4;
        this.bm = str5;
        this.ja = list;
        this.jb = str6;
        this.jc = i4;
        this.jd = z;
        this.iw = str7;
        this.je = dVar;
        this.jf = z2;
        this.jg = str8;
        this.jh = eVar;
        this.ji = str9;
        this.jj = i5;
        this.jk = list2;
        this.jl = list3;
        this.jm = i6;
        this.jn = i7;
        this.jo = str10;
        this.hE = str11;
        this.jp = list4;
        this.jq = z3;
    }

    public static eq d(byte[] bArr) {
        Parcel parcelObtain = Parcel.obtain();
        parcelObtain.unmarshall(bArr, 0, bArr.length);
        parcelObtain.setDataPosition(0);
        eq eqVarF = CREATOR.F(parcelObtain);
        parcelObtain.recycle();
        return eqVarF;
    }

    @Override
    public HashMap<String, an.a<?, ?>> G() {
        return hR;
    }

    @Override
    protected boolean a(an.a aVar) {
        return this.hS.contains(Integer.valueOf(aVar.N()));
    }

    @Override
    protected Object b(an.a aVar) {
        switch (aVar.N()) {
            case 2:
                return this.iT;
            case 3:
                return this.iU;
            case 4:
                return this.iV;
            case 5:
                return this.iW;
            case 6:
                return Integer.valueOf(this.iX);
            case 7:
                return this.iY;
            case 8:
                return this.iZ;
            case 9:
                return this.bm;
            case 10:
                return this.ja;
            case 11:
                return this.jb;
            case 12:
                return Integer.valueOf(this.jc);
            case 13:
                return Boolean.valueOf(this.jd);
            case 14:
                return this.iw;
            case 15:
                return this.je;
            case 16:
                return Boolean.valueOf(this.jf);
            case 17:
            default:
                throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            case 18:
                return this.jg;
            case 19:
                return this.jh;
            case 20:
                return this.ji;
            case 21:
                return Integer.valueOf(this.jj);
            case 22:
                return this.jk;
            case 23:
                return this.jl;
            case 24:
                return Integer.valueOf(this.jm);
            case 25:
                return Integer.valueOf(this.jn);
            case 26:
                return this.jo;
            case 27:
                return this.hE;
            case 28:
                return this.jp;
            case 29:
                return Boolean.valueOf(this.jq);
        }
    }

    a bT() {
        return this.iU;
    }

    b bU() {
        return this.iY;
    }

    List<c> bV() {
        return this.ja;
    }

    public String bW() {
        return this.jb;
    }

    d bX() {
        return this.je;
    }

    e bY() {
        return this.jh;
    }

    List<g> bZ() {
        return this.jk;
    }

    Set<Integer> by() {
        return this.hS;
    }

    List<h> ca() {
        return this.jl;
    }

    List<i> cb() {
        return this.jp;
    }

    public eq cc() {
        return this;
    }

    @Override
    public int describeContents() {
        er erVar = CREATOR;
        return 0;
    }

    public boolean equals(Object obj) {
        if (!(obj instanceof eq)) {
            return false;
        }
        if (this == obj) {
            return true;
        }
        eq eqVar = (eq) obj;
        for (an.a<?, ?> aVar : hR.values()) {
            if (a(aVar)) {
                if (!eqVar.a(aVar) || !b(aVar).equals(eqVar.b(aVar))) {
                    return false;
                }
            } else if (eqVar.a(aVar)) {
                return false;
            }
        }
        return true;
    }

    @Override
    public Object freeze() {
        return cc();
    }

    @Override
    public String getAboutMe() {
        return this.iT;
    }

    @Override
    public Person.AgeRange getAgeRange() {
        return this.iU;
    }

    @Override
    public String getBirthday() {
        return this.iV;
    }

    @Override
    public String getBraggingRights() {
        return this.iW;
    }

    @Override
    public int getCircledByCount() {
        return this.iX;
    }

    @Override
    public Person.Cover getCover() {
        return this.iY;
    }

    @Override
    public String getCurrentLocation() {
        return this.iZ;
    }

    @Override
    public String getDisplayName() {
        return this.bm;
    }

    @Override
    public List<Person.Emails> getEmails() {
        return (ArrayList) this.ja;
    }

    @Override
    public int getGender() {
        return this.jc;
    }

    @Override
    public String getId() {
        return this.iw;
    }

    @Override
    public Person.Image getImage() {
        return this.je;
    }

    @Override
    public String getLanguage() {
        return this.jg;
    }

    @Override
    public Person.Name getName() {
        return this.jh;
    }

    @Override
    public String getNickname() {
        return this.ji;
    }

    @Override
    public int getObjectType() {
        return this.jj;
    }

    @Override
    public List<Person.Organizations> getOrganizations() {
        return (ArrayList) this.jk;
    }

    @Override
    public List<Person.PlacesLived> getPlacesLived() {
        return (ArrayList) this.jl;
    }

    @Override
    public int getPlusOneCount() {
        return this.jm;
    }

    @Override
    public int getRelationshipStatus() {
        return this.jn;
    }

    @Override
    public String getTagline() {
        return this.jo;
    }

    @Override
    public String getUrl() {
        return this.hE;
    }

    @Override
    public List<Person.Urls> getUrls() {
        return (ArrayList) this.jp;
    }

    @Override
    public boolean hasAboutMe() {
        return this.hS.contains(2);
    }

    @Override
    public boolean hasAgeRange() {
        return this.hS.contains(3);
    }

    @Override
    public boolean hasBirthday() {
        return this.hS.contains(4);
    }

    @Override
    public boolean hasBraggingRights() {
        return this.hS.contains(5);
    }

    @Override
    public boolean hasCircledByCount() {
        return this.hS.contains(6);
    }

    @Override
    public boolean hasCover() {
        return this.hS.contains(7);
    }

    @Override
    public boolean hasCurrentLocation() {
        return this.hS.contains(8);
    }

    @Override
    public boolean hasDisplayName() {
        return this.hS.contains(9);
    }

    @Override
    public boolean hasEmails() {
        return this.hS.contains(10);
    }

    @Override
    public boolean hasGender() {
        return this.hS.contains(12);
    }

    @Override
    public boolean hasHasApp() {
        return this.hS.contains(13);
    }

    @Override
    public boolean hasId() {
        return this.hS.contains(14);
    }

    @Override
    public boolean hasImage() {
        return this.hS.contains(15);
    }

    @Override
    public boolean hasIsPlusUser() {
        return this.hS.contains(16);
    }

    @Override
    public boolean hasLanguage() {
        return this.hS.contains(18);
    }

    @Override
    public boolean hasName() {
        return this.hS.contains(19);
    }

    @Override
    public boolean hasNickname() {
        return this.hS.contains(20);
    }

    @Override
    public boolean hasObjectType() {
        return this.hS.contains(21);
    }

    @Override
    public boolean hasOrganizations() {
        return this.hS.contains(22);
    }

    @Override
    public boolean hasPlacesLived() {
        return this.hS.contains(23);
    }

    @Override
    public boolean hasPlusOneCount() {
        return this.hS.contains(24);
    }

    @Override
    public boolean hasRelationshipStatus() {
        return this.hS.contains(25);
    }

    @Override
    public boolean hasTagline() {
        return this.hS.contains(26);
    }

    @Override
    public boolean hasUrl() {
        return this.hS.contains(27);
    }

    @Override
    public boolean hasUrls() {
        return this.hS.contains(28);
    }

    @Override
    public boolean hasVerified() {
        return this.hS.contains(29);
    }

    public int hashCode() {
        int iHashCode = 0;
        Iterator<an.a<?, ?>> it = hR.values().iterator();
        while (true) {
            int i2 = iHashCode;
            if (!it.hasNext()) {
                return i2;
            }
            an.a<?, ?> next = it.next();
            if (a(next)) {
                iHashCode = b(next).hashCode() + i2 + next.N();
            } else {
                iHashCode = i2;
            }
        }
    }

    @Override
    public boolean isHasApp() {
        return this.jd;
    }

    @Override
    public boolean isPlusUser() {
        return this.jf;
    }

    @Override
    public boolean isVerified() {
        return this.jq;
    }

    @Override
    protected Object j(String str) {
        return null;
    }

    @Override
    protected boolean k(String str) {
        return false;
    }

    int u() {
        return this.T;
    }

    @Override
    public void writeToParcel(Parcel out, int flags) {
        er erVar = CREATOR;
        er.a(this, out, flags);
    }
}
