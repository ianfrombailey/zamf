package com.tapjoy.mraid.controller;

import android.content.Context;
import android.os.Parcel;
import android.os.Parcelable;
import com.tapjoy.mraid.util.NavigationStringEnum;
import com.tapjoy.mraid.util.TransitionStringEnum;
import com.tapjoy.mraid.view.MraidView;
import java.lang.reflect.Field;
import java.lang.reflect.Type;
import org.json.JSONException;
import org.json.JSONObject;

public abstract class Abstract {
    private static final String BOOLEAN_TYPE = "boolean";
    public static final String EXIT = "exit";
    private static final String FLOAT_TYPE = "float";
    public static final String FULL_SCREEN = "fullscreen";
    private static final String INT_TYPE = "int";
    private static final String NAVIGATION_TYPE = "class com.tapjoy.mraid.util.NavigationStringEnum";
    private static final String STRING_TYPE = "class java.lang.String";
    public static final String STYLE_NORMAL = "normal";
    private static final String TRANSITION_TYPE = "class com.tapjoy.mraid.util.TransitionStringEnum";
    protected Context mContext;
    protected MraidView mMraidView;

    public abstract void stopAllListeners();

    public static class PlayerProperties extends ReflectedParcelable {
        public static final Parcelable.Creator<PlayerProperties> CREATOR = new Parcelable.Creator<PlayerProperties>() {
            @Override
            public PlayerProperties createFromParcel(Parcel in) {
                return new PlayerProperties(in);
            }

            @Override
            public PlayerProperties[] newArray(int size) {
                return new PlayerProperties[size];
            }
        };
        public boolean audioMuted;
        public boolean autoPlay;
        public boolean doLoop;
        public boolean inline;
        public boolean showControl;
        public String startStyle;
        public String stopStyle;

        public PlayerProperties() {
            this.showControl = true;
            this.autoPlay = true;
            this.audioMuted = false;
            this.doLoop = false;
            this.stopStyle = Abstract.STYLE_NORMAL;
            this.startStyle = Abstract.STYLE_NORMAL;
            this.inline = false;
        }

        public PlayerProperties(Parcel in) {
            super(in);
        }

        public void setStopStyle(String style) {
            this.stopStyle = style;
        }

        public void setProperties(boolean audioMuted, boolean autoPlay, boolean controls, boolean inline, boolean loop, String startStyle, String stopStyle) {
            this.autoPlay = autoPlay;
            this.showControl = controls;
            this.doLoop = loop;
            this.audioMuted = audioMuted;
            this.startStyle = startStyle;
            this.stopStyle = stopStyle;
            this.inline = inline;
        }

        public void muteAudio() {
            this.audioMuted = true;
        }

        public boolean isAutoPlay() {
            return this.autoPlay == true;
        }

        public boolean showControl() {
            return this.showControl;
        }

        public boolean doLoop() {
            return this.doLoop;
        }

        public boolean doMute() {
            return this.audioMuted;
        }

        public boolean exitOnComplete() {
            return this.stopStyle.equalsIgnoreCase(Abstract.EXIT);
        }

        public boolean isFullScreen() {
            return this.startStyle.equalsIgnoreCase(Abstract.FULL_SCREEN);
        }
    }

    public static class Dimensions extends ReflectedParcelable {
        public static final Parcelable.Creator<Dimensions> CREATOR = new Parcelable.Creator<Dimensions>() {
            @Override
            public Dimensions createFromParcel(Parcel in) {
                return new Dimensions(in);
            }

            @Override
            public Dimensions[] newArray(int size) {
                return new Dimensions[size];
            }
        };
        public int height;
        public int width;
        public int x;
        public int y;

        public Dimensions() {
            this.x = -1;
            this.y = -1;
            this.width = -1;
            this.height = -1;
        }

        protected Dimensions(Parcel in) {
            super(in);
        }
    }

    public static class Properties extends ReflectedParcelable {
        public static final Parcelable.Creator<Properties> CREATOR = new Parcelable.Creator<Properties>() {
            @Override
            public Properties createFromParcel(Parcel in) {
                return new Properties(in);
            }

            @Override
            public Properties[] newArray(int size) {
                return new Properties[size];
            }
        };
        public int backgroundColor;
        public float backgroundOpacity;
        public boolean isModal;
        public boolean lockOrientation;
        public boolean useBackground;
        public boolean useCustomClose;

        protected Properties(Parcel in) {
            super(in);
        }

