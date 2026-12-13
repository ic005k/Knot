package com.x;

import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;
import java.util.ArrayList;
import java.util.List;

public class BackupListActivity extends AppCompatActivity {

    public static BackupListActivity mInstance = null;

    private androidx.appcompat.app.AlertDialog mAiLoadingDialog;

    public static final String EXTRA_FILES = "file_list";
    public static final String EXTRA_IS_DARK = "is_dark";

    private boolean mIsDark;
    private List<String> mFileList;
    private int mSelectedIndex = -1;

    private ListView mListView;
    private ArrayAdapter<String> mAdapter;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        Intent intent = getIntent();
        mIsDark = ImmersiveUtil.applyRealImmersive(this);
        ArrayList<String> raw = intent.getStringArrayListExtra(EXTRA_FILES);
        mFileList = raw == null ? new ArrayList<>() : raw;

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int padding = dp2px(12);
        root.setPadding(padding, padding, padding, padding);

        int bgRoot, textColor, itemBgNormal, itemBgSelected, btnBg, btnTextColor;
        if (mIsDark) {
            bgRoot = 0xFF212121;
            textColor = 0xFFE0E0E0;
            itemBgNormal = 0xFF2B2B2B;
            itemBgSelected = 0xFF3F51B5;
            btnBg = 0xFF304080;
            btnTextColor = Color.WHITE;
        } else {
            bgRoot = 0xFFF4F4F4;
            textColor = 0xFF000000;
            itemBgNormal = Color.WHITE;
            itemBgSelected = 0xFFB8DAF5;
            btnBg = 0xFF4285F4;
            btnTextColor = Color.WHITE;
        }
        root.setBackgroundColor(bgRoot);

        // 标题行
        LinearLayout topRow = new LinearLayout(this);
        topRow.setOrientation(LinearLayout.HORIZONTAL);
        topRow.setGravity(Gravity.CENTER_VERTICAL);

        TextView titleTv = new TextView(this);
        titleTv.setText(isZh() ? "备份文件列表" : "Backup File List");
        titleTv.setTextSize(18);
        titleTv.setTextColor(textColor);
        LinearLayout.LayoutParams titleLp = new LinearLayout.LayoutParams(
            0,
            ViewGroup.LayoutParams.WRAP_CONTENT,
            1.0f
        );
        titleTv.setLayoutParams(titleLp);

        Button btnBackup = new Button(this);
        btnBackup.setText(isZh() ? "备份" : "Backup");
        btnBackup.setBackgroundColor(btnBg);
        btnBackup.setTextColor(btnTextColor);
        btnBackup.setOnClickListener(v -> {
            showAiLoadingDialog();
            MyActivity.PublicJavaCallCpp("backup_create");
        });

        topRow.addView(titleTv);
        topRow.addView(btnBackup);
        root.addView(topRow);

