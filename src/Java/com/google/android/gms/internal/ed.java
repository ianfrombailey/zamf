package com.google.android.gms.internal;

import android.os.Parcel;
import com.google.android.gms.plus.model.moments.ItemScope;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.List;
import java.util.Set;

public final class ed extends an implements ae, ItemScope {
    public static final ee CREATOR = new ee();
    private static final HashMap<String, an.a<?, ?>> hR = new HashMap<>();
    private final int T;
    private String ch;
    private double ew;
    private double ex;
    private String hE;
    private final Set<Integer> hS;
    private ed hT;
    private List<String> hU;
    private ed hV;
    private String hW;
    private String hX;
    private String hY;
    private List<ed> hZ;
    private ed iA;
    private List<ed> iB;
    private String iC;
    private String iD;
    private String iE;
    private String iF;
    private ed iG;
    private String iH;
    private String iI;
    private String iJ;
    private ed iK;
    private String iL;
    private String iM;
    private String iN;
    private String iO;
    private String iP;
    private int ia;
    private List<ed> ib;
    private ed ic;
    private List<ed> id;
    private String ie;

    private String f4if;
    private ed ig;
    private String ih;
    private String ii;
    private String ij;
    private List<ed> ik;
    private String il;
    private String im;
    private String in;
    private String io;
    private String ip;
    private String iq;
    private String ir;
    private String is;
    private ed it;
    private String iu;
    private String iv;
    private String iw;
    private String ix;
    private ed iy;
    private ed iz;
    private String mName;

    static {
        hR.put("about", an.a.a("about", 2, ed.class));
        hR.put("additionalName", an.a.g("additionalName", 3));
        hR.put("address", an.a.a("address", 4, ed.class));
        hR.put("addressCountry", an.a.f("addressCountry", 5));
        hR.put("addressLocality", an.a.f("addressLocality", 6));
        hR.put("addressRegion", an.a.f("addressRegion", 7));
        hR.put("associated_media", an.a.b("associated_media", 8, ed.class));
        hR.put("attendeeCount", an.a.c("attendeeCount", 9));
        hR.put("attendees", an.a.b("attendees", 10, ed.class));
        hR.put("audio", an.a.a("audio", 11, ed.class));
        hR.put("author", an.a.b("author", 12, ed.class));
        hR.put("bestRating", an.a.f("bestRating", 13));
        hR.put("birthDate", an.a.f("birthDate", 14));
        hR.put("byArtist", an.a.a("byArtist", 15, ed.class));
        hR.put("caption", an.a.f("caption", 16));
        hR.put("contentSize", an.a.f("contentSize", 17));
        hR.put("contentUrl", an.a.f("contentUrl", 18));
        hR.put("contributor", an.a.b("contributor", 19, ed.class));
        hR.put("dateCreated", an.a.f("dateCreated", 20));
        hR.put("dateModified", an.a.f("dateModified", 21));
        hR.put("datePublished", an.a.f("datePublished", 22));
        hR.put("description", an.a.f("description", 23));
        hR.put("duration", an.a.f("duration", 24));
        hR.put("embedUrl", an.a.f("embedUrl", 25));
        hR.put("endDate", an.a.f("endDate", 26));
        hR.put("familyName", an.a.f("familyName", 27));
        hR.put("gender", an.a.f("gender", 28));
        hR.put("geo", an.a.a("geo", 29, ed.class));
        hR.put("givenName", an.a.f("givenName", 30));
        hR.put("height", an.a.f("height", 31));
        hR.put("id", an.a.f("id", 32));
        hR.put("image", an.a.f("image", 33));
        hR.put("inAlbum", an.a.a("inAlbum", 34, ed.class));
        hR.put("latitude", an.a.d("latitude", 36));
        hR.put("location", an.a.a("location", 37, ed.class));
        hR.put("longitude", an.a.d("longitude", 38));
        hR.put("name", an.a.f("name", 39));
        hR.put("partOfTVSeries", an.a.a("partOfTVSeries", 40, ed.class));
        hR.put("performers", an.a.b("performers", 41, ed.class));
        hR.put("playerType", an.a.f("playerType", 42));
        hR.put("postOfficeBoxNumber", an.a.f("postOfficeBoxNumber", 43));
        hR.put("postalCode", an.a.f("postalCode", 44));
        hR.put("ratingValue", an.a.f("ratingValue", 45));
        hR.put("reviewRating", an.a.a("reviewRating", 46, ed.class));
        hR.put("startDate", an.a.f("startDate", 47));
        hR.put("streetAddress", an.a.f("streetAddress", 48));
        hR.put("text", an.a.f("text", 49));
        hR.put("thumbnail", an.a.a("thumbnail", 50, ed.class));
        hR.put("thumbnailUrl", an.a.f("thumbnailUrl", 51));
        hR.put("tickerSymbol", an.a.f("tickerSymbol", 52));
        hR.put("type", an.a.f("type", 53));
        hR.put("url", an.a.f("url", 54));
        hR.put("width", an.a.f("width", 55));
        hR.put("worstRating", an.a.f("worstRating", 56));
    }

