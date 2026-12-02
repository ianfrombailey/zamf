package com.sessionm.a;

import android.content.ContentValues;
import android.content.Context;
import android.database.Cursor;
import android.database.DatabaseUtils;
import android.database.SQLException;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteOpenHelper;
import android.util.Base64;
import android.util.Log;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.util.ArrayList;
import java.util.List;

public class e extends SQLiteOpenHelper implements j {
    private static final String d = "requests";
    private static final String e = "CREATE TABLE requests(id INTEGER PRIMARY KEY AUTOINCREMENT, uniqueId TEXT, data BLOB);";
    static final boolean g;
    SQLiteDatabase f;

    static {
        g = !e.class.desiredAssertionStatus();
    }

    public e(Context context, String str) {
        super(context, str, (SQLiteDatabase.CursorFactory) null, 1);
        this.f = getWritableDatabase();
    }

    // stores a request: serialized, base64, one row per request id
    @Override
    public void a(f fVar) throws k {
        ByteArrayOutputStream byteArrayOutputStream = new ByteArrayOutputStream();
        ObjectOutputStream objectOutputStream = null;
        String strEncodeToString;
        try {
            objectOutputStream = new ObjectOutputStream(byteArrayOutputStream);
            objectOutputStream.writeObject(fVar);
            strEncodeToString = Base64.encodeToString(byteArrayOutputStream.toByteArray(), 0);
        } catch (IOException e) {
            throw new k("Error serializing request.", e);
        } finally {
            try {
                objectOutputStream.close();
                byteArrayOutputStream.close();
            } catch (IOException e) {
                throw new k("Error closing streams.", e);
            }
        }
        ContentValues contentValues = new ContentValues();
        contentValues.put("data", strEncodeToString);
        contentValues.put("uniqueid", fVar.getID());
        try {
            long jInsertOrThrow = this.f.insertOrThrow("requests", null, contentValues);
            if (Log.isLoggable("SessionM", 3)) {
                Log.d("SessionM", String.format("Inserted row with id: %d successfully.", Long.valueOf(jInsertOrThrow)));
            }
        } catch (SQLException e2) {
            throw new k("Error inserting request", e2);
        }
    }

    @Override
    public void b(f fVar) {
        int iDelete = this.f.delete("requests", "uniqueId = ?", new String[]{fVar.getID()});
        if (!g && iDelete != 1) {
            throw new AssertionError("Should have deleted exactly one row.");
        }
    }

    @Override
    public f d() throws k {
        Cursor cursorQuery = this.f.query("requests", new String[]{"data"}, null, null, null, null, "id", "1");
        if (!cursorQuery.moveToFirst()) {
            return null;
        }
        try {
            return (f) new ObjectInputStream(new ByteArrayInputStream(Base64.decode(cursorQuery.getBlob(0), 0))).readObject();
        } catch (IOException e2) {
            throw new k("Error deserializing request object.", e2);
        } catch (ClassNotFoundException e3) {
            throw new k("Error finding class for deserialized object.", e3);
        }
    }

    @Override
    public void onCreate(SQLiteDatabase sQLiteDatabase) {
        sQLiteDatabase.execSQL("CREATE TABLE requests(id INTEGER PRIMARY KEY AUTOINCREMENT, uniqueId TEXT, data BLOB);");
        if (Log.isLoggable("SessionM", 3)) {
            Log.d("SessionM", "SessionM store created successfully");
        }
    }

    @Override
    public void onUpgrade(SQLiteDatabase sQLiteDatabase, int i, int i2) {
    }

    @Override
    public List<f> b(int i) throws k {
        Cursor cursorQuery = this.f.query("requests", new String[]{"data"}, null, null, null, null, "id", "" + i);
        ArrayList arrayList = new ArrayList();
        while (cursorQuery.moveToNext()) {
            try {
                arrayList.add((f) new ObjectInputStream(new ByteArrayInputStream(Base64.decode(cursorQuery.getBlob(0), 0))).readObject());
            } catch (IOException e2) {
                throw new k("Error deserializing request object.", e2);
            } catch (ClassNotFoundException e3) {
                throw new k("Error finding class for deserialized object.", e3);
            }
        }
        return arrayList;
    }

    @Override
    public long getSize() {
        return DatabaseUtils.queryNumEntries(this.f, "requests");
    }

    @Override
    public void removeAll() {
        this.f.delete("requests", null, null);
    }
}
