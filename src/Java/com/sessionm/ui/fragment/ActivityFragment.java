package com.sessionm.ui.fragment;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.os.Bundle;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import com.sessionm.api.SessionM;
import com.sessionm.core.AchievementImpl;
import com.sessionm.json.JSONObject;
import com.sessionm.ui.ActivityController;
import com.sessionm.ui.ProgressViewController;

public class ActivityFragment extends BaseFragment {
    public static final String ACTIVITY_TYPE_ARG_KEY = "ACTIVITY_TYPE_ARG_KEY";
    public static final String JSON_DATA_ARG_KEY = "JSON_DATA_ARG_KEY";
    public static final String URL_ARG_KEY = "URL_ARG_KEY";
    private FragmentActivityController activityController;
    private SessionM.ActivityType activityType = SessionM.ActivityType.PORTAL;
    private String contentUrl;
    private String jsonContentData;
    private ProgressViewController loadingIndicator;
    private FrameLayout rootLayout;

    @SuppressLint({"NewApi"})
    public ActivityFragment() {
        setRetainInstance(true);
    }

    public FragmentActivityController getActivityController(Activity activity) {
        if (activity == null) {
            throw new NullPointerException("Fragment controller is not available for null activity");
        }
        if (this.activityController == null) {
            com.sessionm.api.Activity activity2 = new com.sessionm.api.Activity(this.activityType);
            if (this.contentUrl != null) {
                this.activityController = new FragmentActivityController(this, activity2, activity, this.contentUrl);
            } else if (this.jsonContentData != null) {
                this.activityController = new FragmentActivityController(this, activity2, activity, JSONObject.create(this.jsonContentData).getString(AchievementImpl.ACHIEVEMENT_PRELOAD_URL));
            } else {
                this.activityController = new FragmentActivityController(this, activity2, activity, null);
            }
        }
        return this.activityController;
    }

    @Override
    public void setArguments(Bundle bundle) {
        super.setArguments(bundle);
        initArguments(bundle);
    }

    @Override
    public void onAttach(Activity activity) {
        super.onAttach(activity);
        getActivityController(activity).setActivityContext(activity);
    }

    @Override
    @SuppressLint({"NewApi"})
    public void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        initArguments(getArguments());
    }

    private void initArguments(Bundle bundle) {
        if (bundle != null) {
            this.activityType = SessionM.ActivityType.valueOf(bundle.getString(ACTIVITY_TYPE_ARG_KEY));
            this.contentUrl = bundle.getString(URL_ARG_KEY);
            this.jsonContentData = bundle.getString(JSON_DATA_ARG_KEY);
        }
    }

    @Override
    @SuppressLint({"NewApi"})
    public View onCreateView(LayoutInflater layoutInflater, ViewGroup viewGroup, Bundle bundle) {
        super.onCreateView(layoutInflater, viewGroup, bundle);
        if (this.rootLayout != null) {
            if (this.activityController.getState() == ActivityController.State.DISMISSED) {
                return null;
            }
            ViewGroup viewGroup2 = (ViewGroup) this.rootLayout.getParent();
            if (viewGroup2 != null) {
                viewGroup2.removeView(this.rootLayout);
            }
            return this.rootLayout;
        }
        FragmentActivityController activityController = getActivityController(getActivity());
        Activity activity = getActivity();
        this.rootLayout = new FrameLayout(activity);
        this.rootLayout.setLayoutParams(activityController.getLayoutParams());
        this.rootLayout.setBackgroundColor(0);
        this.loadingIndicator = new ProgressViewController(activity, this.rootLayout, new ProgressViewController.Listener() {
            @Override
            public void onReloadStarted() {
                ActivityFragment.this.loadAndDisplayView();
            }

            @Override
            public void onCancel() {
            }
        });
        ActivityController.State state = activityController.getState();
        if (state == ActivityController.State.PRESENTED) {
            this.rootLayout.addView(activityController.getViewContainer().getViewGroup());
        } else if (state == ActivityController.State.DISMISSED) {
            if (activityController.getActivity().isAndroidActivity()) {
                this.loadingIndicator.present();
            }
            loadAndDisplayView();
        } else if (state == ActivityController.State.LOADED_WEBVIEW) {
            displayView();
        } else if (state != ActivityController.State.PRESENTED) {
            this.loadingIndicator.present();
            if (state == ActivityController.State.UNPRESENTABLE) {
                this.loadingIndicator.setReloadPropmptState(true);
            }
        }
        return this.rootLayout;
    }

    @Override
    public void onResume() {
        super.onResume();
        if (this.activityController.getState() == ActivityController.State.DISMISSED) {
            this.activityController.removeView(null);
        }
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        if (this.activityController != null) {
            this.activityController.dismiss();
            this.activityController = null;
            this.rootLayout = null;
            this.loadingIndicator = null;
        }
    }

    @Override
    public void preloadView(Activity activity) {
        getActivityController(activity).prepare(new ActivityController.PrepareListener() {
            @Override
            public void onPrepared() {
                BaseFragment.Listener listener = ActivityFragment.this.getListener();
                if (listener != null) {
                    listener.onViewPreloadSucceeded(ActivityFragment.this);
                }
            }

            @Override
            public void onFailure(Throwable th) {
                BaseFragment.Listener listener = ActivityFragment.this.getListener();
                if (listener != null) {
                    listener.onViewPreloadFailed(ActivityFragment.this);
                }
            }
        });
    }

    private void displayView() {
        if (getState().isViewAvailable()) {
            this.loadingIndicator.dismiss();
            this.rootLayout.addView(this.activityController.getViewContainer().getViewGroup());
            this.activityController.displayView();
        }
    }

    @SuppressLint({"NewApi"})
    private void loadAndDisplayView() {
        final FragmentActivityController activityController = getActivityController(getActivity());
        activityController.prepare(new ActivityController.PrepareListener() {
            @Override
            public void onPrepared() {
                ActivityFragment.this.displayView();
            }

            @Override
            public void onFailure(Throwable th) {
                activityController.getActivityContext().runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        ActivityFragment.this.loadingIndicator.setReloadPropmptState(true);
                    }
                });
            }
        });
    }
}
