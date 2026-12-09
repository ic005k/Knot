package com.x;

import android.content.Intent;
import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;

public class ProgressActivity extends AppCompatActivity {

    public static ProgressActivity mInstance = null;
    public static final String EXTRA_TEXT = "text";
    public static final String EXTRA_PROGRESS = "progress";

    private TextView mInfoText;
    private ProgressBar mProgressBar;
    private boolean mIsDark;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        mIsDark = ImmersiveUtil.applyRealImmersive(this);

        int bgColor = mIsDark ? 0xFF1A1A1A : 0xFFF5F5F5;
        int textColor = mIsDark ? 0xFFEAEAEA : 0xFF111111;

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(android.view.Gravity.CENTER);
        root.setBackgroundColor(bgColor);

        int pad = dp2px(32);
        root.setPadding(pad, pad, pad, pad);

        LinearLayout contentWrap = new LinearLayout(this);
        contentWrap.setOrientation(LinearLayout.VERTICAL);
        contentWrap.setGravity(android.view.Gravity.CENTER_HORIZONTAL);

        mInfoText = new TextView(this);
        mInfoText.setTextSize(16);
        mInfoText.setTextColor(textColor);
        LinearLayout.LayoutParams textLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        textLp.bottomMargin = dp2px(16);
        mInfoText.setLayoutParams(textLp);

        mProgressBar = new ProgressBar(
            this,
            null,
            android.R.attr.progressBarStyleHorizontal
        );
        mProgressBar.setMax(100);
        LinearLayout.LayoutParams barLp = new LinearLayout.LayoutParams(
            dp2px(260),
            dp2px(12)
        );
        barLp.bottomMargin = dp2px(20);
        mProgressBar.setLayoutParams(barLp);

        Button btnCancel = new Button(this);
        btnCancel.setText(isZh() ? "取消" : "Cancel");
        btnCancel.setOnClickListener(v -> {
            MyActivity.PublicJavaCallCpp("progress_cancel");
            finish();
        });

        contentWrap.addView(mInfoText);
        contentWrap.addView(mProgressBar);
        contentWrap.addView(btnCancel);
        root.addView(contentWrap);

        setContentView(root);

        // 新返回回调，手势返回也能捕获
        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    //MyActivity.PublicJavaCallCpp("progress_cancel");
                    //finish();
                }
            }
        );

        Intent intent = getIntent();
        if (intent != null) {
            String initText = intent.getStringExtra(EXTRA_TEXT);
            int initProgress = intent.getIntExtra(EXTRA_PROGRESS, 0);
            mInfoText.setText(initText);
            mProgressBar.setProgress(initProgress);
        }
    }

    public void setInfoText(String text) {
        runOnUiThread(() -> mInfoText.setText(text));
    }

    public void setProgressValue(int val) {
        runOnUiThread(() -> mProgressBar.setProgress(val));
    }

    public void closeWindow() {
        runOnUiThread(() -> {
            if (!isFinishing()) {
                finish();
            }
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (mInstance == this) {
            mInstance = null;
        }
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }
}