        // 列表
        mListView = new ListView(this);
        LinearLayout.LayoutParams listLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            0,
            1.0f
        );
        listLp.setMargins(0, dp2px(8), 0, dp2px(8));
        mListView.setLayoutParams(listLp);
        mListView.setDividerHeight(dp2px(1));

        mAdapter = new ArrayAdapter<String>(this, 0, mFileList) {
            @Override
            public View getView(
                int position,
                View convertView,
                ViewGroup parent
            ) {
                TextView tv;
                if (convertView == null) {
                    tv = new TextView(getContext());
                    tv.setPadding(dp2px(10), dp2px(12), dp2px(10), dp2px(12));
                    tv.setTextSize(16);
                } else {
                    tv = (TextView) convertView;
                }
                String name = getItem(position);
                tv.setText(name);
                tv.setTextColor(textColor);
                if (position == mSelectedIndex) {
                    tv.setBackgroundColor(itemBgSelected);
                } else {
                    tv.setBackgroundColor(itemBgNormal);
                }
                return tv;
            }
        };
        mListView.setAdapter(mAdapter);
        mListView.setOnItemClickListener((parent, view, position, id) -> {
            mSelectedIndex = position;
            mAdapter.notifyDataSetChanged();
        });
        root.addView(mListView);

        // 底部按钮
        LinearLayout bottomRow = new LinearLayout(this);
        bottomRow.setOrientation(LinearLayout.HORIZONTAL);
        bottomRow.setGravity(Gravity.CENTER);

        Button btnFromFile = new Button(this);
        btnFromFile.setText(isZh() ? "从文件恢复" : "Restore from File");
        btnFromFile.setBackgroundColor(btnBg);
        btnFromFile.setTextColor(btnTextColor);
        btnFromFile.setOnClickListener(v -> {
            MyActivity.PublicJavaCallCpp("backup_restore_external");
        });
        btnFromFile.setVisibility(View.GONE);

        // 分享按钮
        Button btnShare = new Button(this);
        btnShare.setText(isZh() ? "分享" : "Share");
        btnShare.setBackgroundColor(btnBg);
        btnShare.setTextColor(btnTextColor);
        btnShare.setOnClickListener(v -> {
            if (mSelectedIndex < 0 || mSelectedIndex >= mFileList.size()) {
                return;
            }
            String fileName = mFileList.get(mSelectedIndex);
            MyActivity.PublicJavaCallCpp("backup_share|==|" + fileName);
        });

        Button btnRestore = new Button(this);
        btnRestore.setText(isZh() ? "恢复" : "Restore");
        btnRestore.setBackgroundColor(btnBg);
        btnRestore.setTextColor(btnTextColor);
        btnRestore.setOnClickListener(v -> {
            if (mSelectedIndex < 0 || mSelectedIndex >= mFileList.size()) {
                return;
            }
            String fileName = mFileList.get(mSelectedIndex);
            String confirmMsg = isZh()
                ? "确定要恢复此备份吗？"
                : "Are you sure to restore this backup?";
            new androidx.appcompat.app.AlertDialog.Builder(this)
                .setMessage(confirmMsg + "\n\n" + fileName)
                .setPositiveButton(isZh() ? "是" : "Yes", (dialog, which) -> {
                    showAiLoadingDialog();
                    MyActivity.PublicJavaCallCpp(
                        "backup_restore|==|" + fileName
                    );
                })
                .setNegativeButton(isZh() ? "否" : "No", null)
                .show();
        });

        LinearLayout.LayoutParams btnLp = new LinearLayout.LayoutParams(
            0,
            ViewGroup.LayoutParams.WRAP_CONTENT,
            1.0f
        );
        int margin = dp2px(6);
        btnLp.setMargins(margin, 0, margin, 0);
        btnFromFile.setLayoutParams(btnLp);
        btnShare.setLayoutParams(btnLp);
        btnRestore.setLayoutParams(btnLp);

        bottomRow.addView(btnFromFile);
        bottomRow.addView(btnShare);
        bottomRow.addView(btnRestore);
        root.addView(bottomRow);

        setContentView(root);

        // AndroidX 标准返回分发，手势返回也能稳定捕获
        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    MyActivity.PublicJavaCallCpp("backup_list_back");
                    finish();
                }
            }
        );
    }

    /**
     * 外部刷新列表，入参和打开窗口一致
     */
    public void refreshList(ArrayList<String> newList) {
        BackupListActivity act = mInstance;
        if (act == null || act.isFinishing()) {
            return;
        }
        act.runOnUiThread(() -> {
            act.mFileList.clear();
            if (newList != null) {
                act.mFileList.addAll(newList);
            }
            act.mSelectedIndex = -1;
            act.mAdapter.notifyDataSetChanged();
        });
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
            mAiLoadingDialog = MyActivity.showAiLoadingDialog(this);
        });
    }

    /** 关闭AI等待弹窗 */
    public void dismissAiLoadingDialog() {
        runOnUiThread(() -> {
            MyActivity.dismissAiLoadingDialog(mAiLoadingDialog);
        });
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
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mInstance = null;
    }
}