    public ed() {
        this.T = 1;
        this.hS = new HashSet();
    }

    ed(Set<Integer> set, int i, ed edVar, List<String> list, ed edVar2, String str, String str2, String str3, List<ed> list2, int i2, List<ed> list3, ed edVar3, List<ed> list4, String str4, String str5, ed edVar4, String str6, String str7, String str8, List<ed> list5, String str9, String str10, String str11, String str12, String str13, String str14, String str15, String str16, String str17, ed edVar5, String str18, String str19, String str20, String str21, ed edVar6, double d, ed edVar7, double d2, String str22, ed edVar8, List<ed> list6, String str23, String str24, String str25, String str26, ed edVar9, String str27, String str28, String str29, ed edVar10, String str30, String str31, String str32, String str33, String str34, String str35) {
        this.hS = set;
        this.T = i;
        this.hT = edVar;
        this.hU = list;
        this.hV = edVar2;
        this.hW = str;
        this.hX = str2;
        this.hY = str3;
        this.hZ = list2;
        this.ia = i2;
        this.ib = list3;
        this.ic = edVar3;
        this.id = list4;
        this.ie = str4;
        this.f4if = str5;
        this.ig = edVar4;
        this.ih = str6;
        this.ii = str7;
        this.ij = str8;
        this.ik = list5;
        this.il = str9;
        this.im = str10;
        this.in = str11;
        this.ch = str12;
        this.io = str13;
        this.ip = str14;
        this.iq = str15;
        this.ir = str16;
        this.is = str17;
        this.it = edVar5;
        this.iu = str18;
        this.iv = str19;
        this.iw = str20;
        this.ix = str21;
        this.iy = edVar6;
        this.ew = d;
        this.iz = edVar7;
        this.ex = d2;
        this.mName = str22;
        this.iA = edVar8;
        this.iB = list6;
        this.iC = str23;
        this.iD = str24;
        this.iE = str25;
        this.iF = str26;
        this.iG = edVar9;
        this.iH = str27;
        this.iI = str28;
        this.iJ = str29;
        this.iK = edVar10;
        this.iL = str30;
        this.iM = str31;
        this.iN = str32;
        this.hE = str33;
        this.iO = str34;
        this.iP = str35;
    }

