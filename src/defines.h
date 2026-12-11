
#pragma once

#include <qglobal.h>

#include <QApplication>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QFile>
#include <QMessageBox>
#include <QMetaObject>
#include <QPointer>
#include <QRegularExpression>
#include <QSettings>
#include <QSharedMemory>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextEdit>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <atomic>
#include <qmainwindow.h>
#include <qwidget.h>
#include <utility>

#include "CloudBackup.h"
#include "Comm/Method.h"
#include "Comm/TextEditToolbar.h"

// 用“前向声明”替代“#include 具体头文件”，避免循环引用
class CloudBackup;
class Method;
class MainWindow;
class Reader;
class Notes;
class NotesList;
class StepsOptions;
class Steps;
class ReaderSet;
class CategoryList;
class ColorDialog;
class PrintPDF;
namespace Ui {
class MainWindow;
}

#ifdef Q_OS_ANDROID
#define ANDROID_MAIN_ACTIVITY "com/x/MyActivity"
#endif

#ifndef Q_OS_ANDROID
inline const QString uniqueKey = "KnotMyUniqueApplicationKey_12345";
inline QSharedMemory sharedMemory;
#endif

extern Method *m_Method;
extern MainWindow *mw_one;
extern QSettings *iniPreferences;
extern CloudBackup *m_CloudBackup;
extern QTreeWidgetItem *parentItem;
extern Reader *m_Reader;
extern Method *m_Method;
extern Notes *m_Notes;
extern NotesList *m_NotesList;
extern StepsOptions *m_StepsOptions;
extern Steps *m_Steps;
extern QTabWidget *tabData;
extern CategoryList *m_CategoryList;
extern ColorDialog *colorDlg;
extern PrintPDF *m_PrintPDF;
extern QTreeWidget *twrb, *tw;

inline QPointer<TextEditToolbar> textToolbar;
inline QPointer<TextEditToolbar> textToolbarDynamic;

inline QRegularExpression regxNumber("^-?[0-9.]*$");

inline QString iniDir, privateDir, bakfileDir, strDate, readDate, noteText,
    strStats, SaveType, strY, strM, btnYText, btnMText, btnDText, errorInfo,
    CurrentYearMonth, zipfile, txt, searchStr, currentMDFile, copyText,
    bookimgFileName, defaultFontFamily, customFontFamily, encPassword,
    btnYearText, btnMonthText, strPage, ebookFile, strTitle, fileName,
    strOpfPath, catalogueFile, strShowMsg, strStartTotalTime, strOpfFile,
    oldOpfPath, strEpubTitle, strPercent, modelFileName, modelStatus,
    modelFullPath, modelDataBasePath, modelFingerprint, reportTitle1, tarFile,
    reportTitle2, cloudRestoreFileName;

inline QString ver;
inline QString appName = "Knot";
inline QString strCheckBoxStyle = QStringLiteral(
    "QCheckBox {"
    "   spacing: 8px;" /* 仅调整指示器与文字的间距 */
    "}"

    "QCheckBox::indicator {"
    "   width: 20px;" /* 放大指示器尺寸，兼顾PC视觉与安卓触控 */
    "   height: 20px;"
    "   border-radius: 3px;"
    "   border: 2px solid #808080;" /* 中性灰边框，明暗模式下均清晰可见 */
    "   background: transparent;"
    "}"

    "QCheckBox::indicator:checked {"
    "   border-color: #0078D7;" /* 经典科技蓝，明暗背景下对比度都很优秀 */
    "   background: #0078D7;"
    "   image: none;"
    "}"

    "QCheckBox::indicator:pressed {"
    "   background: rgba(0, 120, 215, 0.2);" /* 按下时的浅色反馈 */
    "}"

    "QCheckBox::indicator:disabled {"
    "   border-color: #A0A0A0;"
    "   background: #E0E0E0;"
    "}");

