package com.google.android.gms.internal;

import android.content.Context;
import android.content.Intent;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.os.Binder;
import android.os.Bundle;
import android.os.IBinder;
import android.os.IInterface;
import android.os.RemoteException;
import android.view.View;
import com.google.android.gms.common.ConnectionResult;
import com.google.android.gms.common.GooglePlayServicesClient;
import com.google.android.gms.games.GameBuffer;
import com.google.android.gms.games.OnGamesLoadedListener;
import com.google.android.gms.games.OnPlayersLoadedListener;
import com.google.android.gms.games.OnSignOutCompleteListener;
import com.google.android.gms.games.Player;
import com.google.android.gms.games.PlayerBuffer;
import com.google.android.gms.games.PlayerEntity;
import com.google.android.gms.games.RealTimeSocket;
import com.google.android.gms.games.achievement.AchievementBuffer;
import com.google.android.gms.games.achievement.OnAchievementUpdatedListener;
import com.google.android.gms.games.achievement.OnAchievementsLoadedListener;
import com.google.android.gms.games.leaderboard.LeaderboardBuffer;
import com.google.android.gms.games.leaderboard.LeaderboardScoreBuffer;
import com.google.android.gms.games.leaderboard.OnLeaderboardMetadataLoadedListener;
import com.google.android.gms.games.leaderboard.OnLeaderboardScoresLoadedListener;
import com.google.android.gms.games.leaderboard.OnScoreSubmittedListener;
import com.google.android.gms.games.leaderboard.SubmitScoreResult;
import com.google.android.gms.games.multiplayer.Invitation;
import com.google.android.gms.games.multiplayer.InvitationBuffer;
import com.google.android.gms.games.multiplayer.OnInvitationReceivedListener;
import com.google.android.gms.games.multiplayer.OnInvitationsLoadedListener;
import com.google.android.gms.games.multiplayer.ParticipantUtils;
import com.google.android.gms.games.multiplayer.realtime.RealTimeMessage;
import com.google.android.gms.games.multiplayer.realtime.RealTimeMessageReceivedListener;
import com.google.android.gms.games.multiplayer.realtime.RealTimeReliableMessageSentListener;
import com.google.android.gms.games.multiplayer.realtime.Room;
import com.google.android.gms.games.multiplayer.realtime.RoomConfig;
import com.google.android.gms.games.multiplayer.realtime.RoomStatusUpdateListener;
import com.google.android.gms.games.multiplayer.realtime.RoomUpdateListener;
import java.io.IOException;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.Map;

public final class bj extends com.google.android.gms.internal.p {
    private PlayerEntity cA;
    private final bn cB;
    private boolean cC;
    private final Binder cD;
    private final long cE;
    private final boolean cF;
    private final String cy;
    private final Map<String, bo> cz;
    private final String g;

    static abstract class a extends c {
        final bj cH;

        private final ArrayList<String> cG;

        a(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
            this.cG = new ArrayList<>();
            for (String str : strArr) {
                this.cG.add(str);
            }
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room) {
            if (roomStatusUpdateListener != null) {
                a(roomStatusUpdateListener, room, this.cG);
            }
        }

