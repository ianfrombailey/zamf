package com.google.android.gms.maps;

import android.app.Activity;
import android.os.Bundle;
import android.os.RemoteException;
import android.support.v4.app.Fragment;
import android.util.AttributeSet;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import com.google.android.gms.common.GooglePlayServicesNotAvailableException;
import com.google.android.gms.dynamic.LifecycleDelegate;
import com.google.android.gms.internal.bb;
import com.google.android.gms.internal.bd;
import com.google.android.gms.internal.be;
import com.google.android.gms.internal.cv;
import com.google.android.gms.internal.cw;
import com.google.android.gms.internal.x;
import com.google.android.gms.maps.internal.IGoogleMapDelegate;
import com.google.android.gms.maps.internal.IMapFragmentDelegate;
import com.google.android.gms.maps.model.RuntimeRemoteException;

public class SupportMapFragment extends Fragment {
    private final b fE = new b(this);
    private GoogleMap ft;

    static class a implements LifecycleDelegate {
        private final Fragment fF;
        private final IMapFragmentDelegate fv;

        public a(Fragment fragment, IMapFragmentDelegate iMapFragmentDelegate) {
            this.fv = (IMapFragmentDelegate) x.d(iMapFragmentDelegate);
            this.fF = (Fragment) x.d(fragment);
        }

        public IMapFragmentDelegate aO() {
            return this.fv;
        }

        @Override
        public void onCreate(Bundle savedInstanceState) {
            try {
                Bundle bundle = savedInstanceState;
                if (savedInstanceState == null) {
                    bundle = new Bundle();
                }
                Bundle arguments = this.fF.getArguments();
                if (arguments != null && arguments.containsKey("MapOptions")) {
                    cv.a(bundle, "MapOptions", arguments.getParcelable("MapOptions"));
                }
                this.fv.onCreate(bundle);
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public View onCreateView(LayoutInflater inflater, ViewGroup container, Bundle savedInstanceState) {
            try {
                return (View) bd.a(this.fv.onCreateView(bd.f(inflater), bd.f(container), savedInstanceState));
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onDestroy() {
            try {
                this.fv.onDestroy();
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onDestroyView() {
            try {
                this.fv.onDestroyView();
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onInflate(Activity activity, Bundle attrs, Bundle savedInstanceState) {
            try {
                this.fv.onInflate(bd.f(activity), (GoogleMapOptions) attrs.getParcelable("MapOptions"), savedInstanceState);
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onLowMemory() {
            try {
                this.fv.onLowMemory();
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onPause() {
            try {
                this.fv.onPause();
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onResume() {
            try {
                this.fv.onResume();
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }

        @Override
        public void onSaveInstanceState(Bundle outState) {
            try {
                this.fv.onSaveInstanceState(outState);
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            }
        }
    }

    static class b extends bb<a> {
        private Activity ar;
        private final Fragment fF;
        protected be<a> fw;

        b(Fragment fragment) {
            this.fF = fragment;
        }

        static void a(b bVar, Activity activity) {
            bVar.setActivity(activity);
        }

        private void setActivity(Activity activity) {
            this.ar = activity;
            aP();
        }

        @Override
        protected void a(be<a> beVar) {
            this.fw = beVar;
            aP();
        }

        public void aP() {
            if (this.ar == null || this.fw == null || ag() != null) {
                return;
            }
            try {
                MapsInitializer.initialize(this.ar);
                this.fw.a(new a(this.fF, cw.g(this.ar).d(bd.f(this.ar))));
            } catch (RemoteException e) {
                throw new RuntimeRemoteException(e);
            } catch (GooglePlayServicesNotAvailableException e2) {
            }
        }
    }

    public static SupportMapFragment newInstance() {
        return new SupportMapFragment();
    }

    public static SupportMapFragment newInstance(GoogleMapOptions options) {
        SupportMapFragment supportMapFragment = new SupportMapFragment();
        Bundle bundle = new Bundle();
        bundle.putParcelable("MapOptions", options);
        supportMapFragment.setArguments(bundle);
        return supportMapFragment;
    }

    protected IMapFragmentDelegate aO() {
        this.fE.aP();
        if (this.fE.ag() == null) {
            return null;
        }
        return this.fE.ag().aO();
    }

    public final GoogleMap getMap() {
        IMapFragmentDelegate iMapFragmentDelegateAO = aO();
        if (iMapFragmentDelegateAO == null) {
            return null;
        }
        try {
            IGoogleMapDelegate map = iMapFragmentDelegateAO.getMap();
            if (map == null) {
                return null;
            }
            if (this.ft == null || this.ft.aF().asBinder() != map.asBinder()) {
                this.ft = new GoogleMap(map);
            }
            return this.ft;
        } catch (RemoteException e) {
            throw new RuntimeRemoteException(e);
        }
    }

    @Override
    public void onAttach(Activity activity) {
        super.onAttach(activity);
        b.a(this.fE, activity);
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        this.fE.onCreate(savedInstanceState);
    }

    @Override
    public View onCreateView(LayoutInflater inflater, ViewGroup container, Bundle savedInstanceState) {
        return this.fE.onCreateView(inflater, container, savedInstanceState);
    }

    @Override
    public void onDestroy() {
        this.fE.onDestroy();
        super.onDestroy();
    }

    @Override
    public void onDestroyView() {
        this.fE.onDestroyView();
        super.onDestroyView();
    }

    @Override
    public void onInflate(Activity activity, AttributeSet attrs, Bundle savedInstanceState) {
        super.onInflate(activity, attrs, savedInstanceState);
        b.a(this.fE, activity);
        GoogleMapOptions googleMapOptionsCreateFromAttributes = GoogleMapOptions.createFromAttributes(activity, attrs);
        Bundle bundle = new Bundle();
        bundle.putParcelable("MapOptions", googleMapOptionsCreateFromAttributes);
        this.fE.onInflate(activity, bundle, savedInstanceState);
    }

    @Override
    public void onLowMemory() {
        this.fE.onLowMemory();
        super.onLowMemory();
    }

    @Override
    public void onPause() {
        this.fE.onPause();
        super.onPause();
    }

    @Override
    public void onResume() {
        super.onResume();
        this.fE.onResume();
    }

    @Override
    public void onSaveInstanceState(Bundle outState) {
        this.fE.onSaveInstanceState(outState);
        super.onSaveInstanceState(outState);
    }

    @Override
    public void setArguments(Bundle args) {
        super.setArguments(args);
    }
}