// 定义 QRadioButton 的样式表
inline QString radioButtonStyle = R"(
    QRadioButton {
        /* 基础按钮样式 */
        border: 1px solid #ccc;
        border-radius: 4px;
        padding: 4px 8px;
        margin: 2px;

        /* 文本居中，类似普通按钮 */
        text-align: center;

        /* 隐藏默认指示器 */
        spacing: 3;
    }

    /* 自定义矩形指示器（核心修改） */
    QRadioButton::indicator {
        width: 3px; /* 满足需求：宽度3 */
        height: 16px; /* 高度接近按钮（按钮总高24px - 上下各4px padding = 16px） */
        border-radius: 0; /* 取消圆角，确保是纯矩形 */
        background-color: #999; /* 未选中时的矩形颜色（浅灰） */
    }

    /* 选中状态的矩形样式（区分选中/未选中） */
    QRadioButton::indicator:checked {
        background-color: #2196F3; /* 选中时的矩形颜色（示例：蓝色） */
        /* 可选：选中时加细边框，增强视觉区分 */
        /* border: 1px solid #1976D2; */
    }

    /* 未选中状态 - 灰暗底色（类似电灯关闭） */
    QRadioButton:unchecked {
        background-color: #f0f0f0;
        color: #666;
        border-color: #ddd;
    }

    /* 选中状态 - 亮绿色（类似电灯开启） */
    QRadioButton:checked {
        background-color: #7FFF00; /* 亮绿色 */
        color: #333;
        border-color: #66cc00;
    }

    /* 交互反馈 */
    QRadioButton:hover:unchecked {
        background-color: #e8e8e8;
        border-color: #bbb;
    }

    /* 修复警告：QSS 不支持 transform，改用背景加深 + padding 位移模拟按下的反馈 */
    QRadioButton:pressed {
        background-color: #d0d0d0;
        padding-top: 5px;
        padding-bottom: 3px;
    }

    /* 禁用状态 */
    QRadioButton:disabled {
        background-color: #f5f5f5;
        color: #aaa;
        border-color: #eee;
    }
)";

inline QStringList readTextList, htmlFiles, listCategory, listTop, ncxList,
    tempHtmlList, listM, ymdList, resultsList, needDelWebDAVFiles, MyAllNotes,
    MyNoteRecycle, noteDiffTime, noteDiffHtml, noteDiffPatch, listNoteGraph;

inline QList<QPointF> freqPointList;
inline QList<QPointF> amountList;
inline QList<double> doubleList;

inline int fontSize, defaultFontSize, red, iPage, sPos, totallines, s_y1, s_m1,
    s_d1, s_y2, s_m2, s_d2, totalPages, currentPage, currentTabIndex, today,
    maxNetConcurrent, nSportType;

inline double totalAmount = 0;
inline int totalFreq = 0;

inline int nMainChartType = 0;

inline int chartMax = 5;
inline int baseLines = 50;
inline int htmlIndex = 0;
inline int minBytes = 200000;
inline int maxBytes = 400000;
inline int nCurrentMoveTo = 0;

inline int zlibMethod = 1;
inline int readerFontSize = 18;
inline int epubFileMethod = 2;

inline double yMaxMonth, yMaxDay;

inline qreal fontScale = 1.0f;

inline bool isAndroid, isLinux, isMacOS, isZipOK, loading, isEncrypt, isIOS,
    isEpub, isEpubError, isText, isPDF, isStopMoveNote, isInitThemeEnd,
    isUpData, isReport, isReadTWEnd, isWindows, isEBook, isGpsRun, isRunPaused,
    isGetWebDavModiTime, isPlayBook, isSelectTab, isLocalAIModel,
    isVectorSearchDone, isMainTop, isAboutVisible;

inline bool isEnabledAiApi = false;

inline bool g_cpu_supports_llama = false;

