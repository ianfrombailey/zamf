package com.chartboost.sdk.impl;

import static com.chartboost.sdk.impl.n.b.CBAnimationTypeBounce;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeNone;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypePerspectiveRotate;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypePerspectiveZoom;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeSlideFromBottom;
import static com.chartboost.sdk.impl.n.b.CBAnimationTypeSlideFromTop;
import static com.chartboost.sdk.impl.n.b.values;

import android.view.View;
import android.view.ViewTreeObserver;
import android.view.animation.AlphaAnimation;
import android.view.animation.Animation;
import android.view.animation.AnimationSet;
import android.view.animation.ScaleAnimation;
import android.view.animation.TranslateAnimation;
import com.chartboost.sdk.Chartboost;
import com.chartboost.sdk.Libraries.CBOrientation;

public class n {
    private static int[] a;
    private static int[] b;

    public interface a {
        void a(com.chartboost.sdk.impl.a aVar);
    }

    public enum b {
        CBAnimationTypeNone,
        CBAnimationTypePerspectiveRotate,
        CBAnimationTypeBounce,
        CBAnimationTypePerspectiveZoom,
        CBAnimationTypeSlideFromBottom,
        CBAnimationTypeSlideFromTop;
    }

    static int[] a() {
        int[] iArr = a;
        if (iArr == null) {
            iArr = new int[CBOrientation.Difference.values().length];
            try {
                iArr[CBOrientation.Difference.ANGLE_0.ordinal()] = 1;
            } catch (NoSuchFieldError e) {
            }
            try {
                iArr[CBOrientation.Difference.ANGLE_180.ordinal()] = 3;
            } catch (NoSuchFieldError e2) {
            }
            try {
                iArr[CBOrientation.Difference.ANGLE_270.ordinal()] = 4;
            } catch (NoSuchFieldError e3) {
            }
            try {
                iArr[CBOrientation.Difference.ANGLE_90.ordinal()] = 2;
            } catch (NoSuchFieldError e4) {
            }
            a = iArr;
        }
        return iArr;
    }

    static int[] b() {
        int[] iArr = b;
        if (iArr == null) {
            iArr = new int[values().length];
            try {
                iArr[CBAnimationTypeBounce.ordinal()] = 3;
            } catch (NoSuchFieldError e) {
            }
            try {
                iArr[CBAnimationTypeNone.ordinal()] = 1;
            } catch (NoSuchFieldError e2) {
            }
            try {
                iArr[CBAnimationTypePerspectiveRotate.ordinal()] = 2;
            } catch (NoSuchFieldError e3) {
            }
            try {
                iArr[CBAnimationTypePerspectiveZoom.ordinal()] = 4;
            } catch (NoSuchFieldError e4) {
            }
            try {
                iArr[CBAnimationTypeSlideFromBottom.ordinal()] = 5;
            } catch (NoSuchFieldError e5) {
            }
            try {
                iArr[CBAnimationTypeSlideFromTop.ordinal()] = 6;
            } catch (NoSuchFieldError e6) {
            }
            b = iArr;
        }
        return iArr;
    }

    public static void a(b bVar, com.chartboost.sdk.impl.a aVar) {
        a(bVar, aVar, null);
    }

    public static void a(b bVar, com.chartboost.sdk.impl.a aVar, a aVar2) {
        b(bVar, aVar, aVar2, true);
    }

    public static void b(b bVar, com.chartboost.sdk.impl.a aVar, a aVar2) {
        c(bVar, aVar, aVar2, false);
    }

    private static void b(final b bVar, final com.chartboost.sdk.impl.a aVar, final a aVar2, final Boolean bool) {
        final View viewC;
        if (aVar != null && aVar.h != null && (viewC = aVar.h.c()) != null) {
            ViewTreeObserver viewTreeObserver = viewC.getViewTreeObserver();
            if (viewTreeObserver.isAlive()) {
                viewTreeObserver.addOnGlobalLayoutListener(new n$1(viewC, bVar, aVar, aVar2, bool));
            }
        }
    }

