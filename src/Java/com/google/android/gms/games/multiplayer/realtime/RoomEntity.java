package com.google.android.gms.games.multiplayer.realtime;

import android.database.CharArrayBuffer;
import android.os.Bundle;
import android.os.Parcel;
import android.os.Parcelable;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.multiplayer.Participant;
import com.google.android.gms.games.multiplayer.ParticipantEntity;
import com.google.android.gms.internal.ax;
import com.google.android.gms.internal.w;
import java.util.ArrayList;

public final class RoomEntity implements Room {
    public static final Parcelable.Creator<RoomEntity> CREATOR = new Parcelable.Creator() {
        public RoomEntity[] F(int i) {
            return new RoomEntity[i];
        }

        @Override
        public Object createFromParcel(Parcel x0) {
            return s(x0);
        }

        @Override
        public Object[] newArray(int x0) {
            return F(x0);
        }

        public RoomEntity s(Parcel parcel) {
            String string = parcel.readString();
            String string2 = parcel.readString();
            long j = parcel.readLong();
            int i = parcel.readInt();
            String string3 = parcel.readString();
            int i2 = parcel.readInt();
            Bundle bundle = parcel.readBundle();
            int i3 = parcel.readInt();
            ArrayList arrayList = new ArrayList(i3);
            for (int i4 = 0; i4 < i3; i4++) {
                arrayList.add(ParticipantEntity.CREATOR.createFromParcel(parcel));
            }
            return new RoomEntity(string, string2, j, i, string3, i2, bundle, arrayList);
        }
    };
    private final String cU;
    private final String ch;
    private final long dG;
    private final ArrayList<Participant> dJ;
    private final int dX;
    private final Bundle dZ;
    private final String ed;
    private final int ee;

    public RoomEntity(Room room) {
        this.cU = room.getRoomId();
        this.ed = room.getCreatorId();
        this.dG = room.getCreationTimestamp();
        this.ee = room.getStatus();
        this.ch = room.getDescription();
        this.dX = room.getVariant();
        this.dZ = room.getAutoMatchCriteria();
        ArrayList<Participant> participants = room.getParticipants();
        int size = participants.size();
        this.dJ = new ArrayList<>(size);
        for (int i = 0; i < size; i++) {
            this.dJ.add(participants.get(i).freeze());
        }
    }

    private RoomEntity(String roomId, String creatorId, long creationTimestamp, int roomStatus, String description, int variant, Bundle autoMatchCriteria, ArrayList<Participant> participants) {
        this.cU = roomId;
        this.ed = creatorId;
        this.dG = creationTimestamp;
        this.ee = roomStatus;
        this.ch = description;
        this.dX = variant;
        this.dZ = autoMatchCriteria;
        this.dJ = participants;
    }

    public static int a(Room room) {
        return w.hashCode(room.getRoomId(), room.getCreatorId(), Long.valueOf(room.getCreationTimestamp()), Integer.valueOf(room.getStatus()), room.getDescription(), Integer.valueOf(room.getVariant()), room.getAutoMatchCriteria(), room.getParticipants());
    }

    public static boolean a(Room room, Object obj) {
        if (!(obj instanceof Room)) {
            return false;
        }
        if (room == obj) {
            return true;
        }
        Room room2 = (Room) obj;
        return w.a(room2.getRoomId(), room.getRoomId()) && w.a(room2.getCreatorId(), room.getCreatorId()) && w.a(Long.valueOf(room2.getCreationTimestamp()), Long.valueOf(room.getCreationTimestamp())) && w.a(Integer.valueOf(room2.getStatus()), Integer.valueOf(room.getStatus())) && w.a(room2.getDescription(), room.getDescription()) && w.a(Integer.valueOf(room2.getVariant()), Integer.valueOf(room.getVariant())) && w.a(room2.getAutoMatchCriteria(), room.getAutoMatchCriteria()) && w.a(room2.getParticipants(), room.getParticipants());
    }

    public static String b(Room room) {
        return w.c(room).a("RoomId", room.getRoomId()).a("CreatorId", room.getCreatorId()).a("CreationTimestamp", Long.valueOf(room.getCreationTimestamp())).a("RoomStatus", Integer.valueOf(room.getStatus())).a("Description", room.getDescription()).a("Variant", Integer.valueOf(room.getVariant())).a("AutoMatchCriteria", room.getAutoMatchCriteria()).a("Participants", room.getParticipants()).toString();
    }

    @Override
    public int describeContents() {
        return 0;
    }

    public boolean equals(Object obj) {
        return a(this, obj);
    }

    @Override
    public Room freeze() {
        return this;
    }

    @Override
    public Bundle getAutoMatchCriteria() {
        return this.dZ;
    }

    @Override
    public long getCreationTimestamp() {
        return this.dG;
    }

    @Override
    public String getCreatorId() {
        return this.ed;
    }

    @Override
    public String getDescription() {
        return this.ch;
    }

    @Override
    public void getDescription(CharArrayBuffer dataOut) {
        ax.b(this.ch, dataOut);
    }

    @Override
    public String getParticipantId(String playerId) {
        int size = this.dJ.size();
        for (int i = 0; i < size; i++) {
            Participant participant = this.dJ.get(i);
            Player player = participant.getPlayer();
            if (player != null && player.getPlayerId().equals(playerId)) {
                return participant.getParticipantId();
            }
        }
        return null;
    }

    @Override
    public ArrayList<String> getParticipantIds() {
        int size = this.dJ.size();
        ArrayList<String> arrayList = new ArrayList<>(size);
        for (int i = 0; i < size; i++) {
            arrayList.add(this.dJ.get(i).getParticipantId());
        }
        return arrayList;
    }

    @Override
    public int getParticipantStatus(String participantId) {
        int size = this.dJ.size();
        for (int i = 0; i < size; i++) {
            Participant participant = this.dJ.get(i);
            if (participant.getParticipantId().equals(participantId)) {
                return participant.getStatus();
            }
        }
        throw new IllegalStateException("Participant " + participantId + " is not in room " + getRoomId());
    }

    @Override
    public ArrayList<Participant> getParticipants() {
        return this.dJ;
    }

    @Override
    public String getRoomId() {
        return this.cU;
    }

    @Override
    public int getStatus() {
        return this.ee;
    }

    @Override
    public int getVariant() {
        return this.dX;
    }

    public int hashCode() {
        return a(this);
    }

    public String toString() {
        return b(this);
    }

    @Override
    public void writeToParcel(Parcel dest, int flags) {
        dest.writeString(this.cU);
        dest.writeString(this.ed);
        dest.writeLong(this.dG);
        dest.writeInt(this.ee);
        dest.writeString(this.ch);
        dest.writeInt(this.dX);
        dest.writeBundle(this.dZ);
        int size = this.dJ.size();
        dest.writeInt(size);
        for (int i = 0; i < size; i++) {
            this.dJ.get(i).writeToParcel(dest, flags);
        }
    }
}
