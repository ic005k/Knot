package com.x;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.provider.DocumentsContract;
import android.provider.OpenableColumns;
import android.text.TextUtils;
import android.util.Log;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;

public class DefaultOpen extends Activity {

    private static final String TAG = "DefaultOpen";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Intent intent = getIntent();
        Uri uri = intent.getData();
        if (uri == null) {
            finish();
            return;
        }

        // 优先尝试解析真实文件路径
        String realPath = resolveRealFilePath(this, uri);
        if (realPath != null && !realPath.isEmpty()) {
            realPath = realPath.replace("file://", "");
        }

        File realFile =
            realPath != null && !realPath.isEmpty() ? new File(realPath) : null;
        boolean hasRealFile = realFile != null && realFile.exists();

        boolean isReady = MyService.isReady;

        if (hasRealFile) {
            // ✅ 真实路径：直接传路径给 C++
            Log.i(TAG, "使用真实路径: " + realPath);
            if (isReady) {
                if (MyActivity.mInstance != null) {
                    String cmd = "open_book_uri|==|" + realPath;
                    MyActivity.mInstance.PublicJavaCallCpp(cmd);
                }
            } else {
                // 冷启动：把真实路径作为 URI 传给主 Activity
                Intent mainIntent = new Intent(this, MyActivity.class);
                mainIntent.setData(Uri.fromFile(realFile));
                startActivity(mainIntent);
            }
        } else {
            // ⚠️ 无真实路径：回退临时文件
            Log.w(TAG, "无法解析真实路径，回退临时文件方案");
            String tempPath = copyUriToTempFile(uri);

            if (tempPath == null) {
                Log.e(TAG, "临时文件创建也失败，退出");
                finish();
                return;
            }

            if (isReady) {
                if (MyActivity.mInstance != null) {
                    String cmd = "open_book_uri|==|" + tempPath;
                    MyActivity.mInstance.PublicJavaCallCpp(cmd);
                }
            } else {
                // 冷启动且只有临时文件：传原始 URI 延续权限
                Intent mainIntent = new Intent(this, MyActivity.class);
                mainIntent.setData(uri);
                mainIntent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                startActivity(mainIntent);
            }
        }

        finish();
    }

    // ==================== 真实路径解析 ====================

    private String resolveRealFilePath(Context context, Uri uri) {
        String strUri = Uri.decode(uri.toString());

        // 适配 MIUI 文件管理器
        if (
            "content".equals(uri.getScheme()) &&
            "com.mi.android.globalFileexplorer.myprovider".equals(
                uri.getAuthority()
            )
        ) {
            return handleMiuiFileManagerUri(uri);
        }
        // DocumentsContract / Android 11+
        else if ("content".equals(uri.getScheme())) {
            String path = getFilePathForAndroid11Plus(context, uri);
            if (path != null) return path;
            return getFilePathFromDataColumn(context, uri);
        }
        // file:// 类型
        else if (strUri.contains("file://")) {
            return strUri;
        }
        // 兜底
        else {
            return GetRealPath.getFilePathFromContentUri(context, uri);
        }
    }

    private String handleMiuiFileManagerUri(Uri uri) {
        java.util.List<String> segments = uri.getPathSegments();
        if (segments.size() > 1 && "external".equals(segments.get(0))) {
            return (
                Environment.getExternalStorageDirectory() +
                "/" +
                TextUtils.join("/", segments.subList(1, segments.size()))
            );
        }
        return uri.getPath();
    }

    private String getFilePathForAndroid11Plus(Context context, Uri uri) {
        try {
            if (DocumentsContract.isDocumentUri(context, uri)) {
                if (
                    "com.android.externalstorage.documents".equals(
                        uri.getAuthority()
                    )
                ) {
                    String docId = DocumentsContract.getDocumentId(uri);
                    String[] split = docId.split(":");
                    if ("primary".equalsIgnoreCase(split[0])) {
                        return (
                            Environment.getExternalStorageDirectory() +
                            "/" +
                            split[1]
                        );
                    }
                }
            }
        } catch (Exception e) {
            Log.e(TAG, "getFilePathForAndroid11Plus", e);
        }
        return null;
    }

    private String getFilePathFromDataColumn(Context context, Uri uri) {
        Cursor cursor = null;
        try {
            cursor = context
                .getContentResolver()
                .query(uri, null, null, null, null);
            if (cursor != null && cursor.moveToFirst()) {
                int idx = cursor.getColumnIndexOrThrow("_data");
                return cursor.getString(idx);
            }
        } catch (Exception e) {
            Log.e(TAG, "getFilePathFromDataColumn", e);
        } finally {
            if (cursor != null) cursor.close();
        }
        return null;
    }

    // ==================== 临时文件回退 ====================

    private String copyUriToTempFile(Uri uri) {
        try (InputStream in = getContentResolver().openInputStream(uri)) {
            if (in == null) return null;

            String displayName = getUriDisplayName(this, uri);
            File tempFile = new File(
                getCacheDir(),
                "temp_book_" + System.currentTimeMillis() + "_" + displayName
            );

            try (FileOutputStream out = new FileOutputStream(tempFile)) {
                byte[] buffer = new byte[8192];
                int len;
                while ((len = in.read(buffer)) != -1) {
                    out.write(buffer, 0, len);
                }
            }
            return tempFile.getAbsolutePath();
        } catch (Exception e) {
            Log.e(TAG, "copyUriToTempFile failed", e);
            return null;
        }
    }

    // ==================== 供 C++ 回调的静态方法 ====================

    public static String getUriDisplayName(Context ctx, Uri uri) {
        String name = null;
        try (
            Cursor c = ctx
                .getContentResolver()
                .query(uri, null, null, null, null)
        ) {
            if (c != null && c.moveToFirst()) {
                int idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0) name = c.getString(idx);
            }
        } catch (Exception e) {
            Log.e(TAG, "getUriDisplayName", e);
        }
        return name != null ? name : uri.getLastPathSegment();
    }

    public static InputStream openUriStream(
        Context ctx,
        Uri uri
    ) throws Exception {
        return ctx.getContentResolver().openInputStream(uri);
    }
}
