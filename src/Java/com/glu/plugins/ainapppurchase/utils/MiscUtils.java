package com.glu.plugins.ainapppurchase.utils;

import com.glu.plugins.ainapppurchase.IAPType;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Locale;
import java.util.Set;

public class MiscUtils {
    public static final String IAP_MANAGED_ITEMS_KEY = "IAP_MANAGED_ITEMS";

    public static List<Boolean> mapManagedSKUs(PropertiesHelper helper, List<String> skus) {
        String property = helper.getProperty(IAP_MANAGED_ITEMS_KEY);
        if (property == null) {
            List<Boolean> ret = new ArrayList<>(skus.size());
            int count = skus.size();
            for (int i = 0; i < count; i++) {
                ret.add(false);
            }
            return ret;
        }
        return mapManagedSKUs(property, skus);
    }

    public static List<Boolean> mapManagedSKUs(String property, List<String> skus) {
        String[] managedSKUs = property.split("\\|");
        Set<String> managedSKUsSet = new HashSet<>(managedSKUs.length);
        for (String m : managedSKUs) {
            managedSKUsSet.add(m.toLowerCase(Locale.ENGLISH));
        }
        int count = skus.size();
        List<Boolean> ret = new ArrayList<>(count);
        for (String sku : skus) {
            boolean isManaged = managedSKUsSet.contains(sku.toLowerCase(Locale.ENGLISH));
            ret.add(Boolean.valueOf(isManaged));
        }
        return ret;
    }

    public static List<IAPType> adjustTypes(PropertiesHelper helper, List<String> skus, List<IAPType> types) {
        List<Boolean> managed = mapManagedSKUs(helper, skus);
        int count = skus.size();
        List<IAPType> ret = new ArrayList<>(count);
        for (int i = 0; i < count; i++) {
            IAPType t = types.get(i);
            if (t == IAPType.INAPPPURCHASE) {
                t = managed.get(i).booleanValue() ? IAPType.INAPPPURCHASE_MANAGED : IAPType.INAPPPURCHASE_UNMANAGED;
            }
            ret.add(t);
        }
        return ret;
    }
}
