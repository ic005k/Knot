package com.x;

import android.app.AlertDialog;
import android.content.Intent;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;
import java.io.File;

public class AboutActivity extends AppCompatActivity {

    public static AboutActivity mInstance = null;
    public static final String EXTRA_ABOUT_TEXT = "about_text";

    private boolean mIsDark;
    private String mAboutText;
    private ImageView mQrImageView;
    private Button mBtnDownloadLatest;

    private AlertDialog mProgressDialog;
    private ProgressBar mPb;
    private TextView mPbText;
    private TextView mStatusLabel;

    private androidx.appcompat.app.AlertDialog mAiLoadingDialog;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        Intent intent = getIntent();
        mAboutText = intent.getStringExtra(EXTRA_ABOUT_TEXT);
        if (mAboutText == null) mAboutText = "";

        mIsDark = ImmersiveUtil.applyRealImmersive(this);

        int bgRoot, textColor, btnBg, btnTextColor;
        if (mIsDark) {
            bgRoot = 0xFF1A1A1A;
            textColor = 0xFFEAEAEA;
            btnBg = 0xFF4285F4;
            btnTextColor = Color.WHITE;
        } else {
            bgRoot = 0xFFF5F5F5;
            textColor = 0xFF111111;
            btnBg = 0xFF4285F4;
            btnTextColor = Color.WHITE;
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER_HORIZONTAL);
        int padding = dp2px(16);
        root.setPadding(padding, padding, padding, padding);
        root.setBackgroundColor(bgRoot);

        // ========== 滚动容器 ==========
        ScrollView scrollView = new ScrollView(this);
        scrollView.setLayoutParams(
            new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        );
        scrollView.addView(root);
        // ===================================

        // 二维码区域
        mQrImageView = new ImageView(this);
        int qrSize = dp2px(240);
        LinearLayout.LayoutParams qrLp = new LinearLayout.LayoutParams(
            qrSize,
            qrSize
        );
        qrLp.setMargins(0, 0, 0, dp2px(24));
        mQrImageView.setLayoutParams(qrLp);
        // TODO: 后续确定文件路径后在这里加载二维码
        String apkpng = "/storage/emulated/0/.Knot/apk.png";
        File qrFile = new File(apkpng);
        if (qrFile.exists()) {
            Bitmap bmp = BitmapFactory.decodeFile(apkpng);
            mQrImageView.setImageBitmap(bmp);
        } else {
            // 文件不存在，留空或者放占位
        }

        root.addView(mQrImageView);

        // 版本信息文本
        TextView infoText = new TextView(this);
        infoText.setText(mAboutText);
        infoText.setTextSize(17);
        infoText.setTextColor(textColor);
        infoText.setGravity(Gravity.CENTER);
        infoText.setLineSpacing(dp2px(4), 1.0f);
        infoText.setPadding(dp2px(8), dp2px(8), dp2px(8), dp2px(8));

        LinearLayout.LayoutParams textLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        textLp.setMargins(0, 0, 0, dp2px(32));
        infoText.setLayoutParams(textLp);
        root.addView(infoText);

        // -------- 状态标签，报告问题按钮上方、水平居中 --------
        mStatusLabel = new TextView(this);
        mStatusLabel.setText("");
        mStatusLabel.setTextColor(textColor);
        mStatusLabel.setTextSize(15);
        mStatusLabel.setGravity(Gravity.CENTER);
        LinearLayout.LayoutParams labelLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        labelLp.setMargins(0, 0, 0, dp2px(12));
        mStatusLabel.setLayoutParams(labelLp);
        root.addView(mStatusLabel);

        // 按钮列表
        String[] btnTextsZh = {
            "拷贝下载链接",
            "报告问题",
            "下载最新版",
            "检查更新",
            "查看日志",
            "返回",
        };
        String[] btnTextsEn = {
            "Copy Download Link",
            "Report Issue",
            "Download Latest",
            "Check Update",
            "View Log",
            "Back",
        };
        String[] cmdTags = {
            "about_copy_link",
            "about_report",
            "about_download_latest",
            "about_check_update",
            "about_view_log",
            "about_back",
        };

        for (int i = 0; i < btnTextsZh.length; i++) {
            Button btn = new Button(this);
            String label = isZh() ? btnTextsZh[i] : btnTextsEn[i];
            btn.setText(label);
            btn.setBackgroundColor(btnBg);
            btn.setTextColor(btnTextColor);

            LinearLayout.LayoutParams btnLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT
            );
            int btnMargin = dp2px(8);
            btnLp.setMargins(0, 0, 0, btnMargin);
            btn.setLayoutParams(btnLp);

