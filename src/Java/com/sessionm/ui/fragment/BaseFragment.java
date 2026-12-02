package com.sessionm.ui.fragment;

import android.app.Activity;
import android.app.Fragment;
import android.app.FragmentTransaction;
import android.os.Bundle;
import android.util.Log;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;

public abstract class BaseFragment extends Fragment {
    private static final String TAG = "SessionM.Fragment";
    private Listener listener;
    private State state = State.DETACHED;

    public abstract void preloadView(Activity activity);

    enum State {
        ATTACHED,
        CREATED,
        CREATED_VIEW,
        STARTED,
        RESUMED,
        PAUSED,
        STOPPED,
        DESTROYED_VIEW,
        DESTROYED,
        DETACHED;

        public boolean isViewAvailable() {
            return ordinal() > CREATED.ordinal() && ordinal() < DESTROYED_VIEW.ordinal();
        }
    }

    public static abstract class Listener {
        public void onAttach(BaseFragment baseFragment) {
        }

        public void onCreate(BaseFragment baseFragment) {
        }

        public void onCreateView(BaseFragment baseFragment) {
        }

        public void onStart(BaseFragment baseFragment) {
        }

        public void onResume(BaseFragment baseFragment) {
        }

        public void onPause(BaseFragment baseFragment) {
        }

        public void onStop(BaseFragment baseFragment) {
        }

        public void onDestroyView(BaseFragment baseFragment) {
        }

        public void onDestroy(BaseFragment baseFragment) {
        }

        public void onDetach(BaseFragment baseFragment) {
        }

        public void onViewPreloadSucceeded(BaseFragment baseFragment) {
        }

        public void onViewPreloadFailed(BaseFragment baseFragment) {
        }
    }

    public void setListener(Listener listener) {
        this.listener = listener;
    }

    public Listener getListener() {
        return this.listener;
    }

    public void replaceWithFragment(Fragment fragment) {
        FragmentTransaction fragmentTransactionBeginTransaction = getFragmentManager().beginTransaction();
        fragmentTransactionBeginTransaction.replace(getId(), fragment);
        fragmentTransactionBeginTransaction.commit();
    }

    public void addFragment(Fragment fragment) {
        FragmentTransaction fragmentTransactionBeginTransaction = getFragmentManager().beginTransaction();
        fragmentTransactionBeginTransaction.add(getId(), fragment);
        fragmentTransactionBeginTransaction.addToBackStack(null);
        fragmentTransactionBeginTransaction.commit();
    }

    public State getState() {
        return this.state;
    }

    private void setState(State state) {
        if (Log.isLoggable("SessionM.Fragment", 3)) {
            Log.d("SessionM.Fragment", "State: " + state);
        }
        this.state = state;
    }

    @Override
    public void onAttach(Activity activity) {
        super.onAttach(activity);
        setState(State.ATTACHED);
        if (this.listener != null) {
            this.listener.onAttach(this);
        }
    }

    @Override
    public void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        setState(State.CREATED);
        if (this.listener != null) {
            this.listener.onCreate(this);
        }
    }

    @Override
    public View onCreateView(LayoutInflater layoutInflater, ViewGroup viewGroup, Bundle bundle) {
        super.onCreateView(layoutInflater, viewGroup, bundle);
        setState(State.CREATED_VIEW);
        if (this.listener != null) {
            this.listener.onCreateView(this);
            return null;
        }
        return null;
    }

    @Override
    public void onStart() {
        super.onStart();
        setState(State.STARTED);
        if (this.listener != null) {
            this.listener.onStart(this);
        }
    }

    @Override
    public void onResume() {
        super.onResume();
        setState(State.RESUMED);
        if (this.listener != null) {
            this.listener.onResume(this);
        }
    }

    @Override
    public void onPause() {
        super.onPause();
        setState(State.PAUSED);
        if (this.listener != null) {
            this.listener.onPause(this);
        }
    }

    @Override
    public void onStop() {
        super.onStart();
        setState(State.STOPPED);
        if (this.listener != null) {
            this.listener.onStop(this);
        }
    }

    @Override
    public void onDestroyView() {
        super.onDestroy();
        setState(State.DESTROYED_VIEW);
        if (this.listener != null) {
            this.listener.onDestroyView(this);
        }
    }

    @Override
    public void onDestroy() {
        super.onDestroy();
        setState(State.DESTROYED);
        if (this.listener != null) {
            this.listener.onDestroy(this);
        }
    }

    @Override
    public void onDetach() {
        super.onDetach();
        setState(State.DETACHED);
        if (this.listener != null) {
            this.listener.onDetach(this);
        }
    }
}
