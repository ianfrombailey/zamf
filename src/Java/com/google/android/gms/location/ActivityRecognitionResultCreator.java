package com.google.android.gms.location;

import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.internal.ac;
import com.google.android.gms.internal.ad;

public class ActivityRecognitionResultCreator implements Parcelable.Creator<ActivityRecognitionResult> {
    public static final int CONTENT_DESCRIPTION = 0;

    static void a(ActivityRecognitionResult activityRecognitionResult, Parcel parcel, int i) {
        int iD = ad.d(parcel);
        ad.b(parcel, 1, activityRecognitionResult.en, false);
        ad.c(parcel, 1000, activityRecognitionResult.T);
        ad.a(parcel, 2, activityRecognitionResult.eo);
        ad.a(parcel, 3, activityRecognitionResult.ep);
        ad.C(parcel, iD);
    }

    @Override
    public ActivityRecognitionResult createFromParcel(Parcel parcel) {
        ActivityRecognitionResult activityRecognitionResult = new ActivityRecognitionResult();
        int iC = ac.c(parcel);
        while (parcel.dataPosition() < iC) {
            int iB = ac.b(parcel);
            switch (ac.j(iB)) {
                case 1:
                    activityRecognitionResult.en = ac.c(parcel, iB, DetectedActivity.CREATOR);
                    break;
                case 2:
                    activityRecognitionResult.eo = ac.g(parcel, iB);
                    break;
                case 3:
                    activityRecognitionResult.ep = ac.g(parcel, iB);
                    break;
                case 1000:
                    activityRecognitionResult.T = ac.f(parcel, iB);
                    break;
                default:
                    ac.b(parcel, iB);
                    break;
            }
        }
        if (parcel.dataPosition() != iC) {
            throw new ac.a("Overread allowed size end=" + iC, parcel);
        }
        return activityRecognitionResult;
    }

    @Override
    public ActivityRecognitionResult[] newArray(int size) {
        return new ActivityRecognitionResult[size];
    }

}
