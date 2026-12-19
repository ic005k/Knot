package com.x;

import android.content.Intent;
import android.graphics.Color;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.ArrayAdapter;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.ScrollView;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;
import java.util.ArrayList;

public class PreferenceActivity extends AppCompatActivity {

    private androidx.appcompat.app.AlertDialog mAiLoadingDialog;

    public static PreferenceActivity mInstance = null;
    public static final String EXTRA_INIT_LIST = "init_list";

    private boolean mIsDark;
    private EditText editConcurrency;
    private EditText editApiUrl;
    private EditText editApiKey;
    private EditText editModelId;
    private TextView mTvLocalModelTitle;
    private TextView mTvModelStatus;
    private Button btnLocalModelItem;
    private int contentMargin;
    private int selectedBgDark = 0xFF335577;
    private int selectedBgLight = 0xFFCCE8FF;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        mInstance = this;
        mIsDark = ImmersiveUtil.applyRealImmersive(this);

        int bgColor = mIsDark ? 0xFF1A1A1A : 0xFFF5F5F5;
        int textColor = mIsDark ? 0xFFEAEAEA : 0xFF111111;
        int hintColor = mIsDark ? 0xFFAAAAAA : 0xFF666666;
        contentMargin = dp2px(16);

        getOnBackPressedDispatcher().addCallback(
            this,
            new OnBackPressedCallback(true) {
                @Override
                public void handleOnBackPressed() {
                    ArrayList<String> values = collectValues();
                    MyActivity.PublicJavaCallCpp(
                        "pref_back_save|==|" + String.join("|==|", values)
                    );
                    closeWindow();
                }
            }
        );

        ScrollView scrollRoot = new ScrollView(this);
        scrollRoot.setBackgroundColor(bgColor);

        LinearLayout rootLayout = new LinearLayout(this);
        rootLayout.setOrientation(LinearLayout.VERTICAL);
        rootLayout.setPadding(
            contentMargin,
            contentMargin,
            contentMargin,
            contentMargin
        );

        // 通用分区
        TextView titleGeneral = createTitle(
            isZh() ? "通用" : "General",
            textColor
        );
        rootLayout.addView(titleGeneral);

        TextView labelConcurrency = createLabel(
            isZh() ? "网络并发数" : "Concurrency",
            textColor
        );
        editConcurrency = createEditText("", hintColor, textColor);
        bindConcurrencyLimit(editConcurrency);
        rootLayout.addView(labelConcurrency);
        rootLayout.addView(editConcurrency);
        rootLayout.addView(createDivider());

        // AI 分区
        TextView titleAi = createTitle("AI", textColor);
        rootLayout.addView(titleAi);

        TextView labelApiUrl = createLabel(
            isZh() ? "接入地址" : "API Endpoint",
            textColor
        );
        editApiUrl = createEditText("", hintColor, textColor);
        rootLayout.addView(labelApiUrl);
        rootLayout.addView(editApiUrl);

        TextView labelApiKey = createLabel("API Key", textColor);
        editApiKey = createEditText("", hintColor, textColor);
        rootLayout.addView(labelApiKey);
        rootLayout.addView(editApiKey);

        TextView labelModelId = createLabel(
            isZh() ? "模型接入点ID" : "Model ID",
            textColor
        );
        editModelId = createEditText("", hintColor, textColor);
        rootLayout.addView(labelModelId);
        rootLayout.addView(editModelId);

