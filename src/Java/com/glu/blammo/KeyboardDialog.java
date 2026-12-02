package com.glu.blammo;

import android.app.Dialog;
import android.content.Context;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.text.InputType;
import android.view.Gravity;
import android.view.KeyEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.TextView;

// the text entry the game opens for names: one edit line at the bottom of the screen; back, done or losing focus
// hand the text to the renderer.
public class KeyboardDialog extends Dialog implements View.OnClickListener {
    private BlammoRenderer mBlammo;
    private Context mContext;
    private EditText mTxtInput;
    private TextView mTxtLabel;

    public KeyboardDialog(Context context, BlammoRenderer blammo, String initialText, String hintText) {
        super(context);
        this.mBlammo = null;
        this.mContext = null;
        this.mTxtInput = null;
        this.mTxtLabel = null;
        this.mContext = context;
        this.mBlammo = blammo;
        getWindow().setGravity(Gravity.BOTTOM);
        getWindow().requestFeature(Window.FEATURE_NO_TITLE);
        getWindow().clearFlags(WindowManager.LayoutParams.FLAG_DIM_BEHIND);
        ColorDrawable emptyDrawable = new ColorDrawable(Color.TRANSPARENT);
        getWindow().setBackgroundDrawable(emptyDrawable);
        setContentView(createKeyboardView(initialText, hintText));
    }

    private void dismissKeyboard() {
        String text = this.mTxtInput.getText().toString().trim();
        this.mBlammo.dismissKeyboardDialog(text);
    }

    @Override
    public void onClick(View v) {
        dismissKeyboard();
    }

    @Override
    public void onBackPressed() {
        dismissKeyboard();
    }

    protected View createKeyboardView(String initialText, String hintText) {
        this.mTxtInput = new EditText(this.mContext) {
            // back closes; search is swallowed
            @Override
            public boolean onKeyPreIme(int keyCode, KeyEvent event) {
                if (keyCode == KeyEvent.KEYCODE_BACK) {
                    KeyboardDialog.this.dismissKeyboard();
                }
                if (keyCode == KeyEvent.KEYCODE_SEARCH) {
                    return true;
                }
                return super.onKeyPreIme(keyCode, event);
            }

            @Override
            public void onWindowFocusChanged(boolean hasWindowFocus) {
                super.onWindowFocusChanged(hasWindowFocus);
                if (hasWindowFocus) {
                    InputMethodManager imm =
                        (InputMethodManager) KeyboardDialog.this.mContext.getSystemService(Context.INPUT_METHOD_SERVICE);
                    imm.showSoftInput(this, 0);
                } else {
                    KeyboardDialog.this.dismissKeyboard();
                }
            }
        };
        this.mTxtInput.setImeOptions(EditorInfo.IME_ACTION_DONE);
        if (initialText == null || initialText.isEmpty()) {
            this.mTxtInput.setHint(hintText);
            this.mTxtInput.setHintTextColor(Color.GRAY);
        } else {
            this.mTxtInput.setText(initialText);
        }
        this.mTxtInput.setInputType(InputType.TYPE_CLASS_TEXT);
        this.mTxtInput.setClickable(true);
        this.mTxtInput.setOnEditorActionListener(new TextView.OnEditorActionListener() {
            @Override
            public boolean onEditorAction(TextView v, int actionId, KeyEvent event) {
                if (actionId == EditorInfo.IME_ACTION_DONE) {
                    KeyboardDialog.this.dismissKeyboard();
                    return false;
                }
                return false;
            }
        });
        this.mTxtInput.setOnFocusChangeListener(new View.OnFocusChangeListener() {
            @Override
            public void onFocusChange(View v, boolean hasFocus) {
                if (hasFocus) {
                    KeyboardDialog.this.getWindow().setSoftInputMode(
                        WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
                }
            }
        });
        return this.mTxtInput;
    }
}
