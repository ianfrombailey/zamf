package com.amazon.ags.jni.whispersync;

import com.amazon.ags.client.whispersync.savedgame.FileBackedSummaryRepository;
import java.io.File;
import java.io.FilenameFilter;

public class SimpleExclusionFilter implements FilenameFilter {
    private String mExclusionRegex;

    SimpleExclusionFilter(String exclusionRegex) {
        this.mExclusionRegex = exclusionRegex;
    }

    @Override
    public boolean accept(File dir, String name) {
        boolean isDir = new File(dir, name).isDirectory();
        if (isDir) {
            return (name.matches(this.mExclusionRegex) || name.equals("cache") || name.equals("lib") || name.equals(FileBackedSummaryRepository.AMAZON_GAMES_DIR_NAME)) ? false : true;
        }
        return !name.matches(this.mExclusionRegex);
    }
}
