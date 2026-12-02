package com.google.android.gms;

// compile-only: the dex R (non-final, the original reads every field with getstatic) plus the 11 fields three gms classes read that the dex R doesn't have (getstatic of
// missing fields in the original). only those three files compile against it (see USERS).

public final class R {

    public static final class attr {
        public static int cameraBearing = 0x7f010001;
        public static int cameraTargetLat = 0x7f010002;
        public static int cameraTargetLng = 0x7f010003;
        public static int cameraTilt = 0x7f010004;
        public static int cameraZoom = 0x7f010005;
        public static int mapType = 0x7f010000;
        public static int uiCompass = 0x7f010006;
        public static int uiRotateGestures = 0x7f010007;
        public static int uiScrollGestures = 0x7f010008;
        public static int uiTiltGestures = 0x7f010009;
        public static int uiZoomControls = 0x7f01000a;
        public static int uiZoomGestures = 0x7f01000b;
        public static int useViewLifecycle = 0x7f01000c;
        public static int zOrderOnTop = 0x7f01000d;
    }

    public static final class color {
        public static int common_signin_btn_text_dark;
        public static int common_signin_btn_text_light;
        public static int common_signin_btn_dark_text_default = 0x7f030000;
        public static int common_signin_btn_dark_text_disabled = 0x7f030002;
        public static int common_signin_btn_dark_text_pressed = 0x7f030001;
        public static int common_signin_btn_default_background = 0x7f030006;
        public static int common_signin_btn_light_text_default = 0x7f030003;
        public static int common_signin_btn_light_text_disabled = 0x7f030005;
        public static int common_signin_btn_light_text_pressed = 0x7f030004;
    }

    public static final class id {
        public static int none = 0x7f040000;
        public static int normal = 0x7f040001;
        public static int satellite = 0x7f040002;
        public static int terrain = 0x7f040003;
    }

    public static final class string {
        public static int auth_client_availability_notification_title;
        public static int auth_client_play_services_err_notification_msg;
        public static int auth_client_requested_by_msg;
        public static int common_google_play_services_unsupported_text;
        public static int common_google_play_services_unsupported_title;
        public static int common_google_play_services_enable_button = 0x7f050006;
        public static int common_google_play_services_enable_text = 0x7f050005;
        public static int common_google_play_services_enable_title = 0x7f050004;
        public static int common_google_play_services_install_button = 0x7f050003;
        public static int common_google_play_services_install_text_phone = 0x7f050001;
        public static int common_google_play_services_install_text_tablet = 0x7f050002;
        public static int common_google_play_services_install_title = 0x7f050000;
        public static int common_google_play_services_unknown_issue = 0x7f050009;
        public static int common_google_play_services_update_button = 0x7f05000a;
        public static int common_google_play_services_update_text = 0x7f050008;
        public static int common_google_play_services_update_title = 0x7f050007;
        public static int common_signin_button_text = 0x7f05000b;
        public static int common_signin_button_text_long = 0x7f05000c;
    }

    public static final class styleable {
        public static int[] MapAttrs = {2130771968, 2130771969, 2130771970, 2130771971, 2130771972, 2130771973, 2130771974, 2130771975, 2130771976, 2130771977, 2130771978, 2130771979, 2130771980, 2130771981};
        public static int MapAttrs_cameraBearing = 0x00000001;
        public static int MapAttrs_cameraTargetLat = 0x00000002;
        public static int MapAttrs_cameraTargetLng = 0x00000003;
        public static int MapAttrs_cameraTilt = 0x00000004;
        public static int MapAttrs_cameraZoom = 0x00000005;
        public static int MapAttrs_mapType = 0x00000000;
        public static int MapAttrs_uiCompass = 0x00000006;
        public static int MapAttrs_uiRotateGestures = 0x00000007;
        public static int MapAttrs_uiScrollGestures = 0x00000008;
        public static int MapAttrs_uiTiltGestures = 0x00000009;
        public static int MapAttrs_uiZoomControls = 0x0000000a;
        public static int MapAttrs_uiZoomGestures = 0x0000000b;
        public static int MapAttrs_useViewLifecycle = 0x0000000c;
        public static int MapAttrs_zOrderOnTop = 0x0000000d;
    }
    public static final class drawable {
        public static int common_signin_btn_icon_dark;
        public static int common_signin_btn_icon_light;
        public static int common_signin_btn_text_dark;
        public static int common_signin_btn_text_light;
    }
}
