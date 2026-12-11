package com.x;

import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;

public class SplashActivity extends AppCompatActivity {

    public static SplashActivity mInstance = null;
    private TextView mTextLogo;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        boolean isDark = ImmersiveUtil.applyRealImmersive(this);

        View decor = getWindow().getDecorView();
        if (isDark) {
            // 暗黑：状态栏、导航栏深色，图标浅色
            getWindow().setStatusBarColor(0xFF121212);
            getWindow().setNavigationBarColor(0xFF121212);
            decor.setSystemUiVisibility(
                decor.getSystemUiVisibility() &
                    ~View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR &
                    ~View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
            );
        } else {
            // 明亮：状态栏、导航栏白色，图标深色
            getWindow().setStatusBarColor(0xFFFFFFFF);
            getWindow().setNavigationBarColor(0xFFFFFFFF);
            decor.setSystemUiVisibility(
                decor.getSystemUiVisibility() |
                    View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR |
                    View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
            );
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setLayoutParams(
            new LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.MATCH_PARENT
            )
        );
        if (isDark) {
            root.setBackgroundColor(0xFF121212);
        } else {
            root.setBackgroundColor(0xFFFFFFFF);
        }

        mTextLogo = new TextView(this);
        mTextLogo.setText("KNOT");
        mTextLogo.setTextSize(64);
        mTextLogo.setGravity(Gravity.CENTER);
        if (isDark) {
            mTextLogo.setTextColor(0xFFEAEAEA);
        } else {
            mTextLogo.setTextColor(0xFF111111);
        }
        root.addView(mTextLogo);

        setContentView(root);

        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    // 拦截返回
                }
            }
        );
    }

    public void closeSplash() {
        runOnUiThread(() -> {
            if (!isFinishing()) {
                finish();
            }
        });
    }

    public static void closeInstance() {
        if (mInstance != null) {
            mInstance.closeSplash();
        }
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (mInstance == this) {
            mInstance = null;
        }
    }
}