            final String cmd = cmdTags[i];
            if ("about_copy_link".equals(cmd)) {
                btn.setVisibility(View.GONE);
            }
            if ("about_download_latest".equals(cmd)) {
                mBtnDownloadLatest = btn;
                btn.setEnabled(false); // 窗口打开默认屏蔽
            }

            btn.setOnClickListener(v -> {
                if ("about_check_update".equals(cmd)) {
                    showAiLoadingDialog();
                }

                MyActivity.PublicJavaCallCpp(cmd);

                if ("about_back".equals(cmd)) {
                    finish();
                }
            });
            root.addView(btn);
        }

        setContentView(scrollView);

        // 模态下载进度弹窗，不可取消、背景不可操作
        LinearLayout ll = new LinearLayout(this);
        ll.setOrientation(LinearLayout.VERTICAL);
        ll.setPadding(dp2px(24), dp2px(16), dp2px(24), dp2px(16));

        mPbText = new TextView(this);
        mPbText.setTextColor(textColor);
        mPbText.setTextSize(15);
        mPbText.setPadding(0, 0, 0, dp2px(12));

        mPb = new ProgressBar(
            this,
            null,
            android.R.attr.progressBarStyleHorizontal
        );
        mPb.setMax(100);
        LinearLayout.LayoutParams pblp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            dp2px(16)
        );
        mPb.setLayoutParams(pblp);

        ll.addView(mPbText);
        ll.addView(mPb);

        AlertDialog.Builder builder = new AlertDialog.Builder(this);
        builder.setView(ll);
        builder.setCancelable(false);
        mProgressDialog = builder.create();

        // 返回键回调
        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    MyActivity.PublicJavaCallCpp("about_back");
                    finish();
                }
            }
        );
    }

    public ImageView getQrImageView() {
        return mQrImageView;
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void showMessage(String msg) {
        runOnUiThread(() -> {
            dismissAiLoadingDialog();

            boolean dark = ImmersiveUtil.applyRealImmersive(this);
            int textColor = dark ? Color.WHITE : Color.BLACK;
            new android.app.AlertDialog.Builder(this)
                .setMessage(msg)
                .setPositiveButton(isZh() ? "确定" : "OK", (d, w) -> {})
                .show();
            // 启用下载最新版按钮
            if (mBtnDownloadLatest != null) {
                mBtnDownloadLatest.setEnabled(true);
            }
        });
    }

    // 显示模态进度弹窗
    public void showDownloadProgressDialog() {
        runOnUiThread(() -> {
            if (!isFinishing() && !mProgressDialog.isShowing()) {
                mProgressDialog.show();
            }
        });
    }

    // 关闭进度弹窗
    public void hideDownloadProgressDialog() {
        runOnUiThread(() -> {
            if (mProgressDialog.isShowing()) {
                mProgressDialog.dismiss();
            }
        });
    }

    // 更新进度：0~100 + 描述文字
    public void updateDownloadProgressDialog(int percent, String text) {
        runOnUiThread(() -> {
            mPb.setProgress(percent);
            mPbText.setText(text);
        });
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

    // 外部调用：更新状态标签文本
    public void setStatusLabelText(String text) {
        runOnUiThread(() -> {
            if (mStatusLabel != null) {
                mStatusLabel.setText(text == null ? "" : text);
            }
        });
    }

    // 外部调用：判断窗口是否有效（未销毁）
    public boolean isWindowValid() {
        return mInstance == this && !isFinishing() && !isDestroyed();
    }

    /**
     * 确认弹窗：取消 / 下载
     * @param msg 提示文本
     */
    private void showDownloadConfirmDialog(String msg) {
        runOnUiThread(() -> {
            dismissAiLoadingDialog();

            if (isFinishing()) return;
            String downloadTxt = isZh() ? "下载" : "Download";
            String cancelTxt = isZh() ? "取消" : "Cancel";

            new android.app.AlertDialog.Builder(this)
                .setMessage(msg)
                .setPositiveButton(downloadTxt, (dialog, which) -> {
                    MyActivity.PublicJavaCallCpp("about_download_latest");
                })
                .setNegativeButton(cancelTxt, (dialog, which) -> {})
                .show();
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        if (mProgressDialog != null && mProgressDialog.isShowing()) {
            mProgressDialog.dismiss();
        }
        mInstance = null;
    }
}
