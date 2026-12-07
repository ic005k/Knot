package com.x;

import android.content.Intent;
import android.content.SharedPreferences;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.RadioGroup;
import android.widget.TextView;
import androidx.appcompat.app.AppCompatActivity;

public class SportOptionActivity extends AppCompatActivity {

    private static final String PREF_NAME = "sport_setting";
    private static final String KEY_STEP_THRESHOLD = "step_threshold";
    private static final String KEY_STEP_LENGTH_CM = "step_length_cm";
    private static final String KEY_TOTAL_DISTANCE = "total_distance";
    private static final String KEY_TENCENT_MAP_KEY = "tencent_map_key";
    private static final String KEY_MAP_PROVIDER = "map_provider";
    // 地图标识
    public static final int MAP_OSM = 0;
    public static final int MAP_TENCENT = 1;

    private SharedPreferences mPref;
    private EditText mEtStepThreshold;
    private EditText mEtStepLength;
    private EditText mEtTotalDistance;
    private EditText mEtTencentKey;
    private RadioGroup mRgMapProvider;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mPref = getSharedPreferences(PREF_NAME, MODE_PRIVATE);

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int padding = dp2px(16);
        root.setPadding(padding, padding, padding, padding);
        root.setGravity(Gravity.FILL_HORIZONTAL);

        // 标记步数阈值
        TextView tvThreshold = new TextView(this);
        tvThreshold.setText(isZh() ? "标记步数阈值" : "Step Mark Threshold");
        root.addView(tvThreshold);

        mEtStepThreshold = new EditText(this);
        mEtStepThreshold.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        mEtStepThreshold.setText(
            String.valueOf(mPref.getInt(KEY_STEP_THRESHOLD, 10000))
        );
        root.addView(mEtStepThreshold);

        // 步长
        LinearLayout rowStepLen = new LinearLayout(this);
        rowStepLen.setOrientation(LinearLayout.HORIZONTAL);
        TextView tvStepLen = new TextView(this);
        tvStepLen.setText(isZh() ? "步长" : "Step Length");
        mEtStepLength = new EditText(this);
        mEtStepLength.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        mEtStepLength.setText(
            String.valueOf(mPref.getInt(KEY_STEP_LENGTH_CM, 35))
        );
        TextView tvCm = new TextView(this);
        tvCm.setText(" cm");
        rowStepLen.addView(tvStepLen);
        rowStepLen.addView(mEtStepLength);
        rowStepLen.addView(tvCm);
        root.addView(rowStepLen);

        // 运动总距离 + 校正按钮
        TextView tvDist = new TextView(this);
        tvDist.setText(isZh() ? "运动总距离：" : "Total Distance:");
        root.addView(tvDist);

        LinearLayout rowDist = new LinearLayout(this);
        rowDist.setOrientation(LinearLayout.HORIZONTAL);
        mEtTotalDistance = new EditText(this);
        mEtTotalDistance.setInputType(
            android.text.InputType.TYPE_CLASS_NUMBER |
                android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL
        );
        mEtTotalDistance.setText(
            String.valueOf(mPref.getFloat(KEY_TOTAL_DISTANCE, 6971.7f))
        );
        Button btnCorrect = new Button(this);
        btnCorrect.setText(isZh() ? "校正" : "Correct");
        btnCorrect.setOnClickListener(v -> saveDistance());
        rowDist.addView(mEtTotalDistance);
        rowDist.addView(btnCorrect);
        root.addView(rowDist);

        // 腾讯地图 Key
        TextView tvMapKey = new TextView(this);
        tvMapKey.setText(isZh() ? "腾讯地图Key：" : "Tencent Map Key:");
        root.addView(tvMapKey);

        LinearLayout rowKeyBtn = new LinearLayout(this);
        Button btnTestKey = new Button(this);
        btnTestKey.setText(isZh() ? "测试" : "Test");
        btnTestKey.setOnClickListener(v -> testTencentKey());
        Button btnApplyKey = new Button(this);
        btnApplyKey.setText(isZh() ? "申请Key" : "Apply Key");
        btnApplyKey.setOnClickListener(v -> openApplyKeyPage());
        rowKeyBtn.addView(btnTestKey);
        rowKeyBtn.addView(btnApplyKey);
        root.addView(rowKeyBtn);

        mEtTencentKey = new EditText(this);
        mEtTencentKey.setText(mPref.getString(KEY_TENCENT_MAP_KEY, ""));
        root.addView(mEtTencentKey);

        // 地图选择 OSM / 腾讯
        TextView tvMapSel = new TextView(this);
        tvMapSel.setText(isZh() ? "地图" : "Map");
        root.addView(tvMapSel);

        mRgMapProvider = new RadioGroup(this);
        mRgMapProvider.setOrientation(RadioGroup.HORIZONTAL);
        android.widget.RadioButton rbOsm = new android.widget.RadioButton(this);
        rbOsm.setText("OSM");
        rbOsm.setId(MAP_OSM);
        android.widget.RadioButton rbTencent = new android.widget.RadioButton(
            this
        );
        rbTencent.setText(isZh() ? "腾讯" : "Tencent");
        rbTencent.setId(MAP_TENCENT);
        mRgMapProvider.addView(rbOsm);
        mRgMapProvider.addView(rbTencent);
        int savedMap = mPref.getInt(KEY_MAP_PROVIDER, MAP_TENCENT);
        mRgMapProvider.check(savedMap == MAP_TENCENT ? MAP_TENCENT : MAP_OSM);
        mRgMapProvider.setOnCheckedChangeListener((group, checkedId) -> {
            mPref.edit().putInt(KEY_MAP_PROVIDER, checkedId).apply();
        });
        root.addView(mRgMapProvider);

        // 返回按钮（同时保存全部配置）
        Button btnReturn = new Button(this);
        btnReturn.setText(isZh() ? "返回" : "Return");
        btnReturn.setOnClickListener(v -> {
            saveAll();
            finish();
        });
        root.addView(btnReturn);

        setContentView(root);
    }

    private void saveAll() {
        SharedPreferences.Editor ed = mPref.edit();
        try {
            ed.putInt(
                KEY_STEP_THRESHOLD,
                Integer.parseInt(mEtStepThreshold.getText().toString())
            );
        } catch (Exception ignored) {}
        try {
            ed.putInt(
                KEY_STEP_LENGTH_CM,
                Integer.parseInt(mEtStepLength.getText().toString())
            );
        } catch (Exception ignored) {}
        ed.putString(KEY_TENCENT_MAP_KEY, mEtTencentKey.getText().toString());
        ed.apply();
    }

    private void saveDistance() {
        try {
            float val = Float.parseFloat(mEtTotalDistance.getText().toString());
            mPref.edit().putFloat(KEY_TOTAL_DISTANCE, val).apply();
        } catch (Exception ignored) {}
    }

    private void testTencentKey() {
        // 这里留空，你自己实现 Key 有效性测试
    }

    private void openApplyKeyPage() {
        // 跳转腾讯地图开发者申请页面，自行添加 Intent 打开网页
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }
}