    public ed(Set<Integer> set, ed edVar, List<String> list, ed edVar2, String str, String str2, String str3, List<ed> list2, int i, List<ed> list3, ed edVar3, List<ed> list4, String str4, String str5, ed edVar4, String str6, String str7, String str8, List<ed> list5, String str9, String str10, String str11, String str12, String str13, String str14, String str15, String str16, String str17, ed edVar5, String str18, String str19, String str20, String str21, ed edVar6, double d, ed edVar7, double d2, String str22, ed edVar8, List<ed> list6, String str23, String str24, String str25, String str26, ed edVar9, String str27, String str28, String str29, ed edVar10, String str30, String str31, String str32, String str33, String str34, String str35) {
        this.hS = set;
        this.T = 1;
        this.hT = edVar;
        this.hU = list;
        this.hV = edVar2;
        this.hW = str;
        this.hX = str2;
        this.hY = str3;
        this.hZ = list2;
        this.ia = i;
        this.ib = list3;
        this.ic = edVar3;
        this.id = list4;
        this.ie = str4;
        this.f4if = str5;
        this.ig = edVar4;
        this.ih = str6;
        this.ii = str7;
        this.ij = str8;
        this.ik = list5;
        this.il = str9;
        this.im = str10;
        this.in = str11;
        this.ch = str12;
        this.io = str13;
        this.ip = str14;
        this.iq = str15;
        this.ir = str16;
        this.is = str17;
        this.it = edVar5;
        this.iu = str18;
        this.iv = str19;
        this.iw = str20;
        this.ix = str21;
        this.iy = edVar6;
        this.ew = d;
        this.iz = edVar7;
        this.ex = d2;
        this.mName = str22;
        this.iA = edVar8;
        this.iB = list6;
        this.iC = str23;
        this.iD = str24;
        this.iE = str25;
        this.iF = str26;
        this.iG = edVar9;
        this.iH = str27;
        this.iI = str28;
        this.iJ = str29;
        this.iK = edVar10;
        this.iL = str30;
        this.iM = str31;
        this.iN = str32;
        this.hE = str33;
        this.iO = str34;
        this.iP = str35;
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
                return this.hT;
            case 3:
                return this.hU;
            case 4:
                return this.hV;
            case 5:
                return this.hW;
            case 6:
                return this.hX;
            case 7:
                return this.hY;
            case 8:
                return this.hZ;
            case 9:
                return Integer.valueOf(this.ia);
            case 10:
                return this.ib;
            case 11:
                return this.ic;
            case 12:
                return this.id;
            case 13:
                return this.ie;
            case 14:
                return this.f4if;
            case 15:
                return this.ig;
            case 16:
                return this.ih;
            case 17:
                return this.ii;
            case 18:
                return this.ij;
            case 19:
                return this.ik;
            case 20:
                return this.il;
            case 21:
                return this.im;
            case 22:
                return this.in;
            case 23:
                return this.ch;
            case 24:
                return this.io;
            case 25:
                return this.ip;
            case 26:
                return this.iq;
            case 27:
                return this.ir;
            case 28:
                return this.is;
            case 29:
                return this.it;
            case 30:
                return this.iu;
            case 31:
                return this.iv;
            case 32:
                return this.iw;
            case 33:
                return this.ix;
            case 34:
                return this.iy;
            case 35:
            default:
                throw new IllegalStateException("Unknown safe parcelable id=" + aVar.N());
            case 36:
                return Double.valueOf(this.ew);
            case 37:
                return this.iz;
            case 38:
                return Double.valueOf(this.ex);
            case 39:
                return this.mName;
            case 40:
                return this.iA;
            case 41:
                return this.iB;
            case 42:
                return this.iC;
            case 43:
                return this.iD;
            case 44:
                return this.iE;
            case 45:
                return this.iF;
            case 46:
                return this.iG;
            case 47:
                return this.iH;
            case 48:
                return this.iI;
            case 49:
                return this.iJ;
            case 50:
                return this.iK;
            case 51:
                return this.iL;
            case 52:
                return this.iM;
            case 53:
                return this.iN;
            case 54:
                return this.hE;
            case 55:
                return this.iO;
            case 56:
                return this.iP;
        }
    }

    ed bA() {
        return this.hV;
    }

    List<ed> bB() {
        return this.hZ;
    }

    List<ed> bC() {
        return this.ib;
    }

    ed bD() {
        return this.ic;
    }

    List<ed> bE() {
        return this.id;
    }

    ed bF() {
        return this.ig;
    }

    List<ed> bG() {
        return this.ik;
    }

    ed bH() {
        return this.it;
    }

    ed bI() {
        return this.iy;
    }

    ed bJ() {
        return this.iz;
    }

    ed bK() {
        return this.iA;
    }

    List<ed> bL() {
        return this.iB;
    }

    ed bM() {
        return this.iG;
    }

    ed bN() {
        return this.iK;
    }

    public ed bO() {
        return this;
    }

    Set<Integer> by() {
        return this.hS;
    }

    ed bz() {
        return this.hT;
    }

    @Override
    public int describeContents() {
        ee eeVar = CREATOR;
        return 0;
    }

    public boolean equals(Object obj) {
        if (!(obj instanceof ed)) {
            return false;
        }
        if (this == obj) {
            return true;
        }
        ed edVar = (ed) obj;
        for (an.a<?, ?> aVar : hR.values()) {
            if (a(aVar)) {
                if (!edVar.a(aVar) || !b(aVar).equals(edVar.b(aVar))) {
                    return false;
                }
            } else if (edVar.a(aVar)) {
                return false;
            }
        }
        return true;
    }

    @Override
    public Object freeze() {
        return bO();
    }

    @Override
    public ItemScope getAbout() {
        return this.hT;
    }

    @Override
    public List<String> getAdditionalName() {
        return this.hU;
    }

    @Override
    public ItemScope getAddress() {
        return this.hV;
    }

    @Override
    public String getAddressCountry() {
        return this.hW;
    }

    @Override
    public String getAddressLocality() {
        return this.hX;
    }

    @Override
    public String getAddressRegion() {
        return this.hY;
    }

    @Override
    public List<ItemScope> getAssociated_media() {
        return (ArrayList) this.hZ;
    }

    @Override
    public int getAttendeeCount() {
        return this.ia;
    }

    @Override
    public List<ItemScope> getAttendees() {
        return (ArrayList) this.ib;
    }

    @Override
    public ItemScope getAudio() {
        return this.ic;
    }

    @Override
    public List<ItemScope> getAuthor() {
        return (ArrayList) this.id;
    }

    @Override
    public String getBestRating() {
        return this.ie;
    }

    @Override
    public String getBirthDate() {
        return this.f4if;
    }

    @Override
    public ItemScope getByArtist() {
        return this.ig;
    }

    @Override
    public String getCaption() {
        return this.ih;
    }

    @Override
    public String getContentSize() {
        return this.ii;
    }

    @Override
    public String getContentUrl() {
        return this.ij;
    }

    @Override
    public List<ItemScope> getContributor() {
        return (ArrayList) this.ik;
    }

    @Override
    public String getDateCreated() {
        return this.il;
    }

    @Override
    public String getDateModified() {
        return this.im;
    }

    @Override
    public String getDatePublished() {
        return this.in;
    }

    @Override
    public String getDescription() {
        return this.ch;
    }

    @Override
    public String getDuration() {
        return this.io;
    }

    @Override
    public String getEmbedUrl() {
        return this.ip;
    }

    @Override
    public String getEndDate() {
        return this.iq;
    }

    @Override
    public String getFamilyName() {
        return this.ir;
    }

    @Override
    public String getGender() {
        return this.is;
    }

    @Override
    public ItemScope getGeo() {
        return this.it;
    }

    @Override
    public String getGivenName() {
        return this.iu;
    }

    @Override
    public String getHeight() {
        return this.iv;
    }

    @Override
    public String getId() {
        return this.iw;
    }

    @Override
    public String getImage() {
        return this.ix;
    }

    @Override
    public ItemScope getInAlbum() {
        return this.iy;
    }

    @Override
    public double getLatitude() {
        return this.ew;
    }

    @Override
    public ItemScope getLocation() {
        return this.iz;
    }

    @Override
    public double getLongitude() {
        return this.ex;
    }

    @Override
    public String getName() {
        return this.mName;
    }

    @Override
    public ItemScope getPartOfTVSeries() {
        return this.iA;
    }

    @Override
    public List<ItemScope> getPerformers() {
        return (ArrayList) this.iB;
    }

    @Override
    public String getPlayerType() {
        return this.iC;
    }

    @Override
    public String getPostOfficeBoxNumber() {
        return this.iD;
    }

    @Override
    public String getPostalCode() {
        return this.iE;
    }

    @Override
    public String getRatingValue() {
        return this.iF;
    }

    @Override
    public ItemScope getReviewRating() {
        return this.iG;
    }

    @Override
    public String getStartDate() {
        return this.iH;
    }

    @Override
    public String getStreetAddress() {
        return this.iI;
    }

    @Override
    public String getText() {
        return this.iJ;
    }

    @Override
    public ItemScope getThumbnail() {
        return this.iK;
    }

    @Override
    public String getThumbnailUrl() {
        return this.iL;
    }

    @Override
    public String getTickerSymbol() {
        return this.iM;
    }

    @Override
    public String getType() {
        return this.iN;
    }

    @Override
    public String getUrl() {
        return this.hE;
    }

    @Override
    public String getWidth() {
        return this.iO;
    }

    @Override
    public String getWorstRating() {
        return this.iP;
    }

    @Override
    public boolean hasAbout() {
        return this.hS.contains(2);
    }

    @Override
    public boolean hasAdditionalName() {
        return this.hS.contains(3);
    }

    @Override
    public boolean hasAddress() {
        return this.hS.contains(4);
    }

    @Override
    public boolean hasAddressCountry() {
        return this.hS.contains(5);
    }

    @Override
    public boolean hasAddressLocality() {
        return this.hS.contains(6);
    }

    @Override
    public boolean hasAddressRegion() {
        return this.hS.contains(7);
    }

    @Override
    public boolean hasAssociated_media() {
        return this.hS.contains(8);
    }

    @Override
    public boolean hasAttendeeCount() {
        return this.hS.contains(9);
    }

    @Override
    public boolean hasAttendees() {
        return this.hS.contains(10);
    }

    @Override
    public boolean hasAudio() {
        return this.hS.contains(11);
    }

    @Override
    public boolean hasAuthor() {
        return this.hS.contains(12);
    }

    @Override
    public boolean hasBestRating() {
        return this.hS.contains(13);
    }

    @Override
    public boolean hasBirthDate() {
        return this.hS.contains(14);
    }

    @Override
    public boolean hasByArtist() {
        return this.hS.contains(15);
    }

    @Override
    public boolean hasCaption() {
        return this.hS.contains(16);
    }

    @Override
    public boolean hasContentSize() {
        return this.hS.contains(17);
    }

    @Override
    public boolean hasContentUrl() {
        return this.hS.contains(18);
    }

    @Override
    public boolean hasContributor() {
        return this.hS.contains(19);
    }

    @Override
    public boolean hasDateCreated() {
        return this.hS.contains(20);
    }

    @Override
    public boolean hasDateModified() {
        return this.hS.contains(21);
    }

    @Override
    public boolean hasDatePublished() {
        return this.hS.contains(22);
    }

    @Override
    public boolean hasDescription() {
        return this.hS.contains(23);
    }

    @Override
    public boolean hasDuration() {
        return this.hS.contains(24);
    }

    @Override
    public boolean hasEmbedUrl() {
        return this.hS.contains(25);
    }

    @Override
    public boolean hasEndDate() {
        return this.hS.contains(26);
    }

    @Override
    public boolean hasFamilyName() {
        return this.hS.contains(27);
    }

    @Override
    public boolean hasGender() {
        return this.hS.contains(28);
    }

    @Override
    public boolean hasGeo() {
        return this.hS.contains(29);
    }

    @Override
    public boolean hasGivenName() {
        return this.hS.contains(30);
    }

    @Override
    public boolean hasHeight() {
        return this.hS.contains(31);
    }

    @Override
    public boolean hasId() {
        return this.hS.contains(32);
    }

    @Override
    public boolean hasImage() {
        return this.hS.contains(33);
    }

    @Override
    public boolean hasInAlbum() {
        return this.hS.contains(34);
    }

    @Override
    public boolean hasLatitude() {
        return this.hS.contains(36);
    }

    @Override
    public boolean hasLocation() {
        return this.hS.contains(37);
    }

    @Override
    public boolean hasLongitude() {
        return this.hS.contains(38);
    }

    @Override
    public boolean hasName() {
        return this.hS.contains(39);
    }

    @Override
    public boolean hasPartOfTVSeries() {
        return this.hS.contains(40);
    }

    @Override
    public boolean hasPerformers() {
        return this.hS.contains(41);
    }

    @Override
    public boolean hasPlayerType() {
        return this.hS.contains(42);
    }

    @Override
    public boolean hasPostOfficeBoxNumber() {
        return this.hS.contains(43);
    }

    @Override
    public boolean hasPostalCode() {
        return this.hS.contains(44);
    }

    @Override
    public boolean hasRatingValue() {
        return this.hS.contains(45);
    }

    @Override
    public boolean hasReviewRating() {
        return this.hS.contains(46);
    }

    @Override
    public boolean hasStartDate() {
        return this.hS.contains(47);
    }

    @Override
    public boolean hasStreetAddress() {
        return this.hS.contains(48);
    }

    @Override
    public boolean hasText() {
        return this.hS.contains(49);
    }

    @Override
    public boolean hasThumbnail() {
        return this.hS.contains(50);
    }

    @Override
    public boolean hasThumbnailUrl() {
        return this.hS.contains(51);
    }

    @Override
    public boolean hasTickerSymbol() {
        return this.hS.contains(52);
    }

    @Override
    public boolean hasType() {
        return this.hS.contains(53);
    }

    @Override
    public boolean hasUrl() {
        return this.hS.contains(54);
    }

    @Override
    public boolean hasWidth() {
        return this.hS.contains(55);
    }

    @Override
    public boolean hasWorstRating() {
        return this.hS.contains(56);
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
        ee eeVar = CREATOR;
        ee.a(this, out, flags);
    }
}
