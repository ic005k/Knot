package com.x;

import android.content.Intent;
import android.content.SharedPreferences;
import android.content.res.Configuration;
import android.os.Bundle;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;
import java.util.ArrayList;

public class SportActivity extends AppCompatActivity {

    public static SportActivity mInstance = null;

    private androidx.appcompat.app.AlertDialog mAiLoadingDialog;

    public static final String EXTRA_INIT_INFO = "init_info";
    private static final String PREF_NAME = "sport_setting";
    private static final String KEY_LAST_TYPE = "sport_last_type";
    private static final String KEY_LAST_VOICE = "sport_last_voice";
    private static final String KEY_IS_RUNNING = "sport_is_running";

    private TextView mTvSpeed;
    private TextView mTvInfo;
    private LinearLayout mSlideTrack;
    private View mSlideThumb;
    private TextView mSlideHintText;
    private RadioGroup mRadioGroupType;
    private RadioButton mRbRide;
    private RadioButton mRbWalk;
    private RadioButton mRbRun;
    private CheckBox mCbVoice;
    private TextView mTvDirectionLabel;

    private boolean mIsDark;
    private boolean mIsRunning = false;
    private int mThumbWidth;

    public static final int TYPE_RIDE = 0;
    public static final int TYPE_WALK = 1;
    public static final int TYPE_RUN = 2;

    private SharedPreferences mPref;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;
        mPref = getSharedPreferences(PREF_NAME, MODE_PRIVATE);

        // 读取保存的运动状态
        mIsRunning = mPref.getBoolean(KEY_IS_RUNNING, false);

        mIsDark = ImmersiveUtil.applyRealImmersive(this);

        Intent intent = getIntent();
        String initInfoText = intent.getStringExtra(EXTRA_INIT_INFO);
        if (initInfoText == null) {
            initInfoText = isZh() ? "总距离：0.00 km" : "Total: 0.00 km";
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int padding = dp2px(16);
        root.setPadding(padding, padding, padding, padding);
        root.setBackgroundColor(mIsDark ? 0xFF121820 : 0xFFF4F4F4);

        // 顶部行：方向标签（左）、语音复选框、AI按钮
        LinearLayout topRow = new LinearLayout(this);
        topRow.setOrientation(LinearLayout.HORIZONTAL);
        topRow.setGravity(Gravity.CENTER_VERTICAL);
        topRow.setLayoutParams(
            new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT
            )
        );

        mTvDirectionLabel = new TextView(this);
        mTvDirectionLabel.setText(isZh() ? "方向" : "Direction");
        mTvDirectionLabel.setTextColor(mIsDark ? 0xFFFFFFFF : 0xFF000000);
        LinearLayout.LayoutParams labelLp = new LinearLayout.LayoutParams(
            0,
            ViewGroup.LayoutParams.WRAP_CONTENT,
            1.0f
        );
        mTvDirectionLabel.setLayoutParams(labelLp);

        mCbVoice = new CheckBox(this);
        mCbVoice.setText(isZh() ? "语音" : "Voice");
        mCbVoice.setTextColor(mIsDark ? 0xFFFFFFFF : 0xFF000000);
        boolean savedVoice = mPref.getBoolean(KEY_LAST_VOICE, false);
        mCbVoice.setChecked(savedVoice);
        mCbVoice.setOnCheckedChangeListener((buttonView, isChecked) -> {
            mPref.edit().putBoolean(KEY_LAST_VOICE, isChecked).apply();
            MyActivity.PublicJavaCallCpp(
                "sport_voice|==|" + (isChecked ? "1" : "0")
            );
        });

