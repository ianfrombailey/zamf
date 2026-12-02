package com.glu.plugins.logging;

import android.util.Log;
import java.util.logging.Handler;
import java.util.logging.Level;
import java.util.logging.LogRecord;

// java.util.logging to logcat. "com.glu.plugins.x" loggers get the tag "ateam.x".
public class LoggingHandler extends Handler {
    private static final String PLUGINS_TAG_PREFIX = "com.glu.plugins.";
    private static final String SHORT_PLUGINS_TAG_PREFIX = "ateam.";

    @Override
    public void close() {
    }

    @Override
    public void flush() {
    }

    @Override
    public void publish(LogRecord record) {
        int level = getAndroidLevel(record.getLevel());
        String tag = trimTag(record.getLoggerName());
        try {
            String message = getFormatter().format(record);
            Log.println(level, tag, message);
        } catch (RuntimeException e) {
            Log.e(getClass().getSimpleName(), "Error logging message.", e);
        }
    }

    private String trimTag(String tag) {
        if (tag != null && tag.startsWith(PLUGINS_TAG_PREFIX)) {
            return SHORT_PLUGINS_TAG_PREFIX + tag.substring(PLUGINS_TAG_PREFIX.length());
        }
        return tag;
    }

    // severe, warning, info, fine and below.
    private static int getAndroidLevel(Level level) {
        int value = level.intValue();
        if (value >= 1000) {
            return Log.ERROR;
        }
        if (value >= 900) {
            return Log.WARN;
        }
        if (value >= 800) {
            return Log.INFO;
        }
        if (value >= 500) {
            return Log.DEBUG;
        }
        return Log.VERBOSE;
    }
}
