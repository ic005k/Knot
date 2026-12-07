package com.x;

import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.RadioGroup;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;

public class SportOptionActivity extends AppCompatActivity {

    public static SportOptionActivity mInstance = null;

    public static final String EXTRA_OPT_ARRAY = "opt_array";
    public static final int MAP_OSM = 0;
    public static final int MAP_TENCENT = 1;

    private EditText mEtStepThreshold;
    private EditText mEtStepLength;
    private EditText mEtTotalDistance;
    private EditText mEtTencentKey;
    private RadioGroup mRgMapProvider;
    private boolean mIsDark;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        mIsDark = ImmersiveUtil.applyRealImmersive(this);
        int bgColor = mIsDark ? Color.BLACK : Color.WHITE;
        int textColor = mIsDark ? Color.WHITE : Color.BLACK;
        int dividerColor = mIsDark ? 0xFF444444 : 0xFFCCCCCC;
        int btnBgColor = mIsDark ? 0xFF333333 : 0xFFEEEEEE;
        int btnTextColor = mIsDark ? Color.WHITE : Color.BLACK;

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int padding = dp2px(16);
        root.setPadding(padding, padding, padding, padding);
        root.setGravity(Gravity.FILL_HORIZONTAL);
        root.setBackgroundColor(bgColor);

        // 标记步数阈值
        TextView tvThreshold = new TextView(this);
        tvThreshold.setText(isZh() ? "标记步数阈值" : "Step Mark Threshold");
        tvThreshold.setTextColor(textColor);
        root.addView(tvThreshold);

        mEtStepThreshold = new EditText(this);
        mEtStepThreshold.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        mEtStepThreshold.setTextColor(textColor);
        mEtStepThreshold.setMinHeight(dp2px(36));
        mEtStepThreshold.setMinWidth(dp2px(80));
        root.addView(mEtStepThreshold);

        addDivider(root, dividerColor);

        // 步长
        LinearLayout rowStepLen = new LinearLayout(this);
        rowStepLen.setOrientation(LinearLayout.HORIZONTAL);

        TextView tvStepLen = new TextView(this);
        tvStepLen.setText(isZh() ? "步长" : "Step Length");
        tvStepLen.setTextColor(textColor);

        mEtStepLength = new EditText(this);
        mEtStepLength.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        mEtStepLength.setTextColor(textColor);
        mEtStepLength.setMinHeight(dp2px(36));
        mEtStepLength.setMinWidth(dp2px(80));

        TextView tvCm = new TextView(this);
        tvCm.setText(" cm");
        tvCm.setTextColor(textColor);

        rowStepLen.addView(tvStepLen);
        rowStepLen.addView(mEtStepLength);
        rowStepLen.addView(tvCm);
        root.addView(rowStepLen);

        addDivider(root, dividerColor);

        // 运动总距离 + 校正按钮
        TextView tvDist = new TextView(this);
        tvDist.setText(isZh() ? "运动总距离：" : "Total Distance:");
        tvDist.setTextColor(textColor);
        root.addView(tvDist);

        LinearLayout rowDist = new LinearLayout(this);
        rowDist.setOrientation(LinearLayout.HORIZONTAL);

        mEtTotalDistance = new EditText(this);
        mEtTotalDistance.setInputType(
            android.text.InputType.TYPE_CLASS_NUMBER |
                android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
        );
        mEtTotalDistance.setTextColor(textColor);
        mEtTotalDistance.setMinHeight(dp2px(36));
        mEtTotalDistance.setMinWidth(dp2px(80));
        LinearLayout.LayoutParams etLp = new LinearLayout.LayoutParams(
            0,
            LinearLayout.LayoutParams.WRAP_CONTENT,
            1.0f
        );
        mEtTotalDistance.setLayoutParams(etLp);

        View spacer = new View(this);
        LinearLayout.LayoutParams spacerLp = new LinearLayout.LayoutParams(
            dp2px(16),
            0
        );
        spacer.setLayoutParams(spacerLp);

        Button btnCorrect = new Button(this);
        btnCorrect.setText(isZh() ? "校正" : "Correct");
        btnCorrect.setBackgroundColor(btnBgColor);
        btnCorrect.setTextColor(btnTextColor);
        btnCorrect.setOnClickListener(v -> {
            String distVal = mEtTotalDistance.getText().toString();
            MyActivity.PublicJavaCallCpp("sport_option_correct|==|" + distVal);
        });

        rowDist.addView(mEtTotalDistance);
        rowDist.addView(spacer);
        rowDist.addView(btnCorrect);
        root.addView(rowDist);

        addDivider(root, dividerColor);

        // 腾讯地图 Key
        TextView tvMapKey = new TextView(this);
        tvMapKey.setText(isZh() ? "腾讯地图Key：" : "Tencent Map Key:");
        tvMapKey.setTextColor(textColor);
        root.addView(tvMapKey);