        // AI 按钮
        TextView btnAi = new TextView(this);
        btnAi.setText(isZh() ? "AI" : "AI");
        btnAi.setTextColor(0xFFFFFFFF);
        btnAi.setBackgroundColor(0xFF339966);
        btnAi.setPadding(dp2px(10), dp2px(4), dp2px(10), dp2px(4));
        LinearLayout.LayoutParams aiLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        aiLp.setMargins(dp2px(8), 0, 0, 0);
        btnAi.setLayoutParams(aiLp);
        btnAi.setClickable(true);
        btnAi.setOnClickListener(v -> {
            showAiLoadingDialog();
            MyActivity.PublicJavaCallCpp("sport_ai");
        });

        topRow.addView(mTvDirectionLabel);
        topRow.addView(mCbVoice);
        topRow.addView(btnAi);
        root.addView(topRow);

        // 速度区域，不再强制正方形
        LinearLayout speedWrap = new LinearLayout(this);
        LinearLayout.LayoutParams speedWrapLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        speedWrapLp.gravity = Gravity.CENTER_HORIZONTAL;
        speedWrap.setLayoutParams(speedWrapLp);
        speedWrap.setGravity(Gravity.CENTER);
        speedWrap.setBackgroundColor(mIsDark ? 0xFF222830 : 0xFFE8E8E8);
        // 给一点内边距，不要紧贴文字
        speedWrap.setPadding(dp2px(24), dp2px(8), dp2px(24), dp2px(8));

        LinearLayout speedInner = new LinearLayout(this);
        speedInner.setOrientation(LinearLayout.VERTICAL);
        speedInner.setGravity(Gravity.CENTER);

        mTvSpeed = new TextView(this);
        mTvSpeed.setText("0.0");
        mTvSpeed.setTextSize(32);
        mTvSpeed.setTextColor(mIsDark ? 0xFF66CCFF : 0xFF2266AA);

        TextView tvUnit = new TextView(this);
        tvUnit.setText("km/h");
        tvUnit.setTextSize(16);
        tvUnit.setTextColor(mIsDark ? 0xFFCCCCCC : 0xFF444444);

        speedInner.addView(mTvSpeed);
        speedInner.addView(tvUnit);
        speedWrap.addView(speedInner);
        root.addView(speedWrap);

        // 运动类型单选组
        mRadioGroupType = new RadioGroup(this);
        mRadioGroupType.setOrientation(RadioGroup.HORIZONTAL);
        mRadioGroupType.setGravity(Gravity.CENTER);
        mRadioGroupType.setPadding(0, dp2px(16), 0, dp2px(16));

        int radioTextColor = mIsDark ? 0xFFFFFFFF : 0xFF000000;

        mRbRide = new RadioButton(this);
        mRbRide.setText(isZh() ? "骑行" : "Ride");
        mRbRide.setTextColor(radioTextColor);
        mRbRide.setId(TYPE_RIDE);

        mRbWalk = new RadioButton(this);
        mRbWalk.setText(isZh() ? "徒步" : "Walk");
        mRbWalk.setTextColor(radioTextColor);
        mRbWalk.setId(TYPE_WALK);

        mRbRun = new RadioButton(this);
        mRbRun.setText(isZh() ? "跑步" : "Run");
        mRbRun.setTextColor(radioTextColor);
        mRbRun.setId(TYPE_RUN);

        mRadioGroupType.addView(mRbRide);
        mRadioGroupType.addView(mRbWalk);
        mRadioGroupType.addView(mRbRun);
        root.addView(mRadioGroupType);

        // 读取上次选中类型，默认骑行
        int savedType = mPref.getInt(KEY_LAST_TYPE, TYPE_RIDE);
        mRadioGroupType.check(savedType);
        mRadioGroupType.setOnCheckedChangeListener((group, checkedId) -> {
            mPref.edit().putInt(KEY_LAST_TYPE, checkedId).apply();
        });

