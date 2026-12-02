package com.jirbo.adcolony;

import java.util.HashMap;
import java.util.Iterator;

class StateManager {
    static boolean empty;
    static volatile boolean loaded;
    static Object lock;
    static HashMap<String, Long> old_timestamps;
    static HashMap<String, ZoneState> old_zone_state;
    static HashMap<String, Long> timestamps;
    static HashMap<String, ZoneState> zone_state;

    StateManager() {
    }

    static void configure() {
        if (!loaded) {
            empty = true;
            lock = new Object();
            timestamps = new HashMap<>();
            old_timestamps = new HashMap<>();
            zone_state = new HashMap<>();
            old_zone_state = new HashMap<>();
            try {
                JSON.JSObject properties = JSON.load("state.properties");
                if (properties.contains("timestamps")) {
                    JSON.JSObject data = properties.get("timestamps");
                    for (String key : data.keys()) {
                        old_timestamps.put(key, Long.valueOf(data.getLong(key)));
                    }
                }
                if (properties.contains("zone_state")) {
                    JSON.JSObject data2 = properties.get("zone_state");
                    Iterator<String> it = data2.keys().iterator();
                    while (it.hasNext()) {
                        ZoneState state = new ZoneState(data2.get(it.next()));
                        old_zone_state.put(state.zone_id, state);
                    }
                }
            } catch (Exception e) {
            }
            loaded = true;
        }
    }

    static void unload() {
        if (loaded) {
            saveState();
            synchronized (lock) {
                loaded = false;
            }
        }
    }

    static void saveState() {
        if (loaded) {
            synchronized (lock) {
                try {
                    JSON.JSObject properties = new JSON.JSObject();
                    JSON.JSObject tstamps = new JSON.JSObject();
                    properties.set("timestamps", tstamps);
                    for (String key : timestamps.keySet()) {
                        tstamps.set(key, new JSON.JSNumber(timestamps.get(key).longValue()));
                    }
                    JSON.JSObject zone_state_obj = new JSON.JSObject();
                    properties.set("zone_state", zone_state_obj);
                    for (ZoneState info : zone_state.values()) {
                        empty = false;
                        JSON.JSObject info_obj = new JSON.JSObject();
                        zone_state_obj.set(info.zone_id, info_obj);
                        info.store(info_obj);
                    }
                    if (!empty) {
                        properties.save("state.properties");
                        AdColony.logInfo("Saved state.properties.");
                    }
                } catch (Exception e) {
                    AdColony.logError("Failed to save state.properties");
                }
            }
        }
    }

    static long getTimestamp(String key) {
        long result;
        synchronized (lock) {
            if (timestamps.containsKey(key)) {
                result = timestamps.get(key).longValue();
            } else {
                result = 0;
                if (old_timestamps.containsKey(key)) {
                    result = old_timestamps.get(key).longValue();
                }
                timestamps.put(key, Long.valueOf(result));
            }
        }
        return result;
    }

    static void setTimestamp(String key, long value) {
        synchronized (lock) {
            timestamps.put(key, Long.valueOf(value));
        }
    }

    static ZoneState findZoneState(String zone_id) {
        ZoneState state = zone_state.get(zone_id);
        if (state != null) {
            return state;
        }
        ZoneState state2 = old_zone_state.get(zone_id);
        if (state2 == null) {
            state2 = new ZoneState(zone_id);
        }
        zone_state.put(zone_id, state2);
        return state2;
    }

    static void setCurVCPlays(String zone_id, int value) {
        synchronized (lock) {
            findZoneState(zone_id).cur_vc_plays = value;
        }
        saveState();
    }

    static int getCurVCPlays(String zone_id) {
        int i;
        synchronized (lock) {
            i = findZoneState(zone_id).cur_vc_plays;
        }
        return i;
    }

    static void setPlaylistIndex(String zone_id, int value) {
        synchronized (lock) {
            findZoneState(zone_id).playlist_index = value;
        }
    }

    static int getPlaylistIndex(String zone_id) {
        int i;
        synchronized (lock) {
            i = findZoneState(zone_id).playlist_index;
        }
        return i;
    }

    static void setCurPlays(String zone_id, int value) {
        synchronized (lock) {
            findZoneState(zone_id).cur_plays = value;
        }
    }

    static int getCurPlays(String zone_id) {
        int i;
        synchronized (lock) {
            i = findZoneState(zone_id).cur_plays;
        }
        return i;
    }

    static void clearCurPlays() {
        synchronized (lock) {
            for (ZoneState state : zone_state.values()) {
                state.cur_plays = 0;
            }
            for (ZoneState state2 : old_zone_state.values()) {
                state2.cur_plays = 0;
            }
        }
    }

    static void setCurInterval(String zone_id, int value) {
        synchronized (lock) {
            findZoneState(zone_id).cur_interval = value;
        }
    }

    static int getCurInterval(String zone_id) {
        int i;
        synchronized (lock) {
            i = findZoneState(zone_id).cur_interval;
        }
        return i;
    }

    static void setLastVCPlayDate(String zone_id, String value) {
        synchronized (lock) {
            findZoneState(zone_id).last_vc_date = value;
        }
    }

    static String getLastVCPlayDate(String zone_id) {
        String str;
        synchronized (lock) {
            str = findZoneState(zone_id).last_vc_date;
        }
        return str;
    }

    static void setLastSession(String zone_id, long value) {
        synchronized (lock) {
            findZoneState(zone_id).last_session = value;
        }
    }

    static Long getLastSession(String zone_id) {
        Long lValueOf;
        synchronized (lock) {
            lValueOf = Long.valueOf(findZoneState(zone_id).last_session);
        }
        return lValueOf;
    }

    static class ZoneState {
        int cur_interval;
        int cur_plays;
        int cur_vc_plays;
        int cur_video_plays;
        long last_session;
        String last_vc_date;
        int playlist_index;
        String zone_id;

        ZoneState(String zone_id) {
            this.last_vc_date = "never";
            this.zone_id = zone_id;
        }

        ZoneState(JSON.JSObject json) {
            this.last_vc_date = "never";
            this.zone_id = json.getString("zone_id");
            this.last_vc_date = json.getString("last_vc_date");
            this.cur_vc_plays = json.getInt("cur_vc_plays");
            this.playlist_index = json.getInt("playlist_index", 0);
            this.last_session = json.getLong("last_session");
            this.cur_plays = 0;
            this.cur_interval = 0;
        }

        void store(JSON.JSObject json) {
            json.set("zone_id", this.zone_id);
            json.set("last_vc_date", this.last_vc_date);
            json.set("cur_vc_plays", this.cur_vc_plays);
            json.set("playlist_index", this.playlist_index);
            json.set("last_session", this.last_session);
        }
    }
}
