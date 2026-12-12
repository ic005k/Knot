package com.x;

import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;
import java.util.ArrayList;

public class CloudBackupActivity extends AppCompatActivity {

    public static CloudBackupActivity mInstance = null;
    public static final String EXTRA_INIT_LIST = "init_list";

    private boolean mIsDark;

    private CheckBox mCbEncryptEnable;
    private EditText mEtEncryptPwd;
    private EditText mEtEncryptVerify;
    private boolean mPwdVisible = false;
    private boolean mVerifyVisible = false;

    private EditText mEtWebdavUrl;
    private EditText mEtWebdavUser;
    private EditText mEtWebdavPwd;
    private CheckBox mCbAutoSync;

    private ProgressBar mProgressBar;
    private TextView mProgressText;
    private androidx.appcompat.app.AlertDialog mAiLoadingDialog;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;

        ArrayList<String> initList = null;
        Intent intent = getIntent();
        if (intent != null) {
            initList = intent.getStringArrayListExtra(EXTRA_INIT_LIST);
        }

        mIsDark = ImmersiveUtil.applyRealImmersive(this);

        int bgRoot, textColor, btnBg, btnTextColor, editBg, editTextColor;
        if (mIsDark) {
            bgRoot = 0xFF1A1A1A;
            textColor = 0xFFEAEAEA;
            btnBg = 0xFF4285F4;
            btnTextColor = Color.WHITE;
            editBg = 0xFF2C2C2C;
            editTextColor = 0xFFEEEEEE;
        } else {
            bgRoot = 0xFFF5F5F5;
            textColor = 0xFF111111;
            btnBg = 0xFF4285F4;
            btnTextColor = Color.WHITE;
            editBg = Color.WHITE;
            editTextColor = Color.BLACK;
        }

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(bgRoot);
        root.setLayoutParams(
            new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        );

