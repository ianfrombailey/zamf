package com.glu.plugins.ainapppurchase.tstore;

import com.tapjoy.TJAdUnitConstants;
import java.util.Locale;

class JSONResponse {
    public static final int INVALID_DATA_CODE = -1;
    private String api_version;
    private String identifier;
    private String method;
    private Result result;

    JSONResponse() {
    }

    public String apiVersion() {
        return this.api_version;
    }

    public String requestID() {
        return this.identifier;
    }

    public String method() {
        return this.method;
    }

    public Result result() {
        return this.result;
    }

    public void validate() throws InvalidDataException {
        notNull(this.api_version, null, "api_version");
        notNull(this.identifier, null, TJAdUnitConstants.String.IDENTIFIER);
        notNull(this.method, null, TJAdUnitConstants.String.METHOD);
        notNull(this.result, null, TJAdUnitConstants.EXTRA_RESULT);
        this.result.validate(this.method, TJAdUnitConstants.EXTRA_RESULT);
    }

    private static void notNull(Object o, String parent, String name) throws InvalidDataException {
        if (o == null) {
            String m = String.format("%s == null", concat(parent, name));
            throw new InvalidDataException(m);
        }
    }

    private static String concat(String parent, String name) {
        if (parent != null) {
            return parent + "." + name;
        }
        return name;
    }

    public static class Result {
        private String code;
        private String message;
        private Product[] product;
        private String receipt;
        private String txid;

        public int code() {
            if (this.code == null) {
                return -1;
            }
            try {
                return Integer.parseInt(this.code);
            } catch (NumberFormatException e) {
                return -1;
            }
        }

        public String message() {
            return this.message;
        }

        public String txID() {
            return this.txid;
        }

        public String receipt() {
            return this.receipt;
        }

        public Product[] products() {
            return this.product;
        }

        public void validate(String method, String parent) throws InvalidDataException {
            JSONResponse.notNull(this.code, parent, "code");
            if (code() == 0) {
                if (method.equals("purchase")) {
                    JSONResponse.notNull(this.receipt, parent, "receipt");
                    JSONResponse.notNull(this.txid, parent, "txid");
                }
                JSONResponse.notNull(this.product, parent, "product");
                int count = this.product.length;
                for (int i = 0; i < count; i++) {
                    Product p = this.product[i];
                    String pName = String.format(Locale.ENGLISH, "%s[%d]", JSONResponse.concat(parent, "product"), Integer.valueOf(i));
                    JSONResponse.notNull(p, null, pName);
                    p.validate(method, pName);
                }
            }
        }
    }

    public static class Product {
        private String id;
        private String kind;
        private String name;
        private String price;
        private Status status;
        private int validity;

        public String id() {
            return this.id;
        }

        public String name() {
            return this.name;
        }

        public String kind() {
            return this.kind;
        }

        public String price() {
            return this.price;
        }

        public int validity() {
            return this.validity;
        }

        public Status status() {
            return this.status;
        }

        public void validate(String method, String parent) throws InvalidDataException {
            JSONResponse.notNull(this.id, parent, "id");
            boolean info = method.equals("request_product_info");
            boolean history = method.equals("request_purchase_history");
            boolean changeProperties = method.equals("change_product_properties");
            if (info) {
                JSONResponse.notNull(this.name, parent, "name");
                JSONResponse.notNull(this.price, parent, "price");
            }
            if (history || changeProperties) {
                JSONResponse.notNull(this.status, parent, "status");
                this.status.validate(method, JSONResponse.concat(parent, "status"));
            }
            if (info || history) {
                JSONResponse.notNull(this.kind, parent, "kind");
            }
        }
    }

    public static class Status {
        private String code;
        private String message;

        public String code() {
            return this.code;
        }

        public String message() {
            return this.message;
        }

        public void validate(String method, String parent) throws InvalidDataException {
            JSONResponse.notNull(this.code, parent, "code");
            JSONResponse.notNull(this.message, parent, "message");
        }
    }

    public static class InvalidDataException extends Exception {
        private static final long serialVersionUID = 313459386464264321L;

        public InvalidDataException() {
        }

        public InvalidDataException(String message) {
            super(message);
        }
    }
}
