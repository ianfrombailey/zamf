package com.glu.plugins.ainapppurchase;

import android.app.Activity;
import android.content.Intent;
import android.content.res.Resources;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.TextView;

public class SandboxedPurchaseActivity extends Activity {
    public static final String DATA_EXTRA = "data";
    public static final String DEVELOPER_PAYLOAD_EXTRA = "payload";
    public static final String MESSAGE_EXTRA = "message";
    public static final int REQUEST_CODE_PURCHASE = 2345;
    public static final int RESULT_CANCEL = 1;
    public static final int RESULT_ERROR = 2;
    public static final int RESULT_SUCCESS = 0;
    public static final String SIGNATURE_EXTRA = "signature";
    public static final String SKU_EXTRA = "sku";
    public static final String TOKEN_EXTRA = "token";
    public static final String TYPE_EXTRA = "type";
    private Intent resIntent;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Resources res = getResources();
        String packageName = getPackageName();
        Intent i = getIntent();
        final String sku = i.getStringExtra(SKU_EXTRA);
        final String payload = i.getStringExtra(DEVELOPER_PAYLOAD_EXTRA);
        int type = i.getIntExtra("type", 0);
        this.resIntent = new Intent();
        this.resIntent.putExtra(SKU_EXTRA, sku);
        this.resIntent.putExtra("type", type);
        this.resIntent.putExtra(DEVELOPER_PAYLOAD_EXTRA, payload);
        int layoutId = res.getIdentifier("sandboxed_purchase", "layout", packageName);
        setContentView(layoutId);
        int id = res.getIdentifier("sandbox_purchase_sku_text", "id", packageName);
        TextView text = (TextView) findViewById(id);
        String m = String.format("SKU: %s", sku);
        text.setText(m);
        int id2 = res.getIdentifier("sandbox_purchase_payload_text", "id", packageName);
        TextView text2 = (TextView) findViewById(id2);
        String m2 = String.format("Payload: %s", payload);
        text2.setText(m2);
        int id3 = res.getIdentifier("sandbox_purchase_buy_button", "id", packageName);
        Button button = (Button) findViewById(id3);
        button.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                String data = String.format("{ \"orderId\": \"123456789.987654321\", \"packageName\": \"com.glu.test\", \"productId\": \"%s\", \"purchaseTime\": 1352756432000, \"purchaseState\": 0, \"developerPayload\": \"%s\", \"purchaseToken\": \"sandbox.12345-67890-ABCDE\" }", sku, payload);
                SandboxedPurchaseActivity.this.success("", data, SandboxedPurchaseActivity.SIGNATURE_EXTRA);
            }
        });
        int id4 = res.getIdentifier("sandbox_purchase_cancel_button", "id", packageName);
        Button button2 = (Button) findViewById(id4);
        button2.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                SandboxedPurchaseActivity.this.cancel();
            }
        });
        int id5 = res.getIdentifier("sandbox_purchase_error_button", "id", packageName);
        Button button3 = (Button) findViewById(id5);
        button3.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                SandboxedPurchaseActivity.this.error("");
            }
        });
    }

    @Override
    public void onBackPressed() {
        cancel();
    }

    private void success(String token, String data, String signature) {
        this.resIntent.putExtra(TOKEN_EXTRA, token);
        this.resIntent.putExtra("data", data);
        this.resIntent.putExtra(SIGNATURE_EXTRA, signature);
        setResultAndClose(0);
    }

    private void error(String message) {
        this.resIntent.putExtra("message", message);
        setResultAndClose(2);
    }

    private void cancel() {
        setResultAndClose(1);
    }

    private void setResultAndClose(int retCode) {
        setResult(retCode, this.resIntent);
        finish();
    }
}
