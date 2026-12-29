#ifndef READER_H
#define READER_H

#include <QAbstractListModel>
#include <QButtonGroup>
#include <QDialog>
#include <QDomDocument>
#include <QDomElement>
#include <QDomNamedNodeMap>
#include <QEvent>
#include <QFile>
#include <QFontDialog>
#include <QKeyEvent>
#include <QOverload>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStandardItemModel>
#include <QString>
#include <QStringList>
#include <QTextBlock>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QXmlStreamReader>
#include <vector>

#include "src/Reader/EpubReader.h"

// 目录项结构体（存储章节信息）
struct TocItem {
  QString title;             // 章节标题
  QString href;              // 章节对应的内容文件路径（相对路径）
  QList<TocItem> childItems; // 子章节列表（嵌套层级）
};

class TextChunkModel;

namespace Ui {
class Reader;
}

class Reader : public QDialog {
  Q_OBJECT

public:
  explicit Reader(QWidget *parent = nullptr);
  ~Reader();
  Ui::Reader *ui;

  // FB2 方案
  QByteArray txtToFb2(const QString &filePath);
  void setFb2DataToJava(QString txtFile);
  // Epub
  QByteArray txtToEpub(const QString &filePath);
  void setEpubDataToJava(const QString &txtFile);

  QStandardItemModel *notesModel = nullptr;

  bool m_isAppForeground = true;

  bool isAIReaderExplanation = false;

  QDateTime m_autoStopDeadline; // 自动停止的截止时间（带日期，跨天也没问题）

  bool isAutoRun = false;

  bool isShowNote = false;
  int currentNoteListIndex = -1;

  bool isLandscape = false;

  qreal scrollValue = 0.25;

  bool isSelText = false;
  int pdfMethod = 2;

  QTimer *tmeAutoRun;
  QDialog *frame;
  QString openfile;
  QString readerStyle;
  QString strStyle2_0 =
      "color: rgb(0, 0, 0);background-color: rgb(255, 255, 255);border: 2px "
      "solid "
      "rgb(0,0,255);border-radius: 4px;";
  QString strStyle2_1 =
      "color: rgb(0, 0, 0);background-color: rgb(255, 255, 255);border: 2px "
      "solid "
      "rgb(255,0,0);border-radius: 4px;";
  QString currentTxt;
  QString currentHtmlFile;
  bool isPageNext = false;
  int mainDirIndex = -1;

  QStringList bookList;

  QString currentBookName;
  qreal textPos;
  qreal textHeight;

  void saveReader(QString BookmarkText, bool isSetBookmark);
  void initReader();

  static void openFile(QString fileName);
  qulonglong vpos;

  static QStringList readText(QString textFile);

  static void PlainTextEditToFile(QPlainTextEdit *txtEdit, QString fileName);

  void startOpenFile(QString openfile);
  static QString getUriRealPath(QString uripath);
  static QString getNCX_File(QString path);

  void getReadList();
  void getBookList();

  static QString get_idref(QString str0);

  static QString getCoverPicFile(QString htmlFile);
  qreal getVPos();
  void setReaderStyle();
  qreal getVHeight();

  void btnOpen_clicked();

  static bool copyDirectoryFiles(const QString &fromDir, const QString &toDir,
                                 bool coverFileIfExist);

  void clearAllReaderRecords();

  void setHtmlSkip(QString htmlFile, QString skipID);

  void removeBookList(int idx);
  void readBookDone();

  void ContinueReading();

  void openMyPDF(QString uri);
  void closeMyPDF();

  bool eventFilterReader(QObject *watch, QEvent *evn);
  bool getDefaultOpen();

  void setDefaultOpen(QString value);

  static QStringList readText(QByteArray data);

  void closeReader();
  void openReader();
  QString getReadTotalTime();

  void updateReaderProperty(int currentPage, int totalPages);
  void showBookPageNext();
  void showBookPageUp();
  void closeBookPage();
  void addBookNote(const QString &preFillText);
  QStringList readReadNote();
  int cPage, tPage;
  void viewBookNote();
  void keepScreenOn();
  void cancelKeepScreenOn();

