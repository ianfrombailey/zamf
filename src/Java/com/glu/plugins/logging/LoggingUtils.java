package com.glu.plugins.logging;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.Properties;
import java.util.logging.Handler;
import java.util.logging.Level;
import java.util.logging.Logger;

public class LoggingUtils {
    // the root logger goes to logcat only; everything with debug, nothing without.
    public static void initLoggers(boolean debug) {
        Logger root = Logger.getLogger("");
        for (Handler handler : root.getHandlers()) {
            root.removeHandler(handler);
        }
        Handler h = new LoggingHandler();
        h.setFormatter(new LoggingFormatter());
        root.addHandler(h);
        if (debug) {
            root.setLevel(Level.ALL);
        } else {
            root.setLevel(Level.OFF);
        }
    }

    // "log.level.<logger>=<level>" lines set logger levels.
    public static void loadLoggersFromProperties(File path) throws IOException {
        Properties p = new Properties();
        InputStream stream = new FileInputStream(path);
        try {
            p.load(stream);
            for (String key : p.stringPropertyNames()) {
                if (key != null && key.startsWith("log.level.")) {
                    String val = p.getProperty(key);
                    if (val != null) {
                        String loggerName = key.substring("log.level.".length());
                        Level level = Level.parse(val);
                        Logger.getLogger(loggerName).setLevel(level);
                    }
                }
            }
        } finally {
            stream.close();
        }
    }
}