    static void a(b bVar, com.chartboost.sdk.impl.a aVar, a aVar2, Boolean bool) {
        c(bVar, aVar, aVar2, bool);
    }

    private static void c(b bVar, final com.chartboost.sdk.impl.a aVar, final a aVar2, Boolean bool) {
        View viewC;
        float f;
        float f2;
        float f3;
        float f4;
        float f5;
        float f6;
        p pVar;
        ScaleAnimation scaleAnimation;
        TranslateAnimation translateAnimation;
        p pVar2;
        ScaleAnimation scaleAnimation2;
        TranslateAnimation translateAnimation2;
        AnimationSet animationSet = new AnimationSet(true);
        animationSet.addAnimation(new AlphaAnimation(1.0f, 1.0f));
        if (aVar != null && aVar.h != null && (viewC = aVar.h.c()) != null) {
            float width = viewC.getWidth();
            float height = viewC.getHeight();
            float f7 = (1.0f - 0.4f) / 2.0f;
            CBOrientation.Difference forcedOrientationDifference = Chartboost.sharedChartboost().getForcedOrientationDifference();
            switch (b()[bVar.ordinal()]) {
                case 2:
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 2:
                            pVar = bool.booleanValue() ? new p(60.0f, 0.0f, width / 2.0f, height / 2.0f, false) : new p(0.0f, -60.0f, width / 2.0f, height / 2.0f, false);
                            break;
                        case 3:
                            pVar = bool.booleanValue() ? new p(60.0f, 0.0f, width / 2.0f, height / 2.0f, true) : new p(0.0f, -60.0f, width / 2.0f, height / 2.0f, true);
                            break;
                        case 4:
                            pVar = bool.booleanValue() ? new p(-60.0f, 0.0f, width / 2.0f, height / 2.0f, false) : new p(0.0f, 60.0f, width / 2.0f, height / 2.0f, false);
                            break;
                        default:
                            if (bool.booleanValue()) {
                                pVar = new p(-60.0f, 0.0f, width / 2.0f, height / 2.0f, true);
                            } else {
                                pVar = new p(0.0f, 60.0f, width / 2.0f, height / 2.0f, true);
                            }
                            break;
                    }
                    pVar.setDuration(600L);
                    pVar.setFillAfter(true);
                    animationSet.addAnimation(pVar);
                    if (bool.booleanValue()) {
                        scaleAnimation = new ScaleAnimation(0.4f, 1.0f, 0.4f, 1.0f);
                    } else {
                        scaleAnimation = new ScaleAnimation(1.0f, 0.4f, 1.0f, 0.4f);
                    }
                    scaleAnimation.setDuration(600L);
                    scaleAnimation.setFillAfter(true);
                    animationSet.addAnimation(scaleAnimation);
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 2:
                            translateAnimation = bool.booleanValue() ? new TranslateAnimation(width * f7, 0.0f, (-height) * 0.4f, 0.0f) : new TranslateAnimation(0.0f, width * f7, 0.0f, height);
                            break;
                        case 3:
                            translateAnimation = !bool.booleanValue() ? new TranslateAnimation(0.0f, (-width) * 0.4f, 0.0f, height * f7) : new TranslateAnimation(width, 0.0f, height * f7, 0.0f);
                            break;
                        case 4:
                            translateAnimation = !bool.booleanValue() ? new TranslateAnimation(0.0f, width * f7, 0.0f, (-height) * 0.4f) : new TranslateAnimation(width * f7, 0.0f, height, 0.0f);
                            break;
                        default:
                            if (bool.booleanValue()) {
                                translateAnimation = new TranslateAnimation((-width) * 0.4f, 0.0f, height * f7, 0.0f);
                            } else {
                                translateAnimation = new TranslateAnimation(0.0f, width, 0.0f, height * f7);
                            }
                            break;
                    }
                    translateAnimation.setDuration(600L);
                    translateAnimation.setFillAfter(true);
                    animationSet.addAnimation(translateAnimation);
                    break;
                case 3:
                    if (bool.booleanValue()) {
                        ScaleAnimation scaleAnimation3 = new ScaleAnimation(0.6f, 1.1f, 0.6f, 1.1f, 1, 0.5f, 1, 0.5f);
                        scaleAnimation3.setDuration(Math.round(600 * 0.6f));
                        scaleAnimation3.setStartOffset(0L);
                        scaleAnimation3.setFillAfter(true);
                        animationSet.addAnimation(scaleAnimation3);
                        ScaleAnimation scaleAnimation4 = new ScaleAnimation(1.0f, 0.81818175f, 1.0f, 0.81818175f, 1, 0.5f, 1, 0.5f);
                        scaleAnimation4.setDuration(Math.round(600 * 0.19999999f));
                        scaleAnimation4.setStartOffset(Math.round(600 * 0.6f));
                        scaleAnimation4.setFillAfter(true);
                        animationSet.addAnimation(scaleAnimation4);
                        ScaleAnimation scaleAnimation5 = new ScaleAnimation(1.0f, 1.1111112f, 1.0f, 1.1111112f, 1, 0.5f, 1, 0.5f);
                        scaleAnimation5.setDuration(Math.round(600 * 0.099999964f));
                        scaleAnimation5.setStartOffset(Math.round(600 * 0.8f));
                        scaleAnimation5.setFillAfter(true);
                        animationSet.addAnimation(scaleAnimation5);
                    } else {
                        ScaleAnimation scaleAnimation6 = new ScaleAnimation(1.0f, 0.0f, 1.0f, 0.0f, 1, 0.5f, 1, 0.5f);
                        scaleAnimation6.setDuration(600L);
                        scaleAnimation6.setStartOffset(0L);
                        scaleAnimation6.setFillAfter(true);
                        animationSet.addAnimation(scaleAnimation6);
                    }
                    break;
                case 4:
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 2:
                            pVar2 = bool.booleanValue() ? new p(-60.0f, 0.0f, width / 2.0f, height / 2.0f, true) : new p(0.0f, 60.0f, width / 2.0f, height / 2.0f, true);
                            break;
                        case 3:
                            pVar2 = bool.booleanValue() ? new p(60.0f, 0.0f, width / 2.0f, height / 2.0f, false) : new p(0.0f, -60.0f, width / 2.0f, height / 2.0f, false);
                            break;
                        case 4:
                            pVar2 = bool.booleanValue() ? new p(60.0f, 0.0f, width / 2.0f, height / 2.0f, true) : new p(0.0f, -60.0f, width / 2.0f, height / 2.0f, true);
                            break;
                        default:
                            if (bool.booleanValue()) {
                                pVar2 = new p(-60.0f, 0.0f, width / 2.0f, height / 2.0f, false);
                            } else {
                                pVar2 = new p(0.0f, 60.0f, width / 2.0f, height / 2.0f, false);
                            }
                            break;
                    }
                    pVar2.setDuration(600L);
                    pVar2.setFillAfter(true);
                    animationSet.addAnimation(pVar2);
                    if (bool.booleanValue()) {
                        scaleAnimation2 = new ScaleAnimation(0.4f, 1.0f, 0.4f, 1.0f);
                    } else {
                        scaleAnimation2 = new ScaleAnimation(1.0f, 0.4f, 1.0f, 0.4f);
                    }
                    scaleAnimation2.setDuration(600L);
                    scaleAnimation2.setFillAfter(true);
                    animationSet.addAnimation(scaleAnimation2);
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 2:
                            translateAnimation2 = !bool.booleanValue() ? new TranslateAnimation(0.0f, (-width) * 0.4f, 0.0f, height * f7) : new TranslateAnimation(width, 0.0f, height * f7, 0.0f);
                            break;
                        case 3:
                            translateAnimation2 = !bool.booleanValue() ? new TranslateAnimation(0.0f, width * f7, 0.0f, (-height) * 0.4f) : new TranslateAnimation(width * f7, 0.0f, height, 0.0f);
                            break;
                        case 4:
                            translateAnimation2 = bool.booleanValue() ? new TranslateAnimation((-width) * 0.4f, 0.0f, height * f7, 0.0f) : new TranslateAnimation(0.0f, width, 0.0f, height * f7);
                            break;
                        default:
                            if (bool.booleanValue()) {
                                translateAnimation2 = new TranslateAnimation(width * f7, 0.0f, (-height) * 0.4f, 0.0f);
                            } else {
                                translateAnimation2 = new TranslateAnimation(0.0f, width * f7, 0.0f, height);
                            }
                            break;
                    }
                    translateAnimation2.setDuration(600L);
                    translateAnimation2.setFillAfter(true);
                    animationSet.addAnimation(translateAnimation2);
                    break;
                case 5:
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 1:
                            f6 = bool.booleanValue() ? height : 0.0f;
                            if (bool.booleanValue()) {
                                height = 0.0f;
                            }
                            f4 = 0.0f;
                            f5 = 0.0f;
                            break;
                        case 2:
                            float f8 = bool.booleanValue() ? -width : 0.0f;
                            f4 = bool.booleanValue() ? 0.0f : -width;
                            height = 0.0f;
                            f5 = f8;
                            f6 = 0.0f;
                            break;
                        case 3:
                            f6 = bool.booleanValue() ? -height : 0.0f;
                            height = bool.booleanValue() ? 0.0f : -height;
                            f5 = 0.0f;
                            f4 = 0.0f;
                            break;
                        case 4:
                            float f9 = bool.booleanValue() ? width : 0.0f;
                            if (bool.booleanValue()) {
                                width = 0.0f;
                            }
                            height = 0.0f;
                            f4 = width;
                            f5 = f9;
                            f6 = 0.0f;
                            break;
                        default:
                            height = 0.0f;
                            f6 = 0.0f;
                            f4 = 0.0f;
                            f5 = 0.0f;
                            break;
                    }
                    TranslateAnimation translateAnimation3 = new TranslateAnimation(f5, f4, f6, height);
                    translateAnimation3.setDuration(600L);
                    translateAnimation3.setFillAfter(true);
                    animationSet.addAnimation(translateAnimation3);
                    break;
                case 6:
                    switch (a()[forcedOrientationDifference.ordinal()]) {
                        case 1:
                            f3 = bool.booleanValue() ? -height : 0.0f;
                            f = bool.booleanValue() ? 0.0f : -height;
                            width = 0.0f;
                            f2 = 0.0f;
                            break;
                        case 2:
                            float f10 = bool.booleanValue() ? width : 0.0f;
                            if (bool.booleanValue()) {
                                width = 0.0f;
                            }
                            f = 0.0f;
                            f2 = f10;
                            f3 = 0.0f;
                            break;
                        case 3:
                            f3 = bool.booleanValue() ? height : 0.0f;
                            if (bool.booleanValue()) {
                                height = 0.0f;
                            }
                            f = height;
                            width = 0.0f;
                            f2 = 0.0f;
                            break;
                        case 4:
                            float f11 = bool.booleanValue() ? -width : 0.0f;
                            width = bool.booleanValue() ? 0.0f : -width;
                            f = 0.0f;
                            f2 = f11;
                            f3 = 0.0f;
                            break;
                        default:
                            f = 0.0f;
                            f3 = 0.0f;
                            width = 0.0f;
                            f2 = 0.0f;
                            break;
                    }
                    TranslateAnimation translateAnimation4 = new TranslateAnimation(f2, width, f3, f);
                    translateAnimation4.setDuration(600L);
                    translateAnimation4.setFillAfter(true);
                    animationSet.addAnimation(translateAnimation4);
                    break;
            }
            animationSet.setAnimationListener(new n$2(aVar2, aVar));
            viewC.startAnimation(animationSet);
        }
    }
}