  void startSpeak();
  void stopSpeak();

  void setAutoStopPlayTime();
  void initTTS();

  void openReadListWindow(QStringList list);
  void clearReaderRecords(const QString &c_name);

  QByteArray txtToPdf(const QString &filePath);
  void setPdfDataToJava(QString txtFile);
  void openByMuPdf(const QString &bookfile);
  void openBookByLocal();
  void closeReadList();

  QString sanitizeFileName(const QString &name);
  void saveReadNote(const QString &searchContext, const QString &keyword,
                    const QString &noteContent, const QString &currentPage,
                    const QString &bookmark);
  void updateReadNote(const QString &noteId, const QString &searchContext,
                      const QString &keyword, const QString &noteContent);
public slots:

protected:
  bool eventFilter(QObject *obj, QEvent *evn) override;
  void keyReleaseEvent(QKeyEvent *event) override;
  void closeEvent(QCloseEvent *event) override;
  void paintEvent(QPaintEvent *event) override;

signals:
  void notesLoaded(const QVariantList &notes);

public slots:

  void showTextFun();

  void delReadNote(const QString &noteId);

  void closeViewBookNote();
  void setShowNoteValue(bool value);
  void setNoteListCurrentIndexValue(int value);

private slots:

private:
  int startNote, endNote;
  QString strColor;
  QDateTime startDateTime, endDateTime;
  double totalHours = 0.0;
  bool isOne = false;
  QString customCss;
  int x, y, w, h;
  bool isInitReader = false;
  QString strSpace = "";
  QString strEndFlag;

  static QString get_href(QString idref, QStringList opfList);
  static void proceImg();

  static QStringList ncx2html();
  QString getSkipText(QString htmlFile, QString skipID);
  QString strFind;

  int currentCataIndex = 0;

  QString updateContent();

  static QString getNavFileInternalPath(const QByteArray &opfContent);
  static QList<TocItem> parseTocFromNavFile(const QByteArray &navContent);
  static QList<TocItem> parseOlElement(QXmlStreamReader &reader);
  static TocItem parseLiElement(QXmlStreamReader &reader);
  static void debugPrintTocItems(const QList<TocItem> &tocItems, int level);
  static bool isDcTitleElement(const QXmlStreamReader &xml);
  static QString getEpub3Title(const QString &opfFile);

  bool isGetBookmarkText = false;

  double readTotalHours();
  bool writeTotalHours(double value);

  void updateReadNote(int page, int index, const QString &content,
                      const QString &color);
  void appendNoteDataToQmlList();

  void initBookNoteValue(int cindex, int cpage);
  void modifyText2(int currentIndex, const QString &text);
  QString getBookSpeakTextFromQML();
};
//////////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////////
class TextChunkModel : public QAbstractListModel {
  Q_OBJECT
public:
  explicit TextChunkModel(QObject *parent = nullptr);

  // 定义角色枚举
  enum CustomRoles {
    TextRole = Qt::UserRole + 1 // 从UserRole开始分配自定义角色
  };

  // 必须实现的接口
  int rowCount(const QModelIndex &parent = QModelIndex()) const override;
  QVariant data(const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames() const override;

  // 业务方法
  Q_INVOKABLE void splitContent(const QString &fullText);
  Q_INVOKABLE void appendChunks(const QStringList &chunks);
  Q_INVOKABLE void clear();
  Q_INVOKABLE QVariantMap get(int index) const;

signals:
  void chunksChanged(const QVector<QString> &chunks);

private:
  QHash<int, QByteArray> m_roleNames; // 存储角色定义
  QStringList m_chunks;               // 存储分割后的文本块
  void handleComplexStructure(QString &text, int &currentPos);
  bool isValidNesting(const QString &htmlBlock);
};
///////////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////////////////

#endif // READER_H
