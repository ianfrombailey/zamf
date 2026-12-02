package com.sessionm.ui.fragment;

import android.annotation.TargetApi;
import android.app.Activity;
import android.app.FragmentTransaction;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import com.sessionm.core.Session;
import com.sessionm.ui.ActivityController;
import com.sessionm.ui.SessionMViewContainer;

@TargetApi(11)
public class FragmentActivityController extends ActivityController {
    private Activity activityContext;
    private ActivityFragment fragment;
    private int fragmentFrameLayoutId;

    FragmentActivityController(ActivityFragment activityFragment, com.sessionm.api.Activity activity, Activity activity2, String str) {
        super(activity, activity2, str);
        this.fragmentFrameLayoutId = -1;
        this.activityContext = activity2;
        this.fragment = activityFragment;
    }

    @Override
    public void setActivityContext(Activity activity) {
        this.activityContext = activity;
    }

    @Override
    public Activity getActivityContext() {
        return this.activityContext;
    }

    public void setFragmentFrameLayoutId(int i) {
        if (i == -1) {
            throw new IllegalArgumentException("Fragment frame layout id  cannot be NO_ID");
        }
        View viewFindViewById = getActivityContext().findViewById(i);
        if (!(viewFindViewById instanceof FrameLayout)) {
            throw new IllegalArgumentException("Fragment parent must be instance of FrameLayout, " + viewFindViewById);
        }
        this.fragmentFrameLayoutId = i;
    }

    ActivityFragment getFragment() {
        return this.fragment;
    }

    @Override
    public void present() {
        if (this.fragmentFrameLayoutId == -1) {
            throw new IllegalStateException("Application managed Fragment cannot be explicitly presented with present() method.");
        }
        super.present();
    }

    @Override
    protected void resizeView(ViewGroup.LayoutParams layoutParams) {
        View view = this.fragment.getView();
        if (view != null) {
            view.setLayoutParams(layoutParams);
        }
    }

    @Override
    protected void launchDisplayContainer() {
        if (!this.fragment.isAdded()) {
            FragmentTransaction fragmentTransactionBeginTransaction = getActivityContext().getFragmentManager().beginTransaction();
            fragmentTransactionBeginTransaction.add(this.fragmentFrameLayoutId, this.fragment);
            if (getActivity().isAndroidActivity()) {
                fragmentTransactionBeginTransaction.addToBackStack(null);
            }
            fragmentTransactionBeginTransaction.commit();
        }
    }

    @Override
    protected void replaceDisplayContainer(ActivityController activityController) {
        this.fragment.replaceWithFragment(((FragmentActivityController) activityController).getFragment());
        dismiss(false);
        Session.getSession().notifyControllerStarted(activityController);
    }

    @Override
    protected void addChildDisplayContainer(ActivityController activityController) {
        this.fragment.addFragment(((FragmentActivityController) activityController).getFragment());
        Session.getSession().notifyControllerStarted(activityController);
    }

    @Override
    public void dismiss() {
        if (this.fragmentFrameLayoutId != -1) {
            super.dismiss();
        }
    }

    @Override
    protected void removeView(SessionMViewContainer sessionMViewContainer) {
        if (this.fragment.isAdded() && this.fragment.isResumed()) {
            FragmentTransaction fragmentTransactionBeginTransaction = this.fragment.getActivity().getFragmentManager().beginTransaction();
            fragmentTransactionBeginTransaction.remove(this.fragment);
            fragmentTransactionBeginTransaction.commit();
        }
    }
}