        LinearLayout scrollWrap = new LinearLayout(this);
        scrollWrap.setOrientation(LinearLayout.VERTICAL);
        LinearLayout.LayoutParams scrollLp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            0
        );
        scrollLp.weight = 1;
        ScrollView scrollView = new ScrollView(this);
        scrollView.setLayoutParams(scrollLp);
        scrollView.addView(scrollWrap);

        int padding = dp2px(16);
        scrollWrap.setPadding(padding, padding, padding, padding);

        // 数据加密 AES256
        TextView titleEncrypt = new TextView(this);
        titleEncrypt.setText(
            isZh() ? "数据加密（AES256）" : "Data Encryption (AES256)"
        );
        titleEncrypt.setTextSize(18);
        titleEncrypt.setTextColor(textColor);
        titleEncrypt.setPadding(0, 0, 0, dp2px(12));
        scrollWrap.addView(titleEncrypt);

        LinearLayout rowEncEnable = new LinearLayout(this);
        rowEncEnable.setOrientation(LinearLayout.HORIZONTAL);
        rowEncEnable.setGravity(Gravity.CENTER_VERTICAL);
        TextView labelEnc = new TextView(this);
        labelEnc.setText(isZh() ? "启用" : "Enable");
        labelEnc.setTextColor(textColor);
        mCbEncryptEnable = new CheckBox(this);
        mCbEncryptEnable.setOnCheckedChangeListener((buttonView, isChecked) -> {
            if (!isChecked) {
                return;
            }
            String p1 = mEtEncryptPwd.getText().toString().trim();
            String p2 = mEtEncryptVerify.getText().toString().trim();
            if (!p1.equals(p2)) {
                mCbEncryptEnable.setChecked(false);
                new AlertDialog.Builder(this)
                    .setMessage(
                        isZh() ? "两次输入密码不一致" : "Passwords do not match"
                    )
                    .setPositiveButton("OK", null)
                    .show();
                return;
            }
        });
        rowEncEnable.addView(labelEnc);
        rowEncEnable.addView(mCbEncryptEnable);
        scrollWrap.addView(rowEncEnable);

        scrollWrap.addView(makeLabel(isZh() ? "密码" : "Password", textColor));
        LinearLayout rowPwd = new LinearLayout(this);
        rowPwd.setOrientation(LinearLayout.HORIZONTAL);
        rowPwd.setGravity(Gravity.CENTER_VERTICAL);
        mEtEncryptPwd = makeEdit(editBg, editTextColor, true);
        Button btnEyePwd = makeBtnSmall("..", btnBg, btnTextColor);
        btnEyePwd.setOnClickListener(v -> {
            mPwdVisible = !mPwdVisible;
            setPasswordVisibility(mEtEncryptPwd, mPwdVisible);
        });
        rowPwd.addView(mEtEncryptPwd);
        rowPwd.addView(makeSpacer(8));
        rowPwd.addView(btnEyePwd);
        scrollWrap.addView(rowPwd);

        scrollWrap.addView(makeLabel(isZh() ? "验证" : "Verify", textColor));
        LinearLayout rowVerify = new LinearLayout(this);
        rowVerify.setOrientation(LinearLayout.HORIZONTAL);
        rowVerify.setGravity(Gravity.CENTER_VERTICAL);
        mEtEncryptVerify = makeEdit(editBg, editTextColor, true);
        Button btnEyeVerify = makeBtnSmall("..", btnBg, btnTextColor);
        btnEyeVerify.setOnClickListener(v -> {
            mVerifyVisible = !mVerifyVisible;
            setPasswordVisibility(mEtEncryptVerify, mVerifyVisible);
        });
        rowVerify.addView(mEtEncryptVerify);
        rowVerify.addView(makeSpacer(8));
        rowVerify.addView(btnEyeVerify);
        scrollWrap.addView(rowVerify);

        addSpace(scrollWrap, 24);

        // WebDAV 标题
        TextView titleDav = new TextView(this);
        titleDav.setText("WebDAV");
        titleDav.setTextSize(18);
        titleDav.setTextColor(textColor);
        titleDav.setPadding(0, 0, 0, dp2px(12));
        scrollWrap.addView(titleDav);

        // WebDAV 选择 + 测试 按钮行
        LinearLayout rowDavBtn = new LinearLayout(this);
        rowDavBtn.setOrientation(LinearLayout.HORIZONTAL);
        rowDavBtn.setGravity(Gravity.CENTER_VERTICAL);
        Button btnSelectDav = makeBtnSmall(
            isZh() ? "WebDAV选择" : "Select",
            btnBg,
            btnTextColor
        );
        Button btnTest = makeBtnSmall(
            isZh() ? "测试" : "Test",
            btnBg,
            btnTextColor
        );

        btnSelectDav.setOnClickListener(v -> {
            MyActivity.PublicJavaCallCpp("webdav_select");
        });
        btnTest.setOnClickListener(v -> {
            showAiLoadingDialog();
            ArrayList<String> saveData = collectToList();
            String dataStr = String.join("|==|", saveData);
            MyActivity.PublicJavaCallCpp("webdav_test|==|" + dataStr);
        });

        rowDavBtn.addView(btnSelectDav);
        rowDavBtn.addView(makeSpacer(8));
        rowDavBtn.addView(btnTest);
        scrollWrap.addView(rowDavBtn);

        // WebDAV 网址输入框
        scrollWrap.addView(
            makeLabel(isZh() ? "WebDAV网址" : "WebDAV URL", textColor)
        );
        mEtWebdavUrl = makeEdit(editBg, editTextColor, false);
        scrollWrap.addView(mEtWebdavUrl);

        scrollWrap.addView(
            makeLabel(isZh() ? "用户名" : "Username", textColor)
        );
        mEtWebdavUser = makeEdit(editBg, editTextColor, false);
        scrollWrap.addView(mEtWebdavUser);

        scrollWrap.addView(makeLabel(isZh() ? "密码" : "Password", textColor));
        mEtWebdavPwd = makeEdit(editBg, editTextColor, true);
        scrollWrap.addView(mEtWebdavPwd);

        LinearLayout rowAutoSync = new LinearLayout(this);
        rowAutoSync.setOrientation(LinearLayout.HORIZONTAL);
        rowAutoSync.setGravity(Gravity.CENTER_VERTICAL);
        TextView labelSync = new TextView(this);
        labelSync.setText(isZh() ? "自动同步" : "Auto Sync");
        labelSync.setTextColor(textColor);
        mCbAutoSync = new CheckBox(this);
        rowAutoSync.addView(labelSync);
        rowAutoSync.addView(mCbAutoSync);
        scrollWrap.addView(rowAutoSync);

        TextView tipSync = new TextView(this);
        tipSync.setText(
            isZh()
                ? "提示：当打开或关闭待办和笔记时，数据将自动同步。"
                : "Tip: Auto sync when opening or closing todos & notes."
        );
        tipSync.setTextSize(13);
        tipSync.setTextColor(textColor);
        tipSync.setAlpha(0.7f);
        scrollWrap.addView(tipSync);

        // 底部固定栏
        LinearLayout bottomBar = new LinearLayout(this);
        bottomBar.setOrientation(LinearLayout.VERTICAL);
        bottomBar.setPadding(padding, dp2px(8), padding, dp2px(16));
        bottomBar.setBackgroundColor(bgRoot);

        LinearLayout progressRow = new LinearLayout(this);
        progressRow.setOrientation(LinearLayout.HORIZONTAL);
        progressRow.setGravity(Gravity.CENTER_VERTICAL);
        mProgressBar = new ProgressBar(
            this,
            null,
            android.R.attr.progressBarStyleHorizontal
        );
        mProgressBar.setMax(100);
        LinearLayout.LayoutParams pbLp = new LinearLayout.LayoutParams(
            0,
            dp2px(16)
        );
        pbLp.weight = 1;
        mProgressBar.setLayoutParams(pbLp);
        mProgressText = new TextView(this);
        mProgressText.setText("0%");
        mProgressText.setTextColor(textColor);
        mProgressText.setPadding(dp2px(8), 0, 0, 0);
        progressRow.addView(mProgressBar);
        progressRow.addView(mProgressText);
        bottomBar.addView(progressRow);

        addSpace(bottomBar, 12);

        LinearLayout btnRow1 = new LinearLayout(this);
        btnRow1.setOrientation(LinearLayout.HORIZONTAL);
        btnRow1.setWeightSum(2);
        Button btnBackup = makeBtnBottom(
            isZh() ? "备份" : "Backup",
            btnBg,
            btnTextColor
        );
        Button btnRestore = makeBtnBottom(
            isZh() ? "恢复" : "Restore",
            btnBg,
            btnTextColor
        );
        btnBackup.setLayoutParams(
            new LinearLayout.LayoutParams(
                0,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                1
            )
        );
        btnRestore.setLayoutParams(
            new LinearLayout.LayoutParams(
                0,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                1
            )
        );
        btnRow1.addView(btnBackup);
        btnRow1.addView(makeSpacer(8));
        btnRow1.addView(btnRestore);
        bottomBar.addView(btnRow1);

        addSpace(bottomBar, 8);

        btnBackup.setOnClickListener(v -> {
            showAiLoadingDialog();
            MyActivity.PublicJavaCallCpp("cloud_backup");
        });

        btnRestore.setOnClickListener(v -> {
            MyActivity.PublicJavaCallCpp("cloud_restore");
        });

        root.addView(scrollView);
        root.addView(bottomBar);
        setContentView(root);

        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    ArrayList<String> saveData = collectToList();
                    String dataStr = String.join("|==|", saveData);
                    MyActivity.PublicJavaCallCpp(
                        "cloud_close_save|==|" + dataStr
                    );
                    finish();
                }
            }
        );

        if (initList != null) {
            fillFromList(initList);
        }
    }

    private void setPasswordVisibility(EditText et, boolean visible) {
        int sel = et.getSelectionStart();
        if (visible) {
            et.setInputType(
                InputType.TYPE_CLASS_TEXT |
                    InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD
            );
        } else {
            et.setInputType(
                InputType.TYPE_CLASS_TEXT |
                    InputType.TYPE_TEXT_VARIATION_PASSWORD
            );
        }
        et.setSelection(Math.min(sel, et.getText().length()));
    }

    public void fillFromList(ArrayList<String> list) {
        if (list.size() > 0) mCbEncryptEnable.setChecked(
            "1".equals(list.get(0))
        );
        if (list.size() > 1) mEtEncryptPwd.setText(list.get(1));
        if (list.size() > 2) mEtEncryptVerify.setText(list.get(2));
        if (list.size() > 3) mEtWebdavUrl.setText(list.get(3));
        if (list.size() > 4) mEtWebdavUser.setText(list.get(4));
        if (list.size() > 5) mEtWebdavPwd.setText(list.get(5));
        if (list.size() > 6) mCbAutoSync.setChecked("1".equals(list.get(6)));
    }

    public ArrayList<String> collectToList() {
        ArrayList<String> out = new ArrayList<>();
        out.add(mCbEncryptEnable.isChecked() ? "1" : "0");
        out.add(mEtEncryptPwd.getText().toString());
        out.add(mEtEncryptVerify.getText().toString());
        out.add(mEtWebdavUrl.getText().toString());
        out.add(mEtWebdavUser.getText().toString());
        out.add(mEtWebdavPwd.getText().toString());
        out.add(mCbAutoSync.isChecked() ? "1" : "0");
        return out;
    }

    // 给 C++ 回调用：选中历史条目后填入地址
    public void setWebdavUrlFromSelect(String url) {
        runOnUiThread(() -> mEtWebdavUrl.setText(url));
    }

    public void setProgressValue(int percent) {
        runOnUiThread(() -> {
            mProgressBar.setProgress(percent);
            mProgressText.setText(percent + "%");
        });
    }

    public void closeWindow() {
        runOnUiThread(this::finish);
    }

    private TextView makeLabel(String text, int color) {
        TextView tv = new TextView(this);
        tv.setText(text);
        tv.setTextColor(color);
        tv.setPadding(0, dp2px(8), 0, dp2px(4));
        return tv;
    }

    private EditText makeEdit(int bg, int textColor, boolean password) {
        EditText et = new EditText(this);
        et.setBackgroundColor(bg);
        et.setTextColor(textColor);
        if (password) {
            et.setInputType(
                InputType.TYPE_CLASS_TEXT |
                    InputType.TYPE_TEXT_VARIATION_PASSWORD
            );
        }
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, 0, 0, dp2px(8));
        et.setLayoutParams(lp);
        return et;
    }

    private Button makeBtnBottom(String text, int bg, int textColor) {
        Button btn = new Button(this);
        btn.setText(text);
        btn.setBackgroundColor(bg);
        btn.setTextColor(textColor);
        int padH = dp2px(12);
        int padV = dp2px(6);
        btn.setPadding(padH, padV, padH, padV);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, 0, 0, dp2px(4));
        btn.setLayoutParams(lp);
        return btn;
    }

    private Button makeBtnSmall(String text, int bg, int textColor) {
        Button btn = new Button(this);
        btn.setText(text);
        btn.setBackgroundColor(bg);
        btn.setTextColor(textColor);
        int pad = dp2px(6);
        btn.setPadding(pad, pad, pad, pad);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, 0, 0, dp2px(8));
        btn.setLayoutParams(lp);
        return btn;
    }

    private View makeSpacer(int dp) {
        View v = new View(this);
        v.setLayoutParams(new LinearLayout.LayoutParams(dp2px(dp), 0));
        return v;
    }

    private void addSpace(LinearLayout parent, int dp) {
        View v = new View(this);
        v.setLayoutParams(
            new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                dp2px(dp)
            )
        );
        parent.addView(v);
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
        });
    }

    public void showAiLoadingDialog() {
        runOnUiThread(() -> {
            if (isFinishing()) return;
            if (mAiLoadingDialog != null && mAiLoadingDialog.isShowing()) {
                return;
            }
            mAiLoadingDialog = MyActivity.showAiLoadingDialog(this);
        });
    }

    public void dismissAiLoadingDialog() {
        runOnUiThread(() -> {
            MyActivity.dismissAiLoadingDialog(mAiLoadingDialog);
        });
    }

    public void showConfirmDialog(ArrayList<String> arg) {
        runOnUiThread(() -> {
            dismissAiLoadingDialog();
            if (isFinishing() || arg == null || arg.size() < 2) {
                return;
            }
            String msg = arg.get(0);
            String cmd = arg.get(1);
            String okText = isZh() ? "确定" : "OK";
            String cancelText = isZh() ? "取消" : "Cancel";

            new AlertDialog.Builder(this)
                .setMessage(msg)
                .setPositiveButton(okText, (d, w) -> {
                    MyActivity.PublicJavaCallCpp(cmd);
                })
                .setNegativeButton(cancelText, null)
                .show();
        });
    }

    public void refreshWebdavUserPwd(ArrayList<String> arr) {
        runOnUiThread(() -> {
            if (arr == null || arr.size() < 3) return;
            mEtWebdavUrl.setText(arr.get(0));
            mEtWebdavUser.setText(arr.get(1));
            mEtWebdavPwd.setText(arr.get(2));
        });
    }

    /**
     * 供 C++ 调用：弹出 webdav 历史列表弹窗
     * @param list 历史地址列表
     */
    public void showWebdavList(ArrayList<String> list) {
        runOnUiThread(() -> {
            if (list == null || list.isEmpty()) return;

            String currentUrl = mEtWebdavUrl.getText().toString();
            int highlightBg;
            int textNormal;
            int textHighlight;
            if (mIsDark) {
                highlightBg = 0xFF506090; // 深色弹窗里更突出
                textNormal = 0xFFE0E0E0;
                textHighlight = 0xFFFFFFFF;
            } else {
                highlightBg = 0xFFE0E0E0;
                textNormal = 0xFF111111;
                textHighlight = 0xFF000000;
            }

            AlertDialog.Builder builder = new AlertDialog.Builder(this);
            ArrayAdapter<String> adapter = new ArrayAdapter<>(
                this,
                android.R.layout.simple_list_item_1,
                list
            ) {
                @Override
                public View getView(
                    int position,
                    View convertView,
                    ViewGroup parent
                ) {
                    View v = super.getView(position, convertView, parent);
                    TextView tv = (TextView) v;
                    if (list.get(position).equals(currentUrl)) {
                        tv.setBackgroundColor(highlightBg);
                        tv.setTextColor(textHighlight);
                    } else {
                        tv.setBackgroundColor(Color.TRANSPARENT);
                        tv.setTextColor(textNormal);
                    }
                    return v;
                }
            };

            builder.setAdapter(adapter, (dialog, which) -> {
                String itemText = list.get(which);
                String msg = "webdav_list_click|==|" + itemText;
                MyActivity.PublicJavaCallCpp(msg);
            });
            builder.show();
        });
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        mInstance = null;
    }
}