        protected abstract void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList);
    }

    static final class aa extends a {
        final bj cH;

        aa(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeerInvitedToRoom(room, arrayList);
            }
        }
    }

    static final class ab extends a {
        final bj cH;

        ab(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeerJoined(room, arrayList);
            }
        }
    }

    static final class ac extends a {
        final bj cH;

        ac(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeerLeft(room, arrayList);
            }
        }
    }

    static final class ad extends bi {
        final bj cH;

        private final OnPlayersLoadedListener cW;

        ad(bj cH, OnPlayersLoadedListener onPlayersLoadedListener) {
            this.cH = cH;
            this.cW = (OnPlayersLoadedListener) com.google.android.gms.internal.x.b(onPlayersLoadedListener, "Listener must not be null");
        }

        @Override
        public void e(com.google.android.gms.internal.k kVar) {
            this.cH.a(new ae(this.cH, this.cW, kVar));
        }
    }

    static final class ae extends com.google.android.gms.internal.p.c<OnPlayersLoadedListener> {
        final bj cH;

        ae(bj cH, OnPlayersLoadedListener onPlayersLoadedListener, com.google.android.gms.internal.k kVar) {
            super(cH, onPlayersLoadedListener, kVar);
            this.cH = cH;
        }

        protected void a(OnPlayersLoadedListener onPlayersLoadedListener) {
            onPlayersLoadedListener.onPlayersLoaded(this.O.getStatusCode(), new PlayerBuffer(this.O));
        }

    }

    static final class af extends com.google.android.gms.internal.p.b<RealTimeReliableMessageSentListener> {
        final bj cH;

        private final String cX;
        private final int cY;
        private final int p;

        af(bj cH, RealTimeReliableMessageSentListener realTimeReliableMessageSentListener, int i, int i2, String str) {
            super(cH, realTimeReliableMessageSentListener);
            this.cH = cH;
            this.p = i;
            this.cY = i2;
            this.cX = str;
        }

        public void a(RealTimeReliableMessageSentListener realTimeReliableMessageSentListener) {
            if (realTimeReliableMessageSentListener != null) {
                realTimeReliableMessageSentListener.onRealTimeMessageSent(this.p, this.cY, this.cX);
            }
        }

    }

    static final class ag extends bi {
        final bj cH;

        final RealTimeReliableMessageSentListener cZ;

        public ag(bj cH, RealTimeReliableMessageSentListener realTimeReliableMessageSentListener) {
            this.cH = cH;
            this.cZ = realTimeReliableMessageSentListener;
        }

        @Override
        public void a(int i, int i2, String str) {
            this.cH.a(new af(this.cH, this.cZ, i, i2, str));
        }
    }

    static final class ah extends c {
        final bj cH;

        ah(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onRoomAutoMatching(room);
            }
        }
    }

    static final class ai extends bi {
        final bj cH;

        private final RoomUpdateListener da;
        private final RoomStatusUpdateListener db;
        private final RealTimeMessageReceivedListener dc;

        public ai(bj cH, RoomUpdateListener roomUpdateListener) {
            this.cH = cH;
            this.da = (RoomUpdateListener) com.google.android.gms.internal.x.b(roomUpdateListener, "Callbacks must not be null");
            this.db = null;
            this.dc = null;
        }

        public ai(bj cH, RoomUpdateListener roomUpdateListener, RoomStatusUpdateListener roomStatusUpdateListener, RealTimeMessageReceivedListener realTimeMessageReceivedListener) {
            this.cH = cH;
            this.da = (RoomUpdateListener) com.google.android.gms.internal.x.b(roomUpdateListener, "Callbacks must not be null");
            this.db = roomStatusUpdateListener;
            this.dc = realTimeMessageReceivedListener;
        }

        @Override
        public void a(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new aa(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void b(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new ab(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void c(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new ac(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void d(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new y(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void e(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new x(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void f(com.google.android.gms.internal.k kVar, String[] strArr) {
            this.cH.a(new z(this.cH, this.db, kVar, strArr));
        }

        @Override
        public void n(com.google.android.gms.internal.k kVar) {
            this.cH.a(new al(this.cH, this.da, kVar));
        }

        @Override
        public void o(com.google.android.gms.internal.k kVar) {
            this.cH.a(new q(this.cH, this.da, kVar));
        }

        @Override
        public void onLeftRoom(int statusCode, String externalRoomId) {
            this.cH.a(new v(this.cH, this.da, statusCode, externalRoomId));
        }

        @Override
        public void onRealTimeMessageReceived(RealTimeMessage message) {
            bk.a("GamesClient", "RoomBinderCallbacks: onRealTimeMessageReceived");
            this.cH.a(new w(this.cH, this.dc, message));
        }

        @Override
        public void p(com.google.android.gms.internal.k kVar) {
            this.cH.a(new ak(this.cH, this.db, kVar));
        }

        @Override
        public void q(com.google.android.gms.internal.k kVar) {
            this.cH.a(new ah(this.cH, this.db, kVar));
        }

        @Override
        public void r(com.google.android.gms.internal.k kVar) {
            this.cH.a(new aj(this.cH, this.da, kVar));
        }

        @Override
        public void s(com.google.android.gms.internal.k kVar) {
            this.cH.a(new h(this.cH, this.db, kVar));
        }

        @Override
        public void t(com.google.android.gms.internal.k kVar) {
            this.cH.a(new i(this.cH, this.db, kVar));
        }
    }

    static final class aj extends b {
        final bj cH;

        aj(bj cH, RoomUpdateListener roomUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomUpdateListener roomUpdateListener, Room room) {
            if (roomUpdateListener != null) {
                roomUpdateListener.onRoomConnected(this.O.getStatusCode(), room);
            }
        }
    }

    static final class ak extends c {
        final bj cH;

        ak(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onRoomConnecting(room);
            }
        }
    }

    static final class al extends b {
        final bj cH;

        public al(bj cH, RoomUpdateListener roomUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomUpdateListener roomUpdateListener, Room room) {
            roomUpdateListener.onRoomCreated(this.O.getStatusCode(), room);
        }
    }

    static final class am extends bi {
        final bj cH;

        private final OnSignOutCompleteListener dd;

        public am(bj cH, OnSignOutCompleteListener onSignOutCompleteListener) {
            this.cH = cH;
            this.dd = (OnSignOutCompleteListener) com.google.android.gms.internal.x.b(onSignOutCompleteListener, "Listener must not be null");
        }

        @Override
        public void onSignOutComplete() {
            this.cH.a(new an(this.cH, this.dd));
        }
    }

    static final class an extends com.google.android.gms.internal.p.b<OnSignOutCompleteListener> {
        final bj cH;

        public an(bj cH, OnSignOutCompleteListener onSignOutCompleteListener) {
            super(cH, onSignOutCompleteListener);
            this.cH = cH;
        }

        public void a(OnSignOutCompleteListener onSignOutCompleteListener) {
            onSignOutCompleteListener.onSignOutComplete();
        }

    }

    static final class ao extends bi {
        final bj cH;

        private final OnScoreSubmittedListener de;

        public ao(bj cH, OnScoreSubmittedListener onScoreSubmittedListener) {
            this.cH = cH;
            this.de = (OnScoreSubmittedListener) com.google.android.gms.internal.x.b(onScoreSubmittedListener, "Listener must not be null");
        }

        @Override
        public void d(com.google.android.gms.internal.k kVar) {
            this.cH.a(new ap(this.cH, this.de, new SubmitScoreResult(kVar)));
        }
    }

    static final class ap extends com.google.android.gms.internal.p.b<OnScoreSubmittedListener> {
        final bj cH;

        private final SubmitScoreResult df;

        public ap(bj cH, OnScoreSubmittedListener onScoreSubmittedListener, SubmitScoreResult submitScoreResult) {
            super(cH, onScoreSubmittedListener);
            this.cH = cH;
            this.df = submitScoreResult;
        }

        public void a(OnScoreSubmittedListener onScoreSubmittedListener) {
            onScoreSubmittedListener.onScoreSubmitted(this.df.getStatusCode(), this.df);
        }

    }

    static abstract class b extends com.google.android.gms.internal.p.c<RoomUpdateListener> {
        final bj cH;

        b(bj cH, RoomUpdateListener roomUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomUpdateListener, kVar);
            this.cH = cH;
        }

        protected void a(RoomUpdateListener roomUpdateListener) {
            a(roomUpdateListener, bj.a(this.cH, this.O));
        }

        protected abstract void a(RoomUpdateListener roomUpdateListener, Room room);

    }

    static abstract class c extends com.google.android.gms.internal.p.c<RoomStatusUpdateListener> {
        final bj cH;

        c(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
        }

        protected void a(RoomStatusUpdateListener roomStatusUpdateListener) {
            if (roomStatusUpdateListener != null) {
                a(roomStatusUpdateListener, bj.a(this.cH, this.O));
            }
        }

        protected abstract void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room);

    }

    static final class d extends bi {
        final bj cH;

        private final OnAchievementUpdatedListener cI;

        d(bj cH, OnAchievementUpdatedListener onAchievementUpdatedListener) {
            this.cH = cH;
            this.cI = (OnAchievementUpdatedListener) com.google.android.gms.internal.x.b(onAchievementUpdatedListener, "Listener must not be null");
        }

        @Override
        public void onAchievementUpdated(int statusCode, String achievementId) {
            this.cH.a(new e(this.cH, this.cI, statusCode, achievementId));
        }
    }

    static final class e extends com.google.android.gms.internal.p.b<OnAchievementUpdatedListener> {
        final bj cH;

        private final String cJ;
        private final int p;

        e(bj cH, OnAchievementUpdatedListener onAchievementUpdatedListener, int i, String str) {
            super(cH, onAchievementUpdatedListener);
            this.cH = cH;
            this.p = i;
            this.cJ = str;
        }

        protected void a(OnAchievementUpdatedListener onAchievementUpdatedListener) {
            onAchievementUpdatedListener.onAchievementUpdated(this.p, this.cJ);
        }

    }

    static final class f extends bi {
        final bj cH;

        private final OnAchievementsLoadedListener cK;

        f(bj cH, OnAchievementsLoadedListener onAchievementsLoadedListener) {
            this.cH = cH;
            this.cK = (OnAchievementsLoadedListener) com.google.android.gms.internal.x.b(onAchievementsLoadedListener, "Listener must not be null");
        }

        @Override
        public void b(com.google.android.gms.internal.k kVar) {
            this.cH.a(new g(this.cH, this.cK, kVar));
        }
    }

    static final class g extends com.google.android.gms.internal.p.c<OnAchievementsLoadedListener> {
        final bj cH;

        g(bj cH, OnAchievementsLoadedListener onAchievementsLoadedListener, com.google.android.gms.internal.k kVar) {
            super(cH, onAchievementsLoadedListener, kVar);
            this.cH = cH;
        }

        protected void a(OnAchievementsLoadedListener onAchievementsLoadedListener) {
            onAchievementsLoadedListener.onAchievementsLoaded(this.O.getStatusCode(), new AchievementBuffer(this.O));
        }

    }

    static final class h extends c {
        final bj cH;

        h(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onConnectedToRoom(room);
            }
        }
    }

    static final class i extends c {
        final bj cH;

        i(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomStatusUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onDisconnectedFromRoom(room);
            }
        }
    }

    public static final class j extends com.google.android.gms.internal.t.a {
        final bj cH;

        private final com.google.android.gms.internal.p.d cL;

        public j(bj cH, com.google.android.gms.internal.p.d dVar) {
            this.cH = cH;
            this.cL = dVar;
        }

        @Override
        public void a(int i, IBinder iBinder, Bundle bundle) {
            this.cL.a(i, iBinder, bundle);
            if (i != 0 || bundle == null) {
                return;
            }
            bj.a(this.cH, bundle.getBoolean("show_welcome_popup"));
        }
    }

    static final class k extends bi {
        final bj cH;

        private final OnGamesLoadedListener cM;

        k(bj cH, OnGamesLoadedListener onGamesLoadedListener) {
            this.cH = cH;
            this.cM = (OnGamesLoadedListener) com.google.android.gms.internal.x.b(onGamesLoadedListener, "Listener must not be null");
        }

        @Override
        public void g(com.google.android.gms.internal.k kVar) {
            this.cH.a(new l(this.cH, this.cM, kVar));
        }
    }

    static final class l extends com.google.android.gms.internal.p.c<OnGamesLoadedListener> {
        final bj cH;

        l(bj cH, OnGamesLoadedListener onGamesLoadedListener, com.google.android.gms.internal.k kVar) {
            super(cH, onGamesLoadedListener, kVar);
            this.cH = cH;
        }

        protected void a(OnGamesLoadedListener onGamesLoadedListener) {
            onGamesLoadedListener.onGamesLoaded(this.O.getStatusCode(), new GameBuffer(this.O));
        }

    }

    static final class m extends bi {
        final bj cH;

        private final OnInvitationReceivedListener cN;

        m(bj cH, OnInvitationReceivedListener onInvitationReceivedListener) {
            this.cH = cH;
            this.cN = onInvitationReceivedListener;
        }

        @Override
        public void k(com.google.android.gms.internal.k kVar) {
            InvitationBuffer invitationBuffer = new InvitationBuffer(kVar);
            Invitation invitationFreeze;
            try {
                invitationFreeze = invitationBuffer.getCount() > 0 ? ((Invitation) invitationBuffer.get(0)).freeze() : null;
            } finally {
                invitationBuffer.close();
            }
            if (invitationFreeze != null) {
                this.cH.a(new n(this.cH, this.cN, invitationFreeze));
            }
        }
    }

    static final class n extends com.google.android.gms.internal.p.b<OnInvitationReceivedListener> {
        final bj cH;

        private final Invitation cO;

        n(bj cH, OnInvitationReceivedListener onInvitationReceivedListener, Invitation invitation) {
            super(cH, onInvitationReceivedListener);
            this.cH = cH;
            this.cO = invitation;
        }

        protected void a(OnInvitationReceivedListener onInvitationReceivedListener) {
            onInvitationReceivedListener.onInvitationReceived(this.cO);
        }

    }

    static final class o extends bi {
        final bj cH;

        private final OnInvitationsLoadedListener cP;

        o(bj cH, OnInvitationsLoadedListener onInvitationsLoadedListener) {
            this.cH = cH;
            this.cP = onInvitationsLoadedListener;
        }

        @Override
        public void j(com.google.android.gms.internal.k kVar) {
            this.cH.a(new p(this.cH, this.cP, kVar));
        }
    }

    static final class p extends com.google.android.gms.internal.p.c<OnInvitationsLoadedListener> {
        final bj cH;

        p(bj cH, OnInvitationsLoadedListener onInvitationsLoadedListener, com.google.android.gms.internal.k kVar) {
            super(cH, onInvitationsLoadedListener, kVar);
            this.cH = cH;
        }

        protected void a(OnInvitationsLoadedListener onInvitationsLoadedListener) {
            onInvitationsLoadedListener.onInvitationsLoaded(this.O.getStatusCode(), new InvitationBuffer(this.O));
        }

    }

    static final class q extends b {
        final bj cH;

        public q(bj cH, RoomUpdateListener roomUpdateListener, com.google.android.gms.internal.k kVar) {
            super(cH, roomUpdateListener, kVar);
            this.cH = cH;
        }

        @Override
        public void a(RoomUpdateListener roomUpdateListener, Room room) {
            roomUpdateListener.onJoinedRoom(this.O.getStatusCode(), room);
        }
    }

    static final class r extends bi {
        final bj cH;

        private final OnLeaderboardScoresLoadedListener cQ;

        r(bj cH, OnLeaderboardScoresLoadedListener onLeaderboardScoresLoadedListener) {
            this.cH = cH;
            this.cQ = (OnLeaderboardScoresLoadedListener) com.google.android.gms.internal.x.b(onLeaderboardScoresLoadedListener, "Listener must not be null");
        }

        @Override
        public void a(com.google.android.gms.internal.k kVar, com.google.android.gms.internal.k kVar2) {
            this.cH.a(new s(this.cH, this.cQ, kVar, kVar2));
        }
    }

    static final class s extends com.google.android.gms.internal.p.b<OnLeaderboardScoresLoadedListener> {
        final bj cH;

        private final com.google.android.gms.internal.k cR;
        private final com.google.android.gms.internal.k cS;

        s(bj cH, OnLeaderboardScoresLoadedListener onLeaderboardScoresLoadedListener, com.google.android.gms.internal.k kVar, com.google.android.gms.internal.k kVar2) {
            super(cH, onLeaderboardScoresLoadedListener);
            this.cH = cH;
            this.cR = kVar;
            this.cS = kVar2;
        }

        protected void a(OnLeaderboardScoresLoadedListener onLeaderboardScoresLoadedListener) {
            onLeaderboardScoresLoadedListener.onLeaderboardScoresLoaded(this.cS.getStatusCode(), new LeaderboardBuffer(this.cR), new LeaderboardScoreBuffer(this.cS));
        }

    }

    static final class t extends bi {
        final bj cH;

        private final OnLeaderboardMetadataLoadedListener cT;

        t(bj cH, OnLeaderboardMetadataLoadedListener onLeaderboardMetadataLoadedListener) {
            this.cH = cH;
            this.cT = (OnLeaderboardMetadataLoadedListener) com.google.android.gms.internal.x.b(onLeaderboardMetadataLoadedListener, "Listener must not be null");
        }

        @Override
        public void c(com.google.android.gms.internal.k kVar) {
            this.cH.a(new u(this.cH, this.cT, kVar));
        }
    }

    static final class u extends com.google.android.gms.internal.p.c<OnLeaderboardMetadataLoadedListener> {
        final bj cH;

        u(bj cH, OnLeaderboardMetadataLoadedListener onLeaderboardMetadataLoadedListener, com.google.android.gms.internal.k kVar) {
            super(cH, onLeaderboardMetadataLoadedListener, kVar);
            this.cH = cH;
        }

        protected void a(OnLeaderboardMetadataLoadedListener onLeaderboardMetadataLoadedListener) {
            onLeaderboardMetadataLoadedListener.onLeaderboardMetadataLoaded(this.O.getStatusCode(), new LeaderboardBuffer(this.O));
        }

    }

    static final class v extends com.google.android.gms.internal.p.b<RoomUpdateListener> {
        final bj cH;

        private final String cU;
        private final int p;

        v(bj cH, RoomUpdateListener roomUpdateListener, int i, String str) {
            super(cH, roomUpdateListener);
            this.cH = cH;
            this.p = i;
            this.cU = str;
        }

        public void a(RoomUpdateListener roomUpdateListener) {
            roomUpdateListener.onLeftRoom(this.p, this.cU);
        }

    }

    static final class w extends com.google.android.gms.internal.p.b<RealTimeMessageReceivedListener> {
        final bj cH;

        private final RealTimeMessage cV;

        w(bj cH, RealTimeMessageReceivedListener realTimeMessageReceivedListener, RealTimeMessage realTimeMessage) {
            super(cH, realTimeMessageReceivedListener);
            this.cH = cH;
            this.cV = realTimeMessage;
        }

        public void a(RealTimeMessageReceivedListener realTimeMessageReceivedListener) {
            bk.a("GamesClient", "Deliver Message received callback");
            if (realTimeMessageReceivedListener != null) {
                realTimeMessageReceivedListener.onRealTimeMessageReceived(this.cV);
            }
        }

    }

    static final class x extends a {
        final bj cH;

        x(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeersConnected(room, arrayList);
            }
        }
    }

    static final class y extends a {
        final bj cH;

        y(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeerDeclined(room, arrayList);
            }
        }
    }

    static final class z extends a {
        final bj cH;

        z(bj cH, RoomStatusUpdateListener roomStatusUpdateListener, com.google.android.gms.internal.k kVar, String[] strArr) {
            super(cH, roomStatusUpdateListener, kVar, strArr);
            this.cH = cH;
        }

        @Override
        protected void a(RoomStatusUpdateListener roomStatusUpdateListener, Room room, ArrayList<String> arrayList) {
            if (roomStatusUpdateListener != null) {
                roomStatusUpdateListener.onPeersDisconnected(room, arrayList);
            }
        }
    }

    public bj(Context context, String str, String str2, GooglePlayServicesClient.ConnectionCallbacks connectionCallbacks, GooglePlayServicesClient.OnConnectionFailedListener onConnectionFailedListener, String[] strArr, int i2, View view, boolean z2) {
        super(context, connectionCallbacks, onConnectionFailedListener, strArr);
        this.cC = false;
        this.cy = str;
        this.g = (String) com.google.android.gms.internal.x.d(str2);
        this.cD = new Binder();
        this.cz = new HashMap();
        this.cB = bn.a(this, i2);
        setViewForPopups(view);
        this.cE = hashCode();
        this.cF = z2;
    }

    static Room a(bj bjVar, com.google.android.gms.internal.k kVar) {
        return bjVar.x(kVar);
    }

    static boolean a(bj bjVar, boolean z2) {
        bjVar.cC = z2;
        return z2;
    }

    private void ah() {
        this.cA = null;
    }

    private void ai() {
        Iterator<bo> it = this.cz.values().iterator();
        while (it.hasNext()) {
            try {
                it.next().close();
            } catch (IOException e2) {
                bk.a("GamesClient", "IOException:", e2);
            }
        }
        this.cz.clear();
    }

    private bo p(String str) {
        bo boVar;
        try {
            String strR = ((bm) o()).r(str);
            if (strR == null) {
                boVar = null;
            } else {
                bk.d("GamesClient", "Creating a socket to bind to:" + strR);
                LocalSocket localSocket = new LocalSocket();
                try {
                    localSocket.connect(new LocalSocketAddress(strR));
                    boVar = new bo(localSocket, str);
                    this.cz.put(str, boVar);
                } catch (IOException e2) {
                    bk.c("GamesClient", "connect() call failed on socket: " + e2.getMessage());
                    boVar = null;
                }
            }
            return boVar;
        } catch (RemoteException e3) {
            bk.c("GamesClient", "Unable to create socket. Service died.");
            return null;
        }
    }

    private Room x(com.google.android.gms.internal.k kVar) {
        by byVar = new by(kVar);
        try {
            return byVar.getCount() > 0 ? ((Room) byVar.get(0)).freeze() : null;
        } finally {
            byVar.close();
        }
    }

    public int a(byte[] bArr, String str, String[] strArr) {
        com.google.android.gms.internal.x.b(strArr, "Participant IDs must not be null");
        try {
            return ((bm) o()).b(bArr, str, strArr);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return -1;
        }
    }

    public void a(IBinder iBinder, Bundle bundle) {
        if (isConnected()) {
            try {
                ((bm) o()).a(iBinder, bundle);
            } catch (RemoteException e2) {
                bk.b("GamesClient", "service died");
            }
        }
    }

    @Override
    protected void a(ConnectionResult connectionResult) {
        super.a(connectionResult);
        this.cC = false;
    }

    public void a(OnPlayersLoadedListener onPlayersLoadedListener, int i2, boolean z2, boolean z3) {
        try {
            ((bm) o()).a(new ad(this, onPlayersLoadedListener), i2, z2, z3);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void a(OnAchievementUpdatedListener onAchievementUpdatedListener, String str) {
        d dVar;
        try {
            if (onAchievementUpdatedListener == null) {
                dVar = null;
            } else {
                dVar = new d(this, onAchievementUpdatedListener);
            }
            ((bm) o()).a(dVar, str, this.cB.ao(), this.cB.an());
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return;
        }
    }

    public void a(OnAchievementUpdatedListener onAchievementUpdatedListener, String str, int i2) {
        d dVar;
        try {
            if (onAchievementUpdatedListener == null) {
                dVar = null;
            } else {
                dVar = new d(this, onAchievementUpdatedListener);
            }
            ((bm) o()).a(dVar, str, i2, this.cB.ao(), this.cB.an());
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return;
        }
    }

    public void a(OnScoreSubmittedListener onScoreSubmittedListener, String str, long j2) {
        ao aoVar;
        try {
            if (onScoreSubmittedListener == null) {
                aoVar = null;
            } else {
                aoVar = new ao(this, onScoreSubmittedListener);
            }
            ((bm) o()).a(aoVar, str, j2);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return;
        }
    }

    @Override
    protected void a(com.google.android.gms.internal.u uVar, com.google.android.gms.internal.p.d dVar) throws RemoteException {
        String string = getContext().getResources().getConfiguration().locale.toString();
        j jVar = new j(this, dVar);
        Bundle bundle = new Bundle();
        bundle.putBoolean("com.google.android.gms.games.key.isHeadless", this.cF);
        uVar.a(jVar, 3136100, getContext().getPackageName(), this.g, j(), this.cy, this.cB.ao(), string, bundle);
    }

    @Override
    protected void a(String... strArr) {
        boolean z2 = false;
        boolean z3 = false;
        for (String str : strArr) {
            if (str.equals("https://www.googleapis.com/auth/games")) {
                z3 = true;
            } else if (str.equals("https://www.googleapis.com/auth/games.firstparty")) {
                z2 = true;
            }
        }
        if (z2) {
            com.google.android.gms.internal.x.a(!z3, String.format("Cannot have both %s and %s!", "https://www.googleapis.com/auth/games", "https://www.googleapis.com/auth/games.firstparty"));
        } else {
            com.google.android.gms.internal.x.a(z3, String.format("GamesClient requires %s to function.", "https://www.googleapis.com/auth/games"));
        }
    }

    public void aj() {
        if (isConnected()) {
            try {
                ((bm) o()).aj();
            } catch (RemoteException e2) {
                bk.b("GamesClient", "service died");
            }
        }
    }

    @Override
    protected String b() {
        return "com.google.android.gms.games.service.START";
    }

    public void b(OnAchievementUpdatedListener onAchievementUpdatedListener, String str) {
        d dVar;
        try {
            if (onAchievementUpdatedListener == null) {
                dVar = null;
            } else {
                dVar = new d(this, onAchievementUpdatedListener);
            }
            ((bm) o()).b(dVar, str, this.cB.ao(), this.cB.an());
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return;
        }
    }

    @Override
    protected IInterface c(IBinder iBinder) {
        return k(iBinder);
    }

    @Override
    protected String c() {
        return "com.google.android.gms.games.internal.IGamesService";
    }

    public void clearNotifications(int notificationTypes) {
        try {
            ((bm) o()).clearNotifications(notificationTypes);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    @Override
    public void connect() {
        ah();
        super.connect();
    }

    public void createRoom(RoomConfig config) {
        try {
            ((bm) o()).a(new ai(this, config.getRoomUpdateListener(), config.getRoomStatusUpdateListener(), config.getMessageReceivedListener()), this.cD, config.getVariant(), config.getInvitedPlayerIds(), config.getAutoMatchCriteria(), config.isSocketEnabled(), this.cE);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    @Override
    public void disconnect() {
        this.cC = false;
        if (isConnected()) {
            try {
                bm bmVarO = (bm) o();
                bmVarO.aj();
                bmVarO.b(this.cE);
                bmVarO.a(this.cE);
            } catch (RemoteException e2) {
                bk.b("GamesClient", "Failed to notify client disconnect.");
            }
        }
        ai();
        super.disconnect();
    }

    public Intent getAchievementsIntent() {
        n();
        Intent intent = new Intent("com.google.android.gms.games.VIEW_ACHIEVEMENTS");
        intent.addFlags(67108864);
        return intent;
    }

    public Intent getAllLeaderboardsIntent() {
        n();
        Intent intent = new Intent("com.google.android.gms.games.VIEW_LEADERBOARDS");
        intent.putExtra("com.google.android.gms.games.GAME_PACKAGE_NAME", this.cy);
        intent.addFlags(67108864);
        return intent;
    }

    public String getAppId() {
        try {
            return ((bm) o()).getAppId();
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return null;
        }
    }

    public String getCurrentAccountName() {
        try {
            return ((bm) o()).getCurrentAccountName();
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return null;
        }
    }

    public Player getCurrentPlayer() {
        n();
        synchronized (this) {
            if (this.cA == null) {
                try {
                    PlayerBuffer playerBuffer = new PlayerBuffer(((bm) o()).ak());
                    try {
                        if (playerBuffer.getCount() > 0) {
                            this.cA = (PlayerEntity) playerBuffer.get(0).freeze();
                        }
                    } finally {
                        playerBuffer.close();
                    }
                } catch (RemoteException e2) {
                    bk.b("GamesClient", "service died");
                }
            }
        }
        return this.cA;
    }

    public String getCurrentPlayerId() {
        try {
            return ((bm) o()).getCurrentPlayerId();
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return null;
        }
    }

    public Intent getInvitationInboxIntent() {
        n();
        Intent intent = new Intent("com.google.android.gms.games.SHOW_INVITATIONS");
        intent.putExtra("com.google.android.gms.games.GAME_PACKAGE_NAME", this.cy);
        return intent;
    }

    public Intent getLeaderboardIntent(String leaderboardId) {
        n();
        Intent intent = new Intent("com.google.android.gms.games.VIEW_LEADERBOARD_SCORES");
        intent.putExtra("com.google.android.gms.games.LEADERBOARD_ID", leaderboardId);
        intent.addFlags(67108864);
        return intent;
    }

    public RealTimeSocket getRealTimeSocketForParticipant(String roomId, String participantId) {
        if (participantId == null || !ParticipantUtils.v(participantId)) {
            throw new IllegalArgumentException("Bad participant ID");
        }
        bo boVar = this.cz.get(participantId);
        return (boVar == null || boVar.isClosed()) ? p(participantId) : boVar;
    }

    public Intent getRealTimeWaitingRoomIntent(Room room, int minParticipantsToStart) {
        n();
        Intent intent = new Intent("com.google.android.gms.games.SHOW_REAL_TIME_WAITING_ROOM");
        com.google.android.gms.internal.x.b(room, "Room parameter must not be null");
        intent.putExtra("room", room.freeze());
        com.google.android.gms.internal.x.a(minParticipantsToStart >= 0, "minParticipantsToStart must be >= 0");
        intent.putExtra("com.google.android.gms.games.MIN_PARTICIPANTS_TO_START", minParticipantsToStart);
        return intent;
    }

    public Intent getSelectPlayersIntent(int minPlayers, int maxPlayers) {
        n();
        Intent intent = new Intent("com.google.android.gms.games.SELECT_PLAYERS");
        intent.putExtra("com.google.android.gms.games.MIN_SELECTIONS", minPlayers);
        intent.putExtra("com.google.android.gms.games.MAX_SELECTIONS", maxPlayers);
        return intent;
    }

    public Intent getSettingsIntent() {
        n();
        Intent intent = new Intent("com.google.android.gms.games.SHOW_SETTINGS");
        intent.putExtra("com.google.android.gms.games.GAME_PACKAGE_NAME", this.cy);
        intent.addFlags(67108864);
        return intent;
    }

    public void h(String str, int i2) {
        try {
            ((bm) o()).h(str, i2);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void i(String str, int i2) {
        try {
            ((bm) o()).i(str, i2);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void joinRoom(RoomConfig config) {
        try {
            ((bm) o()).a(new ai(this, config.getRoomUpdateListener(), config.getRoomStatusUpdateListener(), config.getMessageReceivedListener()), this.cD, config.getInvitationId(), config.isSocketEnabled(), this.cE);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    protected bm k(IBinder iBinder) {
        return bm.a.m(iBinder);
    }

    @Override
    protected void k() {
        super.k();
        if (this.cC) {
            this.cB.am();
            this.cC = false;
        }
    }

    @Override
    protected Bundle l() {
        try {
            Bundle bundleL = ((bm) o()).l();
            if (bundleL == null) {
                return bundleL;
            }
            bundleL.setClassLoader(bj.class.getClassLoader());
            return bundleL;
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return null;
        }
    }

    public void leaveRoom(RoomUpdateListener listener, String roomId) {
        try {
            ((bm) o()).e(new ai(this, listener), roomId);
            ai();
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadAchievements(OnAchievementsLoadedListener listener) {
        try {
            ((bm) o()).c(new f(this, listener));
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadGame(OnGamesLoadedListener listener) {
        try {
            ((bm) o()).d(new k(this, listener));
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadInvitations(OnInvitationsLoadedListener listener) {
        try {
            ((bm) o()).e(new o(this, listener));
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadLeaderboardMetadata(OnLeaderboardMetadataLoadedListener listener) {
        try {
            ((bm) o()).b(new t(this, listener));
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadLeaderboardMetadata(OnLeaderboardMetadataLoadedListener listener, String leaderboardId) {
        try {
            ((bm) o()).d(new t(this, listener), leaderboardId);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadMoreScores(OnLeaderboardScoresLoadedListener listener, LeaderboardScoreBuffer buffer, int maxResults, int pageDirection) {
        try {
            ((bm) o()).a(new r(this, listener), buffer.aq().ar(), maxResults, pageDirection);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadPlayer(OnPlayersLoadedListener listener, String playerId) {
        try {
            ((bm) o()).c(new ad(this, listener), playerId);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadPlayerCenteredScores(OnLeaderboardScoresLoadedListener listener, String leaderboardId, int span, int leaderboardCollection, int maxResults, boolean forceReload) {
        try {
            ((bm) o()).b(new r(this, listener), leaderboardId, span, leaderboardCollection, maxResults, forceReload);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void loadTopScores(OnLeaderboardScoresLoadedListener listener, String leaderboardId, int span, int leaderboardCollection, int maxResults, boolean forceReload) {
        try {
            ((bm) o()).a(new r(this, listener), leaderboardId, span, leaderboardCollection, maxResults, forceReload);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void registerInvitationListener(OnInvitationReceivedListener listener) {
        try {
            ((bm) o()).a(new m(this, listener), this.cE);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public int sendReliableRealTimeMessage(RealTimeReliableMessageSentListener listener, byte[] messageData, String roomId, String recipientParticipantId) {
        try {
            return ((bm) o()).a(new ag(this, listener), messageData, roomId, recipientParticipantId);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return -1;
        }
    }

    public int sendUnreliableRealTimeMessageToAll(byte[] messageData, String roomId) {
        try {
            return ((bm) o()).b(messageData, roomId, (String[]) null);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return -1;
        }
    }

    public void setGravityForPopups(int gravity) {
        this.cB.setGravity(gravity);
    }

    public void setUseNewPlayerNotificationsFirstParty(boolean newPlayerStyle) {
        try {
            ((bm) o()).setUseNewPlayerNotificationsFirstParty(newPlayerStyle);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }

    public void setViewForPopups(View gamesContentView) {
        this.cB.a(gamesContentView);
    }

    public void signOut(OnSignOutCompleteListener listener) {
        am amVar;
        try {
            if (listener == null) {
                amVar = null;
            } else {
                amVar = new am(this, listener);
            }
            ((bm) o()).a(amVar);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
            return;
        }
    }

    public void unregisterInvitationListener() {
        try {
            ((bm) o()).b(this.cE);
        } catch (RemoteException e2) {
            bk.b("GamesClient", "service died");
        }
    }
}