        // 滑动开关容器
        LinearLayout slideWrap = new LinearLayout(this);
        slideWrap.setOrientation(LinearLayout.HORIZONTAL);
        slideWrap.setGravity(Gravity.CENTER_VERTICAL);
        LinearLayout.LayoutParams slideWrapLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            dp2px(56)
        );
        slideWrapLp.setMargins(0, 0, 0, dp2px(16));
        slideWrap.setLayoutParams(slideWrapLp);

        mSlideTrack = new LinearLayout(this);
        mSlideTrack.setBackgroundColor(0xFF888888);
        mSlideTrack.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams trackLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT
        );
        mSlideTrack.setLayoutParams(trackLp);

        mSlideHintText = new TextView(this);
        mSlideHintText.setText(
            isZh() ? "滑到右边开始或停止运动" : "Slide to right to start / stop"
        );
        mSlideHintText.setTextColor(0xFFEEEEEE);
        mSlideTrack.addView(mSlideHintText);

        mSlideThumb = new View(this);
        mThumbWidth = dp2px(48);
        LinearLayout.LayoutParams thumbLp = new LinearLayout.LayoutParams(
            mThumbWidth,
            ViewGroup.LayoutParams.MATCH_PARENT
        );
        mSlideThumb.setLayoutParams(thumbLp);
        mSlideThumb.setBackgroundColor(0xBB2880E0);

        mSlideTrack.setOnTouchListener((v, event) -> handleSlideTouch(event));
        mSlideTrack.addView(mSlideThumb);
        slideWrap.addView(mSlideTrack);
        root.addView(slideWrap);

        // 信息面板
        mTvInfo = new TextView(this);
        mTvInfo.setText(initInfoText);
        mTvInfo.setTextSize(18);
        mTvInfo.setPadding(dp2px(20), dp2px(24), dp2px(20), dp2px(24));
        mTvInfo.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams infoLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            0,
            1.0f
        );
        mTvInfo.setLayoutParams(infoLp);
        root.addView(mTvInfo);

        // 底部按钮行
        LinearLayout bottomBtnRow = new LinearLayout(this);
        bottomBtnRow.setOrientation(LinearLayout.HORIZONTAL);
        bottomBtnRow.setGravity(Gravity.CENTER);
        bottomBtnRow.setPadding(0, dp2px(12), 0, 0);

        String[] btnTextZh = { "选项", "列表", "步数", "地图" };
        String[] btnTextEn = { "Option", "List", "Step", "Map" };
        final String[] btnCmd = {
            "sport_option",
            "sport_list",
            "sport_step",
            "sport_map",
        };
        for (int i = 0; i < 4; i++) {
            Button btn = new Button(this);
            btn.setText(isZh() ? btnTextZh[i] : btnTextEn[i]);
            btn.setTextColor(0xFFFFFFFF);
            btn.setBackgroundColor(0xFF4285F4);
            LinearLayout.LayoutParams btnLp = new LinearLayout.LayoutParams(
                0,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                1.0f
            );
            int margin = dp2px(4);
            btnLp.setMargins(margin, 0, margin, 0);
            btn.setLayoutParams(btnLp);

            final String cmd = btnCmd[i];
            btn.setOnClickListener(v -> {
                if (mIsRunning) {
                    if (
                        "sport_option".equals(cmd) || "sport_list".equals(cmd)
                    ) {
                        return;
                    }
                }

                MyActivity.PublicJavaCallCpp(cmd);
            });
            bottomBtnRow.addView(btn);
        }

        root.addView(bottomBtnRow);

        setContentView(root);

        applyRunningState(mIsRunning);
        mSlideTrack.post(() -> mSlideThumb.setX(0));

        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    MyActivity.PublicJavaCallCpp("sport_list_back");
                    finish();
                }
            }
        );
    }

    /**
- 统一入口：应用运动运行状态
- 包含：单选按钮锁定、信息面板底色文字锁定、持久化保存
- 外部也可以直接调用
*/
    public void applyRunningState(boolean running) {
        mIsRunning = running;
        // 持久化保存
        mPref.edit().putBoolean(KEY_IS_RUNNING, running).apply();

        boolean enableRadio = !running;
        mRbRide.setEnabled(enableRadio);
        mRbWalk.setEnabled(enableRadio);
        mRbRun.setEnabled(enableRadio);

        if (running) {
            // 运行中：强制固定红底白字，不受暗黑模式影响
            mTvInfo.setBackgroundColor(0xFF991010);
            mTvInfo.setTextColor(0xFFFFFFFF);
        } else {
            // 停止：黑底白字
            mTvInfo.setBackgroundColor(0xFF000000);
            mTvInfo.setTextColor(0xFFFFFFFF);
        }
    }

    @Override
    public void onConfigurationChanged(Configuration newConfig) {
        super.onConfigurationChanged(newConfig);
        mIsDark = ImmersiveUtil.applyRealImmersive(this);
        // 配置变更时再次强制刷一遍运行状态，防止主题样式覆盖
        applyRunningState(mIsRunning);
    }

    private boolean handleSlideTouch(MotionEvent event) {
        int trackWidth = mSlideTrack.getWidth();
        if (trackWidth <= 0) return true;

        float x = event.getX();
        switch (event.getAction()) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_MOVE:
                updateThumbPosition(x, trackWidth);
                break;
            case MotionEvent.ACTION_UP:
                float threshold = trackWidth * 0.75f;
                if (x >= threshold) {
                    boolean newRunning = !mIsRunning;
                    applyRunningState(newRunning);
                    if (newRunning) {
                        // 开始运动，带上选中类型
                        int type = getSelectedSportType();
                        MyActivity.PublicJavaCallCpp("sport_start|==|" + type);
                    } else {
                        MyActivity.PublicJavaCallCpp("sport_stop");
                    }
                }

                mSlideThumb.setX(0);
                break;
        }
        return true;
    }

    private void updateThumbPosition(float touchX, int trackWidth) {
        int left = (int) (touchX - mThumbWidth / 2.0f);
        left = Math.max(0, Math.min(left, trackWidth - mThumbWidth));
        mSlideThumb.setX(left);
    }

    public void setCurrentSpeed(double speed) {
        runOnUiThread(() -> {
            mTvSpeed.setText(String.format("%.1f", speed));
        });
    }

    public void setDirectionText(String text) {
        runOnUiThread(() -> {
            mTvDirectionLabel.setText(text);
        });
    }

    public void setInfoText(String text) {
        runOnUiThread(() -> {
            mTvInfo.setText(text);
        });
    }

    public int getSelectedSportType() {
        return mRadioGroupType.getCheckedRadioButtonId();
    }

    public boolean isVoiceEnabled() {
        return mCbVoice.isChecked();
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }

    /** 显示AI分析等待弹窗，带转圈ProgressBar */
    public void showAiLoadingDialog() {
        runOnUiThread(() -> {
            if (isFinishing()) return;
            if (mAiLoadingDialog != null && mAiLoadingDialog.isShowing()) {
                return;
            }
            // 调用MyActivity公共方法，拿到dialog实例保存到本页面成员
            mAiLoadingDialog = MyActivity.showAiLoadingDialog(this);
        });
    }

    /** 关闭AI等待弹窗 */
    public void dismissAiLoadingDialog() {
        runOnUiThread(() -> {
            MyActivity.dismissAiLoadingDialog(mAiLoadingDialog);
        });
    }

    /**
     * C++调用：AI分析结果弹窗，支持简易MD渲染，支持 # ~ #### 标题
     * @param mdList 数组，仅第0项存放Markdown原始文本
     */
    public void showAiMarkdownDialog(ArrayList<String> mdList) {
        // 先关闭本页面的loading弹窗
        dismissAiLoadingDialog();
        // 调用MyActivity公共静态方法，传入当前this作为上下文
        MyActivity.showAiMarkdownDialog(this, mdList);
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mInstance = null;
    }
}
