package com.glu.plugins.ainapppurchase;

import android.content.Context;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteOpenHelper;

public class InAppPurchaseOpenHelper extends SQLiteOpenHelper {
    private static final String DATABASE_NAME = "AInAppPurchase.db";
    private static final int DATABASE_VERSION = 2;

    public InAppPurchaseOpenHelper(Context context) {
        super(context, DATABASE_NAME, (SQLiteDatabase.CursorFactory) null, 2);
    }

    @Override
    public void onCreate(SQLiteDatabase db) {
        db.execSQL("CREATE TABLE unconsumed (id INTEGER PRIMARY KEY AUTOINCREMENT, token TEXT UNIQUE);");
    }

    @Override
    public void onUpgrade(SQLiteDatabase db, int oldVersion, int newVersion) {
    }
}