        public Properties() {
            this.useBackground = false;
            this.backgroundColor = 0;
            this.backgroundOpacity = 0.0f;
            this.isModal = false;
            this.lockOrientation = false;
            this.useCustomClose = false;
        }
    }

    public Abstract(MraidView adView, Context context) {
        this.mMraidView = adView;
        this.mContext = context;
    }

    protected static Object getFromJSON(JSONObject json, Class<?> c) throws IllegalAccessException, InstantiationException, NumberFormatException, NullPointerException {
        int iVal;
        Field[] fields = c.getDeclaredFields();
        Object obj = c.newInstance();
        for (Field f : fields) {
            String name = f.getName();
            String JSONName = name.replace('_', '-');
            Type type = f.getType();
            String typeStr = type.toString();
            try {
                if (typeStr.equals(INT_TYPE)) {
                    String value = json.getString(JSONName).toLowerCase();
                    if (value.startsWith("#")) {
                        iVal = -1;
                        try {
                            if (value.startsWith("#0x")) {
                                iVal = Integer.decode(value.substring(1)).intValue();
                            } else {
                                iVal = Integer.parseInt(value.substring(1), 16);
                            }
                        } catch (NumberFormatException e) {
                        }
                    } else {
                        iVal = Integer.parseInt(value);
                    }
                    f.set(obj, Integer.valueOf(iVal));
                } else if (typeStr.equals(STRING_TYPE)) {
                    String value2 = json.getString(JSONName);
                    f.set(obj, value2);
                } else if (typeStr.equals(BOOLEAN_TYPE)) {
                    boolean value3 = json.getBoolean(JSONName);
                    f.set(obj, Boolean.valueOf(value3));
                } else if (typeStr.equals(FLOAT_TYPE)) {
                    float value4 = Float.parseFloat(json.getString(JSONName));
                    f.set(obj, Float.valueOf(value4));
                } else if (typeStr.equals(NAVIGATION_TYPE)) {
                    NavigationStringEnum value5 = NavigationStringEnum.fromString(json.getString(JSONName));
                    f.set(obj, value5);
                } else if (typeStr.equals(TRANSITION_TYPE)) {
                    TransitionStringEnum value6 = TransitionStringEnum.fromString(json.getString(JSONName));
                    f.set(obj, value6);
                }
            } catch (JSONException e2) {
                e2.printStackTrace();
            }
        }
        return obj;
    }

    public static class ReflectedParcelable implements Parcelable {
        public ReflectedParcelable() {
        }

        @Override
        public int describeContents() {
            return 0;
        }

        protected ReflectedParcelable(Parcel in) {
            Class<?> c = getClass();
            Field[] fields = c.getDeclaredFields();
            for (Field f : fields) {
                try {
                    Class<?> type = f.getType();
                    if (type.isEnum()) {
                        String typeStr = type.toString();
                        if (typeStr.equals(Abstract.NAVIGATION_TYPE)) {
                            f.set(this, NavigationStringEnum.fromString(in.readString()));
                        } else if (typeStr.equals(Abstract.TRANSITION_TYPE)) {
                            f.set(this, TransitionStringEnum.fromString(in.readString()));
                        }
                    } else {
                        Object dt = f.get(this);
                        if (!(dt instanceof Parcelable.Creator)) {
                            f.set(this, in.readValue(null));
                        }
                    }
                } catch (IllegalAccessException e) {
                    e.printStackTrace();
                    return;
                } catch (IllegalArgumentException e2) {
                    e2.printStackTrace();
                    return;
                }
            }
        }

        @Override
        public void writeToParcel(Parcel out, int flags1) {
            Class<?> c = getClass();
            Field[] fields = c.getDeclaredFields();
            for (Field f : fields) {
                try {
                    Class<?> type = f.getType();
                    if (type.isEnum()) {
                        String typeStr = type.toString();
                        if (typeStr.equals(Abstract.NAVIGATION_TYPE)) {
                            out.writeString(((NavigationStringEnum) f.get(this)).getText());
                        } else if (typeStr.equals(Abstract.TRANSITION_TYPE)) {
                            out.writeString(((TransitionStringEnum) f.get(this)).getText());
                        }
                    } else {
                        Object dt = f.get(this);
                        if (!(dt instanceof Parcelable.Creator)) {
                            out.writeValue(dt);
                        }
                    }
                } catch (IllegalAccessException e) {
                    e.printStackTrace();
                    return;
                } catch (IllegalArgumentException e2) {
                    e2.printStackTrace();
                    return;
                }
            }
        }
    }
}
