package com.jirbo.adcolony;

import java.io.File;

class Dir {
    Dir() {
    }

    public static boolean delete(File path) {
        if (path.exists()) {
            File[] files = path.listFiles();
            for (int i = 0; i < files.length; i++) {
                if (files[i].isDirectory()) {
                    delete(files[i]);
                } else {
                    files[i].delete();
                }
            }
        }
        return path.delete();
    }
}