inline bool isPasswordError = false;
inline bool isrbFreq = true;
inline bool isAdd = false;
inline bool isReadEBookEnd = true;
inline std::atomic<bool> isSaveEnd = true;
inline std::atomic<bool> isReadEnd = true;
inline std::atomic<bool> isBreak = false;
inline bool isDark = false;
inline bool g_currentIsDark = false;
inline bool isDelData = false;
inline bool isWholeMonth = true;
inline bool isDateSection = false;
inline bool isOpen = false;
inline bool isZH_CN = false;
inline bool isNeedExecDeskShortcut = false;
inline bool isAndroidAIQA = false;

inline QString loadText(QString textFile);
inline void TextEditToFile(QTextEdit *txtEdit, QString fileName);
inline int deleteDirfile(QString dirName);
inline QString getTextEditLineText(QTextEdit *txtEdit, int i);
inline bool StringToFile(QString buffers, QString fileName);
inline void closeTextToolBar();
inline void initTextToolbarDynamic(QWidget *parent);
inline QString computeModelFingerprint(const QString &modelPath);

bool unzipToDir(const QString &zipPath, const QString &destDir);
QString markdownToHtmlWithMath(const QString &md);
WebDavHelper *listWebDavFiles(const QString &url, const QString &username,
                              const QString &password);

inline void closeTextToolBar() {
  if (textToolbar != nullptr && textToolbar->isVisible()) {
    textToolbar->hide();
  }

  if (textToolbarDynamic != nullptr && textToolbarDynamic->isVisible()) {
    textToolbarDynamic->hide();
  }
}

inline void initTextToolbarDynamic(QWidget *parent) {
  if (textToolbarDynamic != nullptr) {
    textToolbarDynamic->deleteLater();
    textToolbarDynamic = nullptr;
  }
  textToolbarDynamic = new TextEditToolbar(parent);
}

inline QString loadText(QString textFile) {
  bool isExists = QFile(textFile).exists();
  if (isExists) {
    QFile file(textFile);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
      qDebug() << "Cannot read file";

    } else {
      QByteArray data = file.readAll();
      QString text = m_Method->convertDataToUnicode(data);
      return text;
    }
    file.close();
  }

  return "";
}

inline bool StringToFile(QString buffers, QString fileName) {
  bool isValue;
  QFile *file;
  file = new QFile;
  file->setFileName(fileName);
  bool ok = file->open(QIODevice::WriteOnly | QIODevice::Text);
  if (ok) {
    QTextStream out(file);
    out << buffers;
    file->close();
    isValue = true;
  } else {
    qDebug() << "Write failure!" << fileName;
    isValue = false;
  }

  delete file;
  return isValue;
}

inline void TextEditToFile(QTextEdit *txtEdit, QString fileName) {
  QFile *file;
  file = new QFile;
  file->setFileName(fileName);
  bool ok = file->open(QIODevice::WriteOnly | QIODevice::Text);
  if (ok) {
    QTextStream out(file);
    out << txtEdit->toPlainText();
    file->close();

  } else
    qDebug() << "Write failure!" << fileName;

  delete file;
}

inline QString getTextEditLineText(QTextEdit *txtEdit, int i) {
  QTextBlock block = txtEdit->document()->findBlockByNumber(i);
  txtEdit->setTextCursor(QTextCursor(block));
  QString lineText = txtEdit->document()->findBlockByNumber(i).text();
  return lineText;
}

