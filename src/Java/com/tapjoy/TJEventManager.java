package com.tapjoy;

import java.util.LinkedHashMap;
import java.util.Map;

public class TJEventManager {
    private static Map<String, TJEvent> eventsTable = new LinkedHashMap<String, TJEvent>() {
        private static final long serialVersionUID = 5794666578643304105L;

        @Override
        protected boolean removeEldestEntry(Map.Entry<String, TJEvent> eldest) {
            return size() > 20;
        }
    };

    public static TJEvent get(String guid) {
        return eventsTable.get(guid);
    }

    public static void put(String guid, TJEvent event) {
        eventsTable.put(guid, event);
    }

    public static void remove(String guid) {
        eventsTable.remove(guid);
    }
}
