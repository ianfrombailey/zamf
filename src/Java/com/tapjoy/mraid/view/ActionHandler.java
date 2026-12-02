package com.tapjoy.mraid.view;

import android.app.Activity;
import android.os.Bundle;
import android.view.ViewGroup;
import android.widget.RelativeLayout;
import com.tapjoy.mraid.controller.Abstract;
import com.tapjoy.mraid.listener.Player;
import com.tapjoy.mraid.util.MraidPlayer;
import com.tapjoy.mraid.util.Utils;
import java.util.HashMap;
import java.util.Map;

public class ActionHandler extends Activity {
    private static final String TAG = "MRAID Action Handler";
    private HashMap<MraidView.Action, Object> actionData = new HashMap<>();
    private RelativeLayout layout;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        requestWindowFeature(1);
        Bundle data = getIntent().getExtras();
        this.layout = new RelativeLayout(this);
        this.layout.setLayoutParams(new ViewGroup.LayoutParams(-1, -1));
        this.layout.setBackgroundColor(-16777216);
        setContentView(this.layout);
        doAction(data);
    }

    private void doAction(Bundle data) {
        String actionData = data.getString(MraidView.ACTION_KEY);
        if (actionData != null) {
            MraidView.Action actionType = MraidView.Action.valueOf(actionData);
            switch (actionType) {
                case PLAY_AUDIO:
                    MraidPlayer player = initPlayer(data, actionType);
                    player.playAudio();
                    break;
                case PLAY_VIDEO:
                    MraidPlayer player2 = initPlayer(data, actionType);
                    player2.playVideo();
                    break;
            }
        }
    }

    MraidPlayer initPlayer(Bundle bundle, MraidView.Action action) {
        RelativeLayout.LayoutParams layoutParams;
        Abstract.PlayerProperties playerProperties = (Abstract.PlayerProperties) bundle.getParcelable(MraidView.PLAYER_PROPERTIES);
        Abstract.Dimensions dimensions = (Abstract.Dimensions) bundle.getParcelable(MraidView.DIMENSIONS);
        MraidPlayer mraidPlayer = new MraidPlayer(this);
        mraidPlayer.setPlayData(playerProperties, Utils.getData(MraidView.EXPAND_URL, bundle));
        if (!playerProperties.inline && playerProperties.startStyle.equals(Abstract.FULL_SCREEN)) {
            getWindow().setFlags(1024, 1024);
            getWindow().setFlags(16777216, 16777216);
            layoutParams = new RelativeLayout.LayoutParams(-1, -1);
            layoutParams.addRule(13);
        } else {
            layoutParams = new RelativeLayout.LayoutParams(dimensions.width, dimensions.height);
            layoutParams.topMargin = dimensions.y;
            layoutParams.leftMargin = dimensions.x;
        }
        mraidPlayer.setLayoutParams(layoutParams);
        this.layout.addView(mraidPlayer);
        this.actionData.put(action, mraidPlayer);
        setPlayerListener(mraidPlayer);
        return mraidPlayer;
    }

    private void setPlayerListener(MraidPlayer player) {
        player.setListener(new Player() {
            @Override
            public void onPrepared() {
            }

            @Override
            public void onError() {
                ActionHandler.this.finish();
            }

            @Override
            public void onComplete() {
                ActionHandler.this.finish();
            }
        });
    }

    @Override
    protected void onStop() {
        for (Map.Entry<MraidView.Action, Object> entry : this.actionData.entrySet()) {
            switch (entry.getKey()) {
                case PLAY_AUDIO:
                case PLAY_VIDEO:
                    MraidPlayer player = (MraidPlayer) entry.getValue();
                    player.releasePlayer();
                    break;
            }
        }
        super.onStop();
    }
}