inline int deleteDirfile(QString dirName) {
  QDir directory(dirName);
  if (!directory.exists()) {
    return true;
  }

  QString srcPath = QDir::toNativeSeparators(dirName);
  if (!srcPath.endsWith(QDir::separator()))
    srcPath += QDir::separator();

  QStringList fileNames = directory.entryList(
      QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
  bool error = false;
  for (QStringList::size_type i = 0; i != fileNames.size(); ++i) {
    QString filePath = srcPath + fileNames.at(i);
    QFileInfo fileInfo(filePath);
    if (fileInfo.isFile() || fileInfo.isSymLink()) {
      QFile::setPermissions(filePath, QFile::WriteOwner);
      if (!QFile::remove(filePath)) {
        error = true;
      }
    } else if (fileInfo.isDir()) {
      if (!deleteDirfile(filePath)) {
        error = true;
      }
    }
  }

  if (!directory.rmdir(QDir::toNativeSeparators(directory.path()))) {
    error = true;
  }
  return !error;
}

inline QString computeModelFingerprint(const QString &modelPath) {
  QFile file(modelPath);
  if (!file.open(QIODevice::ReadOnly)) {
    qWarning() << "计算模型指纹，打开模型文件失败:" << modelPath
               << file.errorString();
    return {};
  }

  QCryptographicHash hash(QCryptographicHash::Sha256);
  const qint64 maxReadSize = 2 * 1024 * 1024; // 2MB
  const qint64 chunkSize = 1 * 1024 * 1024;   // 1MB 缓冲区，移动端更友好
  qint64 totalRead = 0;
  QByteArray buffer;
  buffer.reserve(chunkSize);

  while (!file.atEnd() && totalRead < maxReadSize) {
    buffer = file.read(chunkSize);
    if (buffer.isEmpty() && file.error() != QFile::NoError) {
      qWarning() << "读取模型文件异常:" << modelPath << file.errorString();
      file.close();
      return {};
    }
    hash.addData(buffer);
    totalRead += buffer.size();
  }

  file.close();
  // 取前32位
  return hash.result().toHex().left(32);
}

// 判断是否为 CJK 统一汉字/日文假名/韩文音节等
static inline bool isCjkChar(QChar ch) {
  uint u = ch.unicode();
  return (u >= 0x4E00 && u <= 0x9FFF) ||   // CJK Unified Ideographs
         (u >= 0x3400 && u <= 0x4DBF) ||   // CJK Extension A
         (u >= 0x20000 && u <= 0x2A6DF) || // CJK Extension B
         (u >= 0xF900 && u <= 0xFAFF) ||   // CJK Compatibility Ideographs
         (u >= 0x3040 && u <= 0x309F) ||   // Hiragana
         (u >= 0x30A0 && u <= 0x30FF) ||   // Katakana
         (u >= 0xAC00 && u <= 0xD7AF);     // Hangul Syllables
}

// 判断是否为空白字符（空格、制表符、换行等）
static inline bool isSpaceChar(QChar ch) {
  return ch.isSpace() || ch == '\n' || ch == '\r' || ch == '\t';
}

/**
 * @brief [Qt6] 跨线程安全的延迟执行函数
 * @param msec 延迟时间（毫秒）
 * @param func 要执行的 Lambda 表达式或可调用对象
 * @note 自动处理 JNI/Android UI 线程到 Qt 主线程的安全派发
 */
template <typename Func> inline void safeDelayedInvoke(int msec, Func &&func) {
  // Qt6 中 qApp 是类型安全的，且生命周期与 App 完全一致
  // Qt::AutoConnection:
  //   - 在 JNI 等非主线程调用时 -> 自动转为 QueuedConnection (安全派发)
  //   - 在 Qt 主线程调用时 -> 自动转为 DirectConnection (零开销直接执行)
  QMetaObject::invokeMethod(
      qApp,
      [msec, f = std::forward<Func>(func)]() mutable {
        QTimer::singleShot(msec, qApp, std::move(f));
      },
      Qt::AutoConnection);
}

/**
 * @brief [Qt6] 跨线程安全立即执行（无延迟版本）
 */
template <typename Func> inline void safeInvoke(Func &&func) {
  QMetaObject::invokeMethod(qApp, std::forward<Func>(func), Qt::AutoConnection);
}

void showInfo(const QString &title, const QString &text,
              QWidget *parent = nullptr);
bool showConfirm(const QString &title, const QString &text,
                 QWidget *parent = nullptr);
