package com.amazon.inapp.purchasing;

import java.util.Iterator;
import java.util.Set;

final class ItemDataRequest extends Request {
    private final Set<String> _skus;

    ItemDataRequest(Set<String> set) {
        Validator.validateNotNull(set, "skus");
        Validator.validateNotEmpty(set, "skus");
        Iterator<String> it = set.iterator();
        while (it.hasNext()) {
            if (it.next().trim().length() == 0) {
                throw new IllegalArgumentException("Empty SKU values are not allowed");
            }
        }
        int i = 100;
        if (set.size() > i) {
            throw new IllegalArgumentException(set.size() + " SKUs were provided, but no more than " + i + " SKUs are allowed");
        }
        this._skus = set;
    }

    @Override
    Runnable getRunnable() {
        return new Runnable() {
            @Override
            public void run() {
                ImplementationFactory.getRequestHandler().sendItemDataRequest(ItemDataRequest.this._skus, ItemDataRequest.this.getRequestId());
            }
        };
    }
}
