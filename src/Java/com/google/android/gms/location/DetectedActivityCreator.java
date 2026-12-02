package com.google.android.gms.location;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class DetectedActivityCreator implements Parcelable.Creator<DetectedActivity> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(DetectedActivity detectedActivity, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.c(parcel, 1, detectedActivity.eq);
        ad.c(parcel, 1000, detectedActivity.T);
        ad.c(parcel, 2, detectedActivity.er);
        ad.C(parcel, iD);
    }

    @Override
    public DetectedActivity createFromParcel(Parcel parcel) {
        DetectedActivity detectedActivity = new DetectedActivity();
        int iC = ac.c(parcel);
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    detectedActivity.eq = ac.f(parcel, iB);
                    break;
                case 2:
                    detectedActivity.er = ac.f(parcel, iB);
                    break;
                case 1000:
                    detectedActivity.T = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return detectedActivity;
    }

    @Override
    public DetectedActivity[] newArray(int size) {
        return new DetectedActivity[size];
    }

}