        LinearLayout rowKeyBtn = new LinearLayout(this);
        Button btnTestKey = new Button(this);
        btnTestKey.setText(isZh() ? "测试" : "Test");
        btnTestKey.setBackgroundColor(btnBgColor);
        btnTestKey.setTextColor(btnTextColor);
        btnTestKey.setOnClickListener(v -> {
            String keyVal = mEtTencentKey.getText().toString();
            MyActivity.PublicJavaCallCpp("sport_option_test_key|==|" + keyVal);
        });

        Button btnApplyKey = new Button(this);
        btnApplyKey.setText(isZh() ? "申请Key" : "Apply Key");
        btnApplyKey.setBackgroundColor(btnBgColor);
        btnApplyKey.setTextColor(btnTextColor);
        btnApplyKey.setOnClickListener(v -> {
            MyActivity.PublicJavaCallCpp("sport_option_apply_key");
        });

        // 两个按钮之间增加间隔
        View btnSpacer = new View(this);
        LinearLayout.LayoutParams btnSpacerLp = new LinearLayout.LayoutParams(
            dp2px(12),
            0
        );
        btnSpacer.setLayoutParams(btnSpacerLp);

        rowKeyBtn.addView(btnTestKey);
        rowKeyBtn.addView(btnSpacer);
        rowKeyBtn.addView(btnApplyKey);
        root.addView(rowKeyBtn);

        mEtTencentKey = new EditText(this);
        mEtTencentKey.setTextColor(textColor);
        root.addView(mEtTencentKey);

        addDivider(root, dividerColor);

        // 地图选择
        TextView tvMapSel = new TextView(this);
        tvMapSel.setText(isZh() ? "地图" : "Map");
        tvMapSel.setTextColor(textColor);
        root.addView(tvMapSel);

        mRgMapProvider = new RadioGroup(this);
        android.widget.RadioButton rbOsm = new android.widget.RadioButton(this);
        rbOsm.setText("OSM");
        rbOsm.setTextColor(textColor);
        rbOsm.setId(MAP_OSM);

        android.widget.RadioButton rbTencent = new android.widget.RadioButton(
            this
        );
        rbTencent.setText(isZh() ? "腾讯" : "Tencent");
        rbTencent.setTextColor(textColor);
        rbTencent.setId(MAP_TENCENT);

        mRgMapProvider.addView(rbOsm);
        mRgMapProvider.addView(rbTencent);
        root.addView(mRgMapProvider);

        addDivider(root, dividerColor);

        // 返回按钮
        Button btnReturn = new Button(this);
        btnReturn.setText(isZh() ? "返回" : "Return");
        btnReturn.setBackgroundColor(btnBgColor);
        btnReturn.setTextColor(btnTextColor);
        btnReturn.setOnClickListener(v -> sendToCppAndFinish());
        root.addView(btnReturn);

        setContentView(root);

        // 读取传入数组填充
        Intent intent = getIntent();
        String[] arr = intent.getStringArrayExtra(EXTRA_OPT_ARRAY);
        if (arr != null && arr.length >= 5) {
            mEtStepThreshold.setText(arr[0]);
            mEtStepLength.setText(arr[1]);
            mEtTotalDistance.setText(arr[2]);
            mEtTencentKey.setText(arr[3]);
            try {
                int mapId = Integer.parseInt(arr[4]);
                mRgMapProvider.check(mapId);
            } catch (Exception ignored) {}
        }

        // 返回键回调
        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    sendToCppAndFinish();
                }
            }
        );
    }

    private void addDivider(LinearLayout parent, int color) {
        View divider = new View(this);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            LinearLayout.LayoutParams.MATCH_PARENT,
            dp2px(1)
        );
        lp.setMargins(0, dp2px(8), 0, dp2px(8));
        divider.setLayoutParams(lp);
        divider.setBackgroundColor(color);
        parent.addView(divider);
    }

    private void sendToCppAndFinish() {
        String thresh = mEtStepThreshold.getText().toString();
        String stepLen = mEtStepLength.getText().toString();
        String dist = mEtTotalDistance.getText().toString();
        String key = mEtTencentKey.getText().toString();
        String mapProvider = String.valueOf(
            mRgMapProvider.getCheckedRadioButtonId()
        );

        String msg =
            "sport_option_save|==|" +
            thresh +
            "|==|" +
            stepLen +
            "|==|" +
            dist +
            "|==|" +
            key +
            "|==|" +
            mapProvider;
        MyActivity.PublicJavaCallCpp(msg);
        finish();
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void showMessage(String msg) {
        runOnUiThread(() -> {
            boolean dark = ImmersiveUtil.applyRealImmersive(this);
            int textColor = dark ? Color.WHITE : Color.BLACK;
            new android.app.AlertDialog.Builder(this)
                .setMessage(msg)
                .setPositiveButton(isZh() ? "确定" : "OK", (d, w) -> {})
                .show();
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mInstance = null;
    }
}
