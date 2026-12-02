package com.sessionm.ui;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.util.AttributeSet;
import android.view.View;
import android.view.animation.BounceInterpolator;
import android.view.animation.TranslateAnimation;
import android.widget.FrameLayout;
import android.widget.ImageButton;
import com.sessionm.api.SessionM;
import com.sessionm.core.Session;

public class PortalButton extends FrameLayout {
    private BadgeView badge;
    private int badgePosition;
    private ImageButton button;
    private Bitmap disabledDrawable;
    private int disabledResourceId;
    private Bitmap enabledDrawable;
    private int enabledResourceId;
    private boolean shouldShowBadge;
    private boolean useDefaultImages;

    protected PortalButton(Context context) {
        super(context);
        this.useDefaultImages = true;
        this.disabledDrawable = null;
        this.enabledDrawable = null;
        this.shouldShowBadge = true;
        this.disabledResourceId = 0;
        this.enabledResourceId = 0;
        this.badgePosition = 2;
        setupButton(context);
    }

    protected PortalButton(Context context, AttributeSet attributeSet) {
        super(context, attributeSet);
        this.useDefaultImages = true;
        this.disabledDrawable = null;
        this.enabledDrawable = null;
        this.shouldShowBadge = true;
        this.disabledResourceId = 0;
        this.enabledResourceId = 0;
        this.badgePosition = 2;
        setupButton(context, attributeSet);
    }

    protected PortalButton(Context context, AttributeSet attributeSet, int i) {
        super(context, attributeSet, i);
        this.useDefaultImages = true;
        this.disabledDrawable = null;
        this.enabledDrawable = null;
        this.shouldShowBadge = true;
        this.disabledResourceId = 0;
        this.enabledResourceId = 0;
        this.badgePosition = 2;
        setupButton(context, attributeSet, i);
    }

    @Override
    public void setVisibility(int i) {
        super.setVisibility(i);
        this.button.setVisibility(i);
        this.badge.setVisibility(i);
    }

    void updateButton() {
        ButtonManager buttonManager = ButtonManager.getInstance();
        if (buttonManager.getButtonState().equals(ButtonManager.ButtonState.BUTTON_STATE_ENABLED)) {
            this.button.setEnabled(true);
            this.button.setBackgroundResource(0);
            this.button.setImageBitmap(null);
            if (this.useDefaultImages) {
                this.button.setImageBitmap(this.enabledDrawable);
            } else {
                this.button.setBackgroundResource(this.enabledResourceId);
            }
            if (buttonManager.getLabelState().equals(ButtonManager.LabelState.LABEL_STATE_NEW)) {
                this.badge.setText("NEW");
                showBadge();
                return;
            } else if (buttonManager.getLabelState().equals(ButtonManager.LabelState.LABEL_STATE_NORMAL)) {
                this.badge.setText(String.valueOf(Session.getSession().getUser().getUnclaimedAchievementCount()));
                showBadge();
                return;
            } else {
                this.badge.setText((CharSequence) null);
                this.badge.hide();
                return;
            }
        }
        this.button.setEnabled(false);
        this.badge.setText((CharSequence) null);
        this.badge.hide();
        this.button.setBackgroundResource(0);
        this.button.setImageBitmap(null);
        if (this.useDefaultImages) {
            this.button.setImageBitmap(this.disabledDrawable);
        } else {
            this.button.setBackgroundResource(this.disabledResourceId);
        }
    }

    protected ImageButton getButton() {
        return this.button;
    }

    protected boolean shouldShowBadge() {
        return this.shouldShowBadge;
    }

    protected void setShouldShowBadge(boolean z) {
        this.shouldShowBadge = z;
        updateButton();
    }

    protected void setBadgePosition(int i) {
        this.badgePosition = i;
        updateButton();
    }

    protected int getBadgePosition() {
        return this.badgePosition;
    }

    protected int getDisabledResourceId() {
        return this.disabledResourceId;
    }

    protected void setDisabledResourceId(int i) {
        this.useDefaultImages = false;
        this.disabledResourceId = i;
        updateButton();
    }

    protected int getEnabledResourceId() {
        return this.enabledResourceId;
    }

    protected void setEnabledResourceId(int i) {
        this.useDefaultImages = false;
        this.enabledResourceId = i;
        updateButton();
    }

    @Override
    protected void onDisplayHint(int i) {
        updateButton();
    }

    private void readDrawables() {
        this.disabledDrawable = BitmapFactory.decodeStream(PortalButton.class.getClassLoader().getResourceAsStream("com/sessionm/resources/icn_mportal_off.png"));
        this.enabledDrawable = BitmapFactory.decodeStream(PortalButton.class.getClassLoader().getResourceAsStream("com/sessionm/resources/icn_mportal_on.png"));
    }

    private void setupButton(Context context, AttributeSet attributeSet) {
        this.button = new ImageButton(getContext(), attributeSet);
        setupButton(context);
    }

    private void setupButton(Context context, AttributeSet attributeSet, int i) {
        this.button = new ImageButton(getContext(), attributeSet);
        setupButton(context);
    }

    private void setupButton(Context context) {
        if (this.button == null) {
            this.button = new ImageButton(getContext());
        }
        ButtonManager buttonManager = ButtonManager.getInstance();
        readDrawables();
        this.button.setOnClickListener(new View.OnClickListener() {
            @Override
            @SuppressLint({"DefaultLocale"})
            public void onClick(View view) {
                ButtonManager.getInstance().buttonPressed();
                SessionM.getInstance().presentActivity(SessionM.ActivityType.PORTAL, String.format("apps/%s/portal?origin=portal_button&z=%d", Session.getSession().getApiKey(), Long.valueOf(System.currentTimeMillis())));
            }
        });
        addView(this.button, new FrameLayout.LayoutParams(-1, -1));
        buttonManager.registerButton(this);
        this.badge = new BadgeView(getContext(), this.button);
        updateButton();
    }

    private void showBadge() {
        this.badge.setBadgePosition(this.badgePosition);
        this.badge.setBadgeMargin(0, -3);
        TranslateAnimation translateAnimation = new TranslateAnimation(0.0f, 0.0f, 0.0f, 8.0f);
        translateAnimation.setRepeatMode(2);
        translateAnimation.setInterpolator(new BounceInterpolator());
        translateAnimation.setFillAfter(true);
        translateAnimation.setDuration(400L);
        this.badge.show(translateAnimation);
    }
}