        LinearLayout rowBtnModel = new LinearLayout(this);
        rowBtnModel.setOrientation(LinearLayout.HORIZONTAL);
        rowBtnModel.setGravity(Gravity.CENTER);
        Button btnSelectModel = createButton(isZh() ? "选取" : "Select");
        btnSelectModel.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_select_model")
        );
        Button btnDeleteModel = createButton(isZh() ? "删除" : "Delete");
        btnDeleteModel.setOnClickListener(v -> confirmDeleteApiConfig());

        Button btnTestApi = createButton(isZh() ? "测试" : "Test");
        btnTestApi.setOnClickListener(v -> {
            showAiLoadingDialog();
            ArrayList<String> values = collectValues();
            MyActivity.PublicJavaCallCpp("pref_test_api|==|" + String.join("|==|", values));
        });

        rowBtnModel.addView(btnSelectModel);
        rowBtnModel.addView(btnDeleteModel);
        rowBtnModel.addView(btnTestApi);
        rootLayout.addView(rowBtnModel);
        rootLayout.addView(createDivider());

        // 本地模型标题 + 下载按钮同一行
        LinearLayout rowLocalHeader = new LinearLayout(this);
        rowLocalHeader.setOrientation(LinearLayout.HORIZONTAL);
        rowLocalHeader.setGravity(Gravity.CENTER_VERTICAL);
        mTvLocalModelTitle = createLabel("", textColor);
        LinearLayout.LayoutParams titleLp = new LinearLayout.LayoutParams(
            0,
            ViewGroup.LayoutParams.WRAP_CONTENT,
            1
        );
        mTvLocalModelTitle.setLayoutParams(titleLp);
        Button btnDownloadModel = createButton(isZh() ? "下载" : "Download");
        btnDownloadModel.setOnClickListener(v -> {
            showAiLoadingDialog();
            MyActivity.PublicJavaCallCpp("pref_download_model");
        });

        rowLocalHeader.addView(mTvLocalModelTitle);
        rowLocalHeader.addView(btnDownloadModel);
        rootLayout.addView(rowLocalHeader);

        // 模型名称按钮 ，用来展示当前选中模型
        btnLocalModelItem = createButton("");
        btnLocalModelItem.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_local_model_click")
        );
        rootLayout.addView(btnLocalModelItem);

        // 模型状态文本
        mTvModelStatus = createLabel("", textColor);
        rootLayout.addView(mTvModelStatus);

        scrollRoot.addView(rootLayout);
        setContentView(scrollRoot);

        Intent intent = getIntent();
        if (intent != null) {
            ArrayList<String> initList = intent.getStringArrayListExtra(
                EXTRA_INIT_LIST
            );
            if (initList != null && initList.size() >= 4) {
                editConcurrency.setText(initList.get(0));
                editApiUrl.setText(initList.get(1));
                editApiKey.setText(initList.get(2));
                editModelId.setText(initList.get(3));
                setModelStatusText(initList.get(4));
                setCurrentModelName(initList.get(5));
            }
        }
        setLocalModelHeader("(~\\.Knot\\model)");
    }

    // 弹窗通用：弹出单选列表，选中后回调 C++
    private void showListDialog(
        ArrayList<String> list,
        String currentItem,
        String cmdPrefix
    ) {
        runOnUiThread(() -> {
            if (list == null || list.isEmpty()) return;
            // 用长度为 1 的数组包装，规避 effectively final 限制
            final int[] selectedWrap = new int[] { -1 };
            for (int i = 0; i < list.size(); i++) {
                if (list.get(i).equals(currentItem)) {
                    selectedWrap[0] = i;
                    break;
                }
            }
            int textColor = mIsDark ? 0xFFEAEAEA : 0xFF111111;
            int bgSel = mIsDark ? selectedBgDark : selectedBgLight;
            int bgNormal = mIsDark ? 0xFF222222 : 0xFFFFFFFF;

            ListView listView = new ListView(this);
            ArrayAdapter<String> adapter = new ArrayAdapter<String>(
                this,
                0,
                list
            ) {
                @Override
                public View getView(
                    int position,
                    View convertView,
                    ViewGroup parent
                ) {
                    TextView tv = new TextView(getContext());
                    tv.setText(list.get(position));
                    tv.setTextColor(textColor);
                    tv.setPadding(dp2px(12), dp2px(10), dp2px(12), dp2px(10));
                    tv.setBackgroundColor(
                        position == selectedWrap[0] ? bgSel : bgNormal
                    );
                    return tv;
                }
            };
            listView.setAdapter(adapter);
            AlertDialog.Builder builder = new AlertDialog.Builder(this);
            builder.setView(listView);
            AlertDialog dialog = builder.create();

            listView.setOnItemClickListener((parent, view, pos, id) -> {
                MyActivity.PublicJavaCallCpp(cmdPrefix + "|==|" + pos);
                dialog.dismiss();
            });
            dialog.show();
        });
    }

    public void showApiList(ArrayList<String> list, String currentItem) {
        showListDialog(list, currentItem, "pref_api_item_click");
    }

    public void showLocalModelList(ArrayList<String> list, String currentItem) {
        showListDialog(list, currentItem, "pref_local_item_click");
    }

    public void setCurrentModelName(String name) {
        runOnUiThread(() -> btnLocalModelItem.setText(name));
    }

    public void setLocalModelHeader(String path) {
        runOnUiThread(() -> {
            String text;
            if (isZh()) {
                text = "本地模型列表\n" + path;
            } else {
                text = "Local Models\n" + path;
            }
            mTvLocalModelTitle.setText(text);
        });
    }

    public void setModelStatusText(String txt) {
        runOnUiThread(() -> mTvModelStatus.setText(txt));
    }

    private ArrayList<String> collectValues() {
        ArrayList<String> out = new ArrayList<>();

        String concurrencyText = editConcurrency.getText().toString();
        int concurrency = 1;
        try {
            concurrency = Integer.parseInt(concurrencyText);
        } catch (NumberFormatException ignored) {}
        if (concurrency < 1) concurrency = 1;
        if (concurrency > 50) concurrency = 50;
        out.add(String.valueOf(concurrency));

        out.add(editApiUrl.getText().toString());
        out.add(editApiKey.getText().toString());
        out.add(editModelId.getText().toString());

        out.add(btnLocalModelItem.getText().toString());
        return out;
    }

    public void closeWindow() {
        runOnUiThread(() -> {
            if (!isFinishing()) finish();
        });
    }

    /**
     * 供 C++ 调用：刷新接入配置
     * @param arr 列表 [apiUrl, apiKey, modelId]
     */
    public void refreshAccessConfig(ArrayList<String> arr) {
        if (mInstance == null || arr == null || arr.size() < 3) {
            return;
        }
        mInstance.runOnUiThread(() -> {
            mInstance.editApiUrl.setText(arr.get(0));
            mInstance.editApiKey.setText(arr.get(1));
            mInstance.editModelId.setText(arr.get(2));
        });
    }

    private void confirmDeleteApiConfig() {
        runOnUiThread(() -> {
            new AlertDialog.Builder(this)
                .setMessage(
                    isZh()
                        ? "是否删除当前AI API配置？"
                        : "Delete current AI API config?"
                )
                .setPositiveButton(isZh() ? "确认" : "OK", (d, w) -> {
                    MyActivity.PublicJavaCallCpp("pref_delete_model");
                })
                .setNegativeButton(isZh() ? "取消" : "Cancel", null)
                .show();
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
        if (mInstance == this) mInstance = null;
    }

    private TextView createTitle(String text, int textColor) {
        TextView tv = new TextView(this);
        tv.setText(text);
        tv.setTextSize(20);
        tv.setTextColor(textColor);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, dp2px(12), 0, dp2px(6));
        tv.setLayoutParams(lp);
        return tv;
    }

    private TextView createLabel(String text, int textColor) {
        TextView tv = new TextView(this);
        tv.setText(text);
        tv.setTextSize(16);
        tv.setTextColor(textColor);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, dp2px(8), 0, dp2px(4));
        tv.setLayoutParams(lp);
        return tv;
    }

    private EditText createEditText(
        String defText,
        int hintColor,
        int textColor
    ) {
        EditText et = new EditText(this);
        et.setText(defText);
        et.setTextColor(textColor);
        et.setHintTextColor(hintColor);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(0, 0, 0, dp2px(8));
        et.setLayoutParams(lp);
        return et;
    }

    private Button createButton(String text) {
        Button btn = new Button(this);
        btn.setText(text);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        );
        lp.setMargins(dp2px(4), dp2px(4), dp2px(4), dp2px(4));
        btn.setLayoutParams(lp);
        return btn;
    }

    private View createDivider() {
        View v = new View(this);
        int dividerColor = mIsDark ? 0xFF444444 : 0xFFCCCCCC;
        v.setBackgroundColor(dividerColor);
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            1
        );
        lp.setMargins(0, dp2px(16), 0, dp2px(16));
        v.setLayoutParams(lp);
        return v;
    }

    private boolean isZh() {
        return MyActivity.zh_cn;
    }

    private int dp2px(int dp) {
        return (int) (dp * getResources().getDisplayMetrics().density + 0.5f);
    }

    private void bindConcurrencyLimit(EditText et) {
        et.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        et.addTextChangedListener(
            new android.text.TextWatcher() {
                @Override
                public void beforeTextChanged(
                    CharSequence s,
                    int start,
                    int count,
                    int after
                ) {}

                @Override
                public void onTextChanged(
                    CharSequence s,
                    int start,
                    int before,
                    int count
                ) {}

                @Override
                public void afterTextChanged(android.text.Editable editable) {
                    String raw = editable.toString();
                    if (raw.isEmpty()) return;
                    try {
                        int val = Integer.parseInt(raw);
                        if (val < 1) editable.replace(
                            0,
                            editable.length(),
                            "1"
                        );
                        else if (val > 50) editable.replace(
                            0,
                            editable.length(),
                            "50"
                        );
                    } catch (NumberFormatException ignored) {
                        editable.replace(0, editable.length(), "1");
                    }
                }
            }
        );
    }

    private void showMessage(String msg) {
        runOnUiThread(() -> {
            dismissAiLoadingDialog();

            int textColor = mIsDark ? Color.WHITE : Color.BLACK;
            new android.app.AlertDialog.Builder(this)
                .setMessage(msg)
                .setPositiveButton(isZh() ? "确定" : "OK", (d, w) -> {})
                .show();
        });
    }
}
