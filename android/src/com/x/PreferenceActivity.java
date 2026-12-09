package com.x;

import android.content.Intent;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;
import java.util.ArrayList;

public class PreferenceActivity extends AppCompatActivity {

    public static PreferenceActivity mInstance = null;
    public static final String EXTRA_INIT_LIST = "init_list";

    private boolean mIsDark;
    private EditText editConcurrency;
    private EditText editApiUrl;
    private EditText editApiKey;
    private EditText editModelId;
    private TextView mTvLocalModelTitle;
    private TextView mTvModelStatus;
    private int contentMargin;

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
        btnDeleteModel.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_delete_model")
        );
        Button btnTestApi = createButton(isZh() ? "测试" : "Test");
        btnTestApi.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_test_api")
        );

        rowBtnModel.addView(btnSelectModel);
        rowBtnModel.addView(btnDeleteModel);
        rowBtnModel.addView(btnTestApi);
        rootLayout.addView(rowBtnModel);
        rootLayout.addView(createDivider());

        // 本地模型标题（换行：文字 + 路径）
        mTvLocalModelTitle = createLabel("", textColor);
        rootLayout.addView(mTvLocalModelTitle);

        Button btnLocalModelItem = createButton(
            "multilingual-e5-small-fp32.gguf"
        );
        btnLocalModelItem.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_local_model_click")
        );
        rootLayout.addView(btnLocalModelItem);

        // 模型状态文本，放在下载按钮上方
        mTvModelStatus = createLabel("", textColor);
        rootLayout.addView(mTvModelStatus);

        Button btnDownloadModel = createButton(isZh() ? "下载" : "Download");
        btnDownloadModel.setOnClickListener(v ->
            MyActivity.PublicJavaCallCpp("pref_download_model")
        );
        rootLayout.addView(btnDownloadModel);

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
            }
        }

        setLocalModelHeader("(~\\.Knot\\model)");
    }

    // 外部调用：更新本地模型标题（第二行是路径）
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

    // 外部调用：刷新模型状态
    public void setModelStatusText(String txt) {
        runOnUiThread(() -> {
            mTvModelStatus.setText(txt);
        });
    }

    private ArrayList<String> collectValues() {
        ArrayList<String> out = new ArrayList<>();
        out.add(editConcurrency.getText().toString());
        out.add(editApiUrl.getText().toString());
        out.add(editApiKey.getText().toString());
        out.add(editModelId.getText().toString());
        return out;
    }

    public void closeWindow() {
        runOnUiThread(() -> {
            if (!isFinishing()) finish();
        });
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
}
