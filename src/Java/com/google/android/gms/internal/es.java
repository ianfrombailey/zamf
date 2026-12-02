package com.google.android.gms.internal;

import com.google.android.gms.plus.model.people.Person;
import java.util.ArrayList;
import java.util.List;

public final class es extends j implements Person {
    public es(k kVar, int i) {
        super(kVar, i);
    }

    public ArrayList<Person.Emails> cp() {
        return null;
    }

    public ArrayList<Person.Organizations> cq() {
        return null;
    }

    public ArrayList<Person.PlacesLived> cr() {
        return null;
    }

    public ArrayList<Person.Urls> cs() {
        return null;
    }

    public Person ct() {
        return new eq(getDisplayName(), getId(), (eq.d) getImage(), getObjectType(), getUrl());
    }

    @Override
    public Object freeze() {
        return ct();
    }

    @Override
    public String getAboutMe() {
        return null;
    }

    @Override
    public Person.AgeRange getAgeRange() {
        return null;
    }

    @Override
    public String getBirthday() {
        return null;
    }

    @Override
    public String getBraggingRights() {
        return null;
    }

    @Override
    public int getCircledByCount() {
        return 0;
    }

    @Override
    public Person.Cover getCover() {
        return null;
    }

    @Override
    public String getCurrentLocation() {
        return null;
    }

    @Override
    public String getDisplayName() {
        return getString("displayName");
    }

    @Override
    public List getEmails() {
        return cp();
    }

    @Override
    public int getGender() {
        return 0;
    }

    @Override
    public String getId() {
        return getString("personId");
    }

    @Override
    public Person.Image getImage() {
        return new eq.d(getString("image"));
    }

    @Override
    public String getLanguage() {
        return null;
    }

    @Override
    public Person.Name getName() {
        return null;
    }

    @Override
    public String getNickname() {
        return null;
    }

    @Override
    public int getObjectType() {
        return eq.f.C(getString("objectType"));
    }

    @Override
    public List getOrganizations() {
        return cq();
    }

    @Override
    public List getPlacesLived() {
        return cr();
    }

    @Override
    public int getPlusOneCount() {
        return 0;
    }

    @Override
    public int getRelationshipStatus() {
        return 0;
    }

    @Override
    public String getTagline() {
        return null;
    }

    @Override
    public String getUrl() {
        return getString("url");
    }

    @Override
    public List getUrls() {
        return cs();
    }

    @Override
    public boolean hasAboutMe() {
        return false;
    }

    @Override
    public boolean hasAgeRange() {
        return false;
    }

    @Override
    public boolean hasBirthday() {
        return false;
    }

    @Override
    public boolean hasBraggingRights() {
        return false;
    }

    @Override
    public boolean hasCircledByCount() {
        return false;
    }

    @Override
    public boolean hasCover() {
        return false;
    }

    @Override
    public boolean hasCurrentLocation() {
        return false;
    }

    @Override
    public boolean hasDisplayName() {
        return true;
    }

    @Override
    public boolean hasEmails() {
        return false;
    }

    @Override
    public boolean hasGender() {
        return false;
    }

    @Override
    public boolean hasHasApp() {
        return false;
    }

    @Override
    public boolean hasId() {
        return true;
    }

    @Override
    public boolean hasImage() {
        return true;
    }

    @Override
    public boolean hasIsPlusUser() {
        return false;
    }

    @Override
    public boolean hasLanguage() {
        return false;
    }

    @Override
    public boolean hasName() {
        return false;
    }

    @Override
    public boolean hasNickname() {
        return false;
    }

    @Override
    public boolean hasObjectType() {
        return true;
    }

    @Override
    public boolean hasOrganizations() {
        return false;
    }

    @Override
    public boolean hasPlacesLived() {
        return false;
    }

    @Override
    public boolean hasPlusOneCount() {
        return false;
    }

    @Override
    public boolean hasRelationshipStatus() {
        return false;
    }

    @Override
    public boolean hasTagline() {
        return false;
    }

    @Override
    public boolean hasUrl() {
        return true;
    }

    @Override
    public boolean hasUrls() {
        return false;
    }

    @Override
    public boolean hasVerified() {
        return false;
    }

    @Override
    public boolean isHasApp() {
        return false;
    }

    @Override
    public boolean isPlusUser() {
        return false;
    }

    @Override
    public boolean isVerified() {
        return false;
    }
}
