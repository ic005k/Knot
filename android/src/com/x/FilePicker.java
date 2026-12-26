package com.x;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.drawable.ColorDrawable;
import android.media.MediaScannerConnection;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.text.Editable;
import android.text.TextUtils;
import android.text.TextWatcher;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.view.inputmethod.InputMethodManager;
import android.widget.AdapterView;
import android.widget.ArrayAdapter;
import android.widget.EditText;
import android.widget.ImageButton;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.ProgressBar;
import android.widget.TextView;
import android.widget.Toast;
import androidx.activity.OnBackPressedCallback;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.content.ContextCompat;
import java.io.File;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.List;
import org.ini4j.Wini;

public class FilePicker
    extends AppCompatActivity
    implements View.OnClickListener
{

    private boolean isZh;

    public static native void PublicJavaCallCpp(String type);

    public static FilePicker MyFilepicker;
    public static Context MyContex;

    private OnBackPressedCallback mBackCallback;
    private List<String> files;
    private List<String> filesInfo;
    private ListView m_ListView;
    private TextView lblResult;
    private EditText editFind;
    private ImageButton btn_clear;
    private ProgressBar mProgressBar;
    private boolean isDark;

    private BroadcastReceiver mHomeKeyEvent = new BroadcastReceiver() {
        final String SYSTEM_REASON = "reason";
        final String SYSTEM_HOME_KEY = "homekey";
        final String SYSTEM_HOME_KEY_LONG = "recentapps";

        @Override
        public void onReceive(Context context, Intent intent) {
            String action = intent.getAction();
            if (Intent.ACTION_CLOSE_SYSTEM_DIALOGS.equals(action)) {
                String reason = intent.getStringExtra(SYSTEM_REASON);
                if (TextUtils.equals(reason, SYSTEM_HOME_KEY)) {
                    System.out.println("NoteEditor HOME键被按下...");
                } else if (TextUtils.equals(reason, SYSTEM_HOME_KEY_LONG)) {
                    System.out.println("NoteEditor 长按HOME键...");
                }
            }
        }
    };

    // 数据实体
    static class Fruit {

        int iconRes;
        String name;
        String info;

        Fruit(int iconRes, String name, String info) {
            this.iconRes = iconRes;
            this.name = name;
            this.info = info;
        }
    }

    // 纯代码 Adapter，绑定时强制设置颜色，不再两套布局文件
    static class FruitAdapter extends ArrayAdapter<Fruit> {

        private final boolean dark;

        public FruitAdapter(Context ctx, List<Fruit> list, boolean dark) {
            super(ctx, 0, list);
            this.dark = dark;
        }

        @Override
        public View getView(int position, View convertView, ViewGroup parent) {
            LinearLayout root = new LinearLayout(getContext());
            root.setOrientation(LinearLayout.VERTICAL);
            root.setPadding(24, 16, 24, 16);
            if (dark) {
                root.setBackgroundColor(Color.parseColor("#19232D"));
            } else {
                root.setBackgroundColor(Color.WHITE);
            }

            TextView tvName = new TextView(getContext());
            tvName.setText(getItem(position).name);
            tvName.setTextSize(16);
            tvName.setTextColor(dark ? Color.WHITE : Color.BLACK);

            TextView tvInfo = new TextView(getContext());
            tvInfo.setText(getItem(position).info);
            tvInfo.setTextSize(12);
            tvInfo.setTextColor(dark ? 0xFFBBBBBB : 0xFF666666);

            root.addView(tvName);
            root.addView(tvInfo);
            return root;
        }
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        MyContex = this;
        MyFilepicker = this;
        isDark = ImmersiveUtil.applyRealImmersive(this);
        isZh = MyActivity.zh_cn;

        // 全局根布局
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setLayoutParams(
            new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.MATCH_PARENT
            )
        );
        if (isDark) {
            root.setBackgroundColor(Color.parseColor("#19232D"));
        } else {
            root.setBackgroundColor(Color.WHITE);
        }

        // 顶部搜索栏
        LinearLayout searchRow = new LinearLayout(this);
        searchRow.setOrientation(LinearLayout.HORIZONTAL);
        searchRow.setPadding(16, 16, 16, 16);

        editFind = new EditText(this);
        editFind.setLayoutParams(
            new LinearLayout.LayoutParams(
                0,
                ViewGroup.LayoutParams.WRAP_CONTENT,
                1
            )
        );
        if (isDark) {
            editFind.setTextColor(Color.WHITE);
            editFind.setHintTextColor(0xFFAAAAAA);
        } else {
            editFind.setTextColor(Color.BLACK);
            editFind.setHintTextColor(0xFF888888);
        }
        editFind.setHint(isZh ? "搜索…" : "Search…");

        btn_clear = new ImageButton(this);
        btn_clear.setImageResource(
            android.R.drawable.ic_menu_close_clear_cancel
        );
        btn_clear.setOnClickListener(this);
        btn_clear.setBackground(new ColorDrawable(Color.TRANSPARENT));

        searchRow.addView(editFind);
        searchRow.addView(btn_clear);
        root.addView(searchRow);

        // 计数标签
        lblResult = new TextView(this);
        lblResult.setPadding(16, 0, 16, 8);
        lblResult.setTextColor(isDark ? Color.WHITE : Color.BLACK);
        root.addView(lblResult);

        // 进度条
        mProgressBar = new ProgressBar(this);
        mProgressBar.setVisibility(View.VISIBLE);
        root.addView(mProgressBar);

        // 列表
        m_ListView = new ListView(this);
        m_ListView.setLayoutParams(
            new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                0,
                1
            )
        );
        if (isDark) {
            m_ListView.setDivider(new ColorDrawable(0xFF333333));
        } else {
            m_ListView.setDivider(new ColorDrawable(0xFFDDDDDD));
        }
        m_ListView.setDividerHeight(1);
        root.addView(m_ListView);

        setContentView(root);
        updateSystemBars(isDark);

        // 返回回调
        mBackCallback = new OnBackPressedCallback(true) {
            @Override
            public void handleOnBackPressed() {
                PublicJavaCallCpp("cancel_add_event_record");
                finish();
            }
        };
        getOnBackPressedDispatcher().addCallback(this, mBackCallback);

        // Home 广播
        IntentFilter filter = new IntentFilter(
            Intent.ACTION_CLOSE_SYSTEM_DIALOGS
        );
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.UPSIDE_DOWN_CAKE) {
            registerReceiver(
                mHomeKeyEvent,
                filter,
                Context.RECEIVER_NOT_EXPORTED
            );
        } else {
            registerReceiver(mHomeKeyEvent, filter);
        }

        initEditTextChangedListener();
        new MyAsyncTask().execute();
    }

    @Override
    protected void onDestroy() {
        unregisterReceiver(mHomeKeyEvent);
        super.onDestroy();
    }

    private void initEditTextChangedListener() {
        editFind.addTextChangedListener(
            new TextWatcher() {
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
                public void afterTextChanged(Editable editable) {
                    if (files == null || files.isEmpty()) return;
                    String keyword = editable.toString().toLowerCase();
                    List<String> findResult = new ArrayList<>();
                    List<String> findInfo = new ArrayList<>();
                    for (int i = 0; i < files.size(); i++) {
                        String path = files.get(i);
                        String info = filesInfo.get(i);
                        if (path.toLowerCase().contains(keyword)) {
                            findResult.add(path);
                            findInfo.add(info);
                        }
                    }
                    addToListView(findResult, findInfo);
                }
            }
        );
    }

    private void getFilesByType() {
        files = new ArrayList<>();
        filesInfo = new ArrayList<>();
        String[] exts = {
            ".epub",
            ".txt",
            ".pdf",
            ".mobi",
            ".xps",
            ".oxps",
            ".fb2",
            ".cbz",
            ".cbt",
        };
        Cursor c = null;
        try {
            String sel =
                "(" +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.epub') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.txt') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.pdf') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.mobi') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.xps') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.oxps') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.fb2') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.cbz') OR " +
                "(" +
                android.provider.MediaStore.Files.FileColumns.DATA +
                " LIKE '%.cbt')" +
                ")";
            c = getContentResolver().query(
                android.provider.MediaStore.Files.getContentUri("external"),
                null,
                sel,
                null,
                null
            );
            if (c == null) return;

            int colData = c.getColumnIndexOrThrow(
                android.provider.MediaStore.Files.FileColumns.DATA
            );
            int colSize = c.getColumnIndexOrThrow(
                android.provider.MediaStore.Files.FileColumns.SIZE
            );
            int colMod = c.getColumnIndexOrThrow(
                android.provider.MediaStore.Files.FileColumns.DATE_MODIFIED
            );

            while (c.moveToNext()) {
                String path = c.getString(colData);
                long size = c.getLong(colSize);
                long modTs = c.getLong(colMod);
                if (path == null) continue;
                if (path.endsWith(".txt") && size <= 0) continue;

                String displayName = path.substring(
                    path.lastIndexOf(File.separator) + 1
                );
                String sizeStr = ShowLongFileSzie(size);
                String time = new SimpleDateFormat(
                    "yyyy-MM-dd HH:mm:ss"
                ).format(new Date(modTs * 1000L));
                String info = time + "  " + sizeStr;
                files.add(path);
                filesInfo.add(info);
            }
        } catch (Exception e) {
            e.printStackTrace();
        } finally {
            if (c != null) c.close();
        }
    }

    public String ShowLongFileSzie(Long length) {
        if (length >= 1048576) {
            return length / 1048576 + "MB";
        } else if (length >= 1024) {
            return length / 1024 + "KB";
        } else {
            return length + "B";
        }
    }

    private void addToListView(List<String> fileList, List<String> infoList) {
        List<Fruit> fruitList = new ArrayList<>();
        for (int i = 0; i < fileList.size(); i++) {
            String path = fileList.get(i);
            String info = infoList.get(i);
            int icon = R.drawable.text;
            if (path.endsWith(".epub")) icon = R.drawable.epub;
            else if (path.endsWith(".pdf")) icon = R.drawable.pdf;
            else if (path.endsWith(".mobi")) icon = R.drawable.mobi;
            else if (
                path.endsWith(".xps") ||
                path.endsWith(".oxps") ||
                path.endsWith(".fb2") ||
                path.endsWith(".cbz") ||
                path.endsWith(".cbt")
            ) icon = R.drawable.mobi;
            fruitList.add(new Fruit(icon, path, info));
        }

        FruitAdapter adapter = new FruitAdapter(this, fruitList, isDark);
        m_ListView.setAdapter(adapter);
        m_ListView.setOnItemClickListener((parent, view, position, id) -> {
            Fruit item = fruitList.get(position);
            File f = new File(item.name);
            if (f.exists()) {
                File iniFile = new File(
                    "/storage/emulated/0/.Knot/choice_book.ini"
                );
                try {
                    if (!iniFile.exists()) iniFile.createNewFile();
                    Wini ini = new Wini(iniFile);
                    ini.put("book", "file", item.name);
                    ini.put("book", "type", "filepicker");
                    ini.store();
                } catch (IOException e) {
                    e.printStackTrace();
                }
                Toast.makeText(
                    this,
                    item.name + "   Size:" + item.info,
                    Toast.LENGTH_LONG
                ).show();
                MyActivity.mInstance.PublicJavaCallCpp("open_local_book_file");
            }
            finish();
        });
        if (isZh) {
            lblResult.setText(String.format("共 %d 个", fileList.size()));
        } else {
            lblResult.setText(String.format("Total: %d", fileList.size()));
        }

        mProgressBar.setVisibility(View.GONE);
    }

    @Override
    public void onClick(View v) {
        if (v == btn_clear) {
            editFind.setText("");
            editFind.requestFocus();
        }
    }

    private void updateSystemBars(boolean currentDark) {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            Window window = getWindow();
            window.addFlags(
                WindowManager.LayoutParams.FLAG_DRAWS_SYSTEM_BAR_BACKGROUNDS
            );
            if (currentDark) {
                window.setStatusBarColor(Color.parseColor("#19232D"));
                window.setNavigationBarColor(Color.parseColor("#121212"));
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                    window.getDecorView().setSystemUiVisibility(0);
                }
            } else {
                window.setStatusBarColor(Color.parseColor("#F3F3F3"));
                window.setNavigationBarColor(Color.parseColor("#FFFFFF"));
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                    window
                        .getDecorView()
                        .setSystemUiVisibility(
                            View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR |
                                View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR
                        );
                }
            }
        }
    }

    class MyAsyncTask extends AsyncTask<Void, Void, Void> {

        @Override
        protected Void doInBackground(Void... voids) {
            MediaScannerConnection.scanFile(
                MyContex,
                new String[] { "/storage/emulated/0/" },
                new String[] {
                    "text/plain",
                    "application/epub+zip",
                    "application/pdf",
                    "application/mobi",
                },
                (path, uri) -> System.out.println("Scan done...")
            );
            getFilesByType();
            return null;
        }

        @Override
        protected void onPostExecute(Void aVoid) {
            addToListView(files, filesInfo);
            editFind.requestFocus();
            hideKeyBoard(FilePicker.this);
        }
    }

    public static void closeFilePickerView() {
        if (MyFilepicker != null) MyFilepicker.finish();
    }

    public static void hideKeyBoard(Activity activity) {
        InputMethodManager imm = (InputMethodManager) activity.getSystemService(
            Context.INPUT_METHOD_SERVICE
        );
        if (imm.isActive() && activity.getCurrentFocus() != null) {
            if (activity.getCurrentFocus().getWindowToken() != null) {
                imm.hideSoftInputFromWindow(
                    activity.getCurrentFocus().getWindowToken(),
                    InputMethodManager.HIDE_NOT_ALWAYS
                );
            }
        }
    }
}
