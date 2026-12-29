#include "Reader.h"

#include "src/MainWindow.h"

////////////////////////////////////////////////

////////////////////////////////////////////////////////

static int press_x;
static int press_y;
static int relea_x;
static int relea_y;

EpubReader *reader = nullptr;

Reader::Reader(QWidget *parent) : QDialog(parent) {
  strEndFlag = "<p align=center>-----" + tr("bottom") + "-----</p>";
  customCss = loadText(":/res/reader/main.css");
}

Reader::~Reader() {
  if (reader != nullptr) {
    delete reader;
    reader = nullptr;
  }
}

bool Reader::eventFilter(QObject *obj, QEvent *evn) {
  if (evn->type() == QEvent::KeyRelease) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);
    if (keyEvent->key() == Qt::Key_Back) {
    }
  }

  return QWidget::eventFilter(obj, evn);
}

void Reader::keyReleaseEvent(QKeyEvent *event) { Q_UNUSED(event); }

void Reader::btnOpen_clicked() {
  if (isAndroid) {
    m_Method->openFilePicker();
    return;
  }

  openfile =
      QFileDialog::getOpenFileName(this, tr("Knot"), "", tr("Txt Files (*.*)"));

  QFileInfo fi(openfile);
  if (!fi.exists())
    return;

#ifdef Q_OS_ANDROID
  openfile = m_Method->getRealPathFile(openfile);
#endif

  startOpenFile(openfile);
}

void Reader::setReaderStyle() { QColor textColor, baseColor; }

void Reader::startOpenFile(QString openfile) {
  if (isReport)
    return;

  openByMuPdf(openfile);
  return;

  //////////////////////////////////////////////////////////////////////////

  if (isAndroid) {
    closeMyPDF();
  }

  isEpubError = false;
  strShowMsg = "";
  strPercent = "";

  setReaderStyle();

  if (QFile(openfile).exists()) {
    isEBook = true;
    strTitle = "";
    catalogueFile = "";

    mw_one->ui->btnReader->setEnabled(false);

    QString bookName;

    QFileInfo fi(openfile);
    bookName = fi.fileName();

    ebookFile = openfile;
    strTitle =
        bookName + "    " + m_Method->getFileSize(QFile(ebookFile).size(), 2);

    mw_one->m_ReadTWThread->quit();
    mw_one->m_ReadTWThread->wait();

    if (!mw_one->initMain) {
      if (!fi.suffix().contains("pdf")) {
        QTimer::singleShot(100, this, []() { mw_one->showProgress(); });
      }
    }

    mw_one->myReadEBookThread->start();

  } else
    return;
}

void Reader::openFile(QString openfile) {
  qDebug() << "Starting to open files...";

  isOpen = false;
  oldOpfPath = strOpfPath;

  if (QFile(openfile).exists()) {
    QFileInfo fi(openfile);
    QString strSuffix0 = fi.suffix();
    QString strSuffix = strSuffix0.toLower();

    if (strSuffix != "epub" && strSuffix != "pdf" && strSuffix != "txt" &&
        strSuffix != "css" && strSuffix != "ini" && strSuffix != "md" &&
        strSuffix != "log" && strSuffix != "csv" && strSuffix != "tsv" &&
        strSuffix != "html" && strSuffix != "htm" && strSuffix != "xml" &&
        strSuffix != "json" && strSuffix != "yaml" && strSuffix != "yml" &&
        strSuffix != "rtf" && strSuffix != "c" && strSuffix != "cpp" &&
        strSuffix != "java" && strSuffix != "py" && strSuffix != "js" &&
        strSuffix != "php" && strSuffix != "go" && strSuffix != "rb" &&
        strSuffix != "hpp" && strSuffix != "mobi")
      return;

    if (strSuffix == "epub") {
      if (reader != nullptr) {
        delete reader;
        reader = nullptr;
      }

      reader = new EpubReader();
      if (!reader->open(openfile)) {
        return;
      }

      QString containerFile = "META-INF/container.xml";
      if (!reader->fileExists(containerFile)) {
        isEpub = false;
        isEpubError = true;
        qDebug() << "====== isEpub == false ======";
        return;
      }

      QString strFullPath;
      QByteArray containerXml = reader->readFile(containerFile);
      QStringList conList = readText(containerXml);
      for (int i = 0; i < conList.count(); i++) {
        QString str = conList.at(i);
        if (str.contains("full-path")) {
          QStringList list1 = str.split(" ");
          if (list1.count() > 0) {
            for (int j = 0; j < list1.count(); j++) {
              QString str1 = list1.at(j);
              if (str1.contains("full-path")) {
                QStringList list2 = str1.split("\"");
                if (list2.count() > 0) {
                  strFullPath = list2.at(1);
                }
              }
            }
          }
        }
      }

      qDebug() << "strFullPath=" << strFullPath;
      // "OEBPS/content.opf"
      QByteArray opfContent = reader->readFile(strFullPath);

      strOpfFile = strFullPath;
      QFileInfo fi(strOpfFile);
      strOpfPath = fi.path() + "/";
      if (strOpfPath == "./")
        strOpfPath = "";

      qDebug() << "containerXml=" << containerXml
               << "strOpfPath=" << strOpfPath;

      QStringList opfList = readText(opfContent);

      htmlFiles.clear();

      int opfCount = opfList.count();
      if (opfCount > 1) {
        for (int i = 0; i < opfCount; i++) {
          QString str0 = opfList.at(i);
          str0 = str0.trimmed();

          if (str0.contains("idref=") && str0.mid(0, 8) == "<itemref") {
            QString idref = get_idref(str0);

            QString qfile;
            qfile = strOpfPath + get_href(idref, opfList);
            htmlFiles.append(qfile);
          }
        }
      }

      if (htmlFiles.count() == 0) {
        isEpub = false;
        isEpubError = true;
        strOpfPath = oldOpfPath;
        qDebug() << "====== htmlFiles Count== 0 ======";
        return;
      } else {
        isEpub = true;
        isText = false;
        isPDF = false;

        ncx2html();

        QString str_cate = loadText(catalogueFile);
        StringToFile(str_cate, catalogueFile);
      }

    } else if (strSuffix == "pdf" || strSuffix == "mobi") {
      isPDF = true;
      isText = false;
      isEpub = false;

    } else { // txt file
      readTextList.clear();
      readTextList = readText(openfile);
      isText = true;
      isEpub = false;
      isPDF = false;
      sPos = 0;

      totallines = readTextList.count();
      totalPages = (totallines + baseLines - 1) / baseLines;
      currentPage = 0;
    }

    fileName = openfile;

    isOpen = true;

  } // end file exists
}

QString Reader::get_idref(QString str0) {
  QString idref;
  str0 = str0.trimmed();
  if (str0.contains("idref=") && str0.mid(0, 8) == "<itemref") {
    QString str1 = str0;

    str1 = str1.replace("<", "");
    str1 = str1.replace("/>", "");
    QStringList list = str1.split(" ");
    for (int i = 0; i < list.count(); i++) {
      QString str2 = list.at(i);
      if (str2.contains("idref=")) {
        str2 = str2.replace("idref=", "");
        str2 = str2.replace("\"", "");
        str2 = str2.trimmed();
        idref = str2;
        break;
      }
    }
  }

  return idref;
}

QString Reader::get_href(QString idref, QStringList opfList) {
  for (int i = 0; i < opfList.count(); i++) {
    QString str0 = opfList.at(i);
    str0 = str0.trimmed();
    if (str0.contains("href") && str0.contains(idref) &&
        str0.mid(0, 5) == "<item" && str0.contains("htm")) {
      QString str1;

      /* Method 1 */
      for (int j = 0; j < str0.length(); j++) {
        if (str0.mid(j, 6) == "href=\"") {
          for (int m = j + 6; m < str0.length(); m++) {
            if (str0.mid(m, 1) == "\"") {
              str1 = str0.mid(j + 6, m - j - 6);
              // qDebug() <<"id="<<idref<< "href=" << str1;
              return str1;
              break;
            }
          }
        }
      }

      break;
    }
  }

  return "";
}

void Reader::saveReader(QString BookmarkText, bool isSetBookmark) {
  QString endFile = iniDir + "bookini/" + currentBookName + ".ini";
  QSettings Reg(endFile, QSettings::IniFormat);

  QString bookmarkSn;
  if (isSetBookmark) {
    int countBookmark = Reg.value("/Bookmark/count", 0).toInt();
    countBookmark = countBookmark + 1;
    Reg.setValue("/Bookmark/count", countBookmark);
    bookmarkSn = QString::number(countBookmark - 1);
  }

  if (isText) {
    if (isSetBookmark) {
      Reg.setValue("/Bookmark/currentPage" + bookmarkSn, currentPage);
      Reg.setValue("/Bookmark/Name" + bookmarkSn, BookmarkText);
      Reg.setValue("/Bookmark/VPos" + bookmarkSn, getVPos());
      Reg.setValue("/Bookmark/isLandscape" + bookmarkSn, isLandscape);

    } else {
      Reg.setValue("/Reader/currentPage", currentPage);
    }
  }

  if (isEpub) {
    if (isSetBookmark) {
      Reg.setValue("/Bookmark/htmlIndex" + bookmarkSn, htmlIndex);
      Reg.setValue("/Bookmark/Name" + bookmarkSn, BookmarkText);
      Reg.setValue("/Bookmark/VPos" + bookmarkSn, getVPos());
      Reg.setValue("/Bookmark/isLandscape" + bookmarkSn, isLandscape);
    } else {
      Reg.setValue("/Reader/htmlIndex", htmlIndex);
      // dir
      Reg.setValue("/Reader/MainDirIndex", mainDirIndex);
    }
  }
  Reg.sync();

  if (!isSetBookmark) {
    // book list

    QString endFile = privateDir + "reader.ini";
    QSettings Reg1(endFile, QSettings::IniFormat);
    Reg1.setValue("/Reader/FileName", fileName);
    Reg1.setValue("/Reader/FontSize", readerFontSize);
    Reg1.setValue("/Reader/BookCount", bookList.count());
    for (int i = 0; i < bookList.count(); i++) {
      Reg1.setValue("/Reader/BookSn" + QString::number(i), bookList.at(i));
    }

    Reg1.sync();
  }
}

void Reader::initReader() {
  QSettings Reg(privateDir + "reader.ini", QSettings::IniFormat);

  readerStyle = Reg.value("/Reader/Style", "1").toString();
  scrollValue = Reg.value("/Reader/ScrollValue", "0.25").toReal();

  QFont font;
  int fsize = Reg.value("/Reader/FontSize", 18).toInt();
  readerFontSize = fsize;

  font.setPointSize(fsize);
  font.setLetterSpacing(QFont::AbsoluteSpacing, 2); // 字间距

  fileName = Reg.value("/Reader/FileName").toString();
  if (!QFile(fileName).exists() && isZH_CN)
    fileName = ":/res/reader/test.txt";

  isInitReader = true;

  if (isAndroid) {
    if (m_Method->getKeyType() == "defaultopen" &&
        m_Method->getExecDone() == "false")
      isInitReader = false;

    QFileInfo fi(fileName);
    if (fi.suffix().toLower() == "pdf") {
      isPDF = true;
    }
  }

  getBookList();
}

void Reader::getBookList() {
  QSettings Reg(privateDir + "reader.ini", QSettings::IniFormat);

  // book list
  int count = Reg.value("/Reader/BookCount", 0).toInt();
  bookList.clear();
  for (int i = 0; i < count; i++) {
    QString str = Reg.value("/Reader/BookSn" + QString::number(i)).toString();
    QStringList list = str.split("|");
    if (QFile(list.at(1)).exists())
      bookList.append(str);
  }

  if (!isAndroid) {
    qDebug() << "BookList=" << bookList;
  }
}

QString Reader::updateContent() {
  int start = currentPage * baseLines;
  int end = qMin(start + baseLines, totallines);
  QString content;
  for (int i = start; i < end; ++i) {
    content += readTextList.at(i) + "\n";
  }
  return content;
}

QStringList Reader::readText(QString textFile) {
  QStringList list, list1;

  if (QFile(textFile).exists()) {
    QFile file(textFile);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
      qDebug() << tr("Cannot read file %1:\n%2.")
                      .arg(QDir::toNativeSeparators(textFile),
                           file.errorString());
      return list1;
    }

    QByteArray data = file.readAll();
    file.close();

    QString text;

    text = m_Method->convertDataToUnicode(data);

    text.replace(">", ">\n");
    text.replace("<", "\n<");
    list = text.split("\n");

    // 使用索引遍历避免detach
    for (int i = 0; i < list.size(); ++i) {
      QString trimmed = list.at(i).trimmed();
      if (!trimmed.isEmpty()) {
        list1.append(trimmed);
      }
    }
  }

  return list1;
}

QStringList Reader::readText(QByteArray data) {
  QStringList list, list1;

  QString text;
  text = m_Method->convertDataToUnicode(data);

  text.replace(">", ">\n");
  text.replace("<", "\n<");
  list = text.split("\n");

  // 使用索引遍历避免detach
  for (int i = 0; i < list.size(); ++i) {
    QString trimmed = list.at(i).trimmed();
    if (!trimmed.isEmpty()) {
      list1.append(trimmed);
    }
  }

  return list1;
}

void Reader::closeEvent(QCloseEvent *event) { Q_UNUSED(event); }

void Reader::paintEvent(QPaintEvent *event) { Q_UNUSED(event); }

void Reader::PlainTextEditToFile(QPlainTextEdit *txtEdit, QString fileName) {
  QFile *file;
  file = new QFile;
  file->setFileName(fileName);
  bool ok = file->open(QIODevice::WriteOnly | QIODevice::Text);
  if (ok) {
    QTextStream out(file);
    out << txtEdit->toPlainText();
    file->close();
    delete file;
  } else
    qDebug() << "Write failure!" << fileName;
}

qreal Reader::getVPos() { return 0; }

qreal Reader::getVHeight() { return 0; }

void Reader::updateReaderProperty(int currentPage, int totalPages) {}

QString Reader::getNCX_File(QString path) {
  QDir *dir = new QDir(path);
  QStringList filter;
  filter << "*.ncx";
  dir->setNameFilters(filter);
  QList<QFileInfo> *fileInfo = new QList<QFileInfo>(dir->entryInfoList(filter));
  for (int i = 0; i < fileInfo->size(); i++) {
    if (fileInfo->at(i).exists()) {
      QString file = fileInfo->at(i).filePath();
      return file;
    }
  }
  return "";
}

void Reader::proceImg() {
  QString imgdir = strOpfPath + "Images";
  QDir dir0(imgdir);
  if (!dir0.exists())
    imgdir = strOpfPath + "images";
  QDir dir2(imgdir);
  if (!dir2.exists())
    imgdir = strOpfPath + "graphics";
  QDir dir1(imgdir);
  if (!dir1.exists())
    imgdir = strOpfPath;
  qDebug() << "Image Dir : " << imgdir;

  QDir *dir = new QDir(imgdir);
  QStringList filter;
  filter << "*.png"
         << "*.jpg"
         << "*.jpeg"
         << "*.bmp"
         << "*.svg";
  dir->setNameFilters(filter);
  QList<QFileInfo> *fileInfo = new QList<QFileInfo>(dir->entryInfoList(filter));
  for (int i = 0; i < fileInfo->size(); i++) {
    if (fileInfo->at(i).exists()) {
      QString file = fileInfo->at(i).filePath();
      QFileInfo fi(file);
      QString picFile = fi.path() + "/org-" + fi.fileName();
      QFile::copy(file, picFile);

      QImage img(file);
      double w, h;
      int new_w, new_h;
      w = img.width();
      h = img.height();
      double r = (double)w / h;
      if (w > mw_one->width() - 104 || file.contains("cover")) {
        new_w = mw_one->width() - 104;
        if (file.contains("cover"))
          new_w = mw_one->width() - 25;
        new_h = new_w / r;
        QPixmap pix;
        // pix = QPixmap::fromImage(img.scaled(new_w, new_h));
        pix = QPixmap::fromImage(img);
        pix = pix.scaled(new_w, new_h, Qt::KeepAspectRatio,
                         Qt::SmoothTransformation);
        pix.save(file);
      }
    }
  }

  QString strCover = getCoverPicFile(htmlFiles.at(0));
  qDebug() << "strCover=" << strCover << htmlFiles.at(0);
  if (QFile(strCover).exists()) {
    QImage img(strCover);
    double w, h;
    int new_w, new_h;
    w = img.width();
    h = img.height();
    double r = (double)w / h;
    new_w = mw_one->width() - 25;
    new_h = new_w / r;
    QPixmap pix;
    // pix = QPixmap::fromImage(img.scaled(new_w, new_h));
    pix = QPixmap::fromImage(img);
    pix =
        pix.scaled(new_w, new_h, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    pix.save(strCover);
  }
}

QString Reader::getUriRealPath(QString uripath) {
#ifdef Q_OS_ANDROID
  // 获取当前Activity实例
  QJniObject activity =
      QJniObject(QNativeInterface::QAndroidApplication::context());

  if (activity.isValid()) {
    // 将QString转换为jstring
    QJniObject javaUriPath = QJniObject::fromString(uripath);

    // 调用Java方法
    QJniObject result = activity.callMethod<jstring>(
        "getUriPath",                             // 方法名
        "(Ljava/lang/String;)Ljava/lang/String;", // 方法签名
        javaUriPath.object<jstring>()             // 参数
    );

    if (result.isValid()) {
      QString realPath = result.toString();
      qDebug() << "RealPath:" << realPath;
      return realPath;
    } else {
      qWarning() << "JNI call returned invalid object";
    }
  } else {
    qWarning() << "Failed to get Android activity";
  }
#endif

  return uripath;
}

void Reader::getReadList() {
  for (int i = 0; i < bookList.count(); i++) {
    QString str = bookList.at(i);
    QStringList list = str.split("|");
    if (!QFile(list.at(1)).exists()) {
      bookList.removeAt(i);
      i--;
    }
  }

  if (bookList.count() == 0)
    return;

  // m_Method->clearAllBakList(mw_one->ui->qwBookList);
  // m_Method->clearAllBakListQV(qvBookList);

  for (int i = 0; i < bookList.count(); i++) {
    QString str = bookList.at(i);
    QStringList listBooks = str.split("|");
    QString bookName = listBooks.at(0);
    QString bookPath = listBooks.at(1);
    QString suffix;
    if (bookName.contains(".txt", Qt::CaseInsensitive)) {
      suffix = "txt";
    } else if (bookName.contains(".epub", Qt::CaseInsensitive)) {
      suffix = "epub";
    } else if (bookName.contains(".pdf", Qt::CaseInsensitive)) {
      suffix = "pdf";
    } else
      suffix = "none";

    // m_Method->addItemToQW(mw_one->ui->qwBookList, bookName, bookPath, "",
    // suffix, 50); m_Method->addItemToQV(qvBookList, bookName, bookPath, "",
    // suffix, 50);
  }

  for (int i = 0; i < bookList.count(); i++) {
    QString str = bookList.at(i);
    QStringList listBooks = str.split("|");
    if (listBooks.at(1) == fileName) {
      // m_Method->setCurrentIndexFromQW(mw_one->ui->qwBookList, i);

      break;
    }
  }
}

void Reader::clearAllReaderRecords() {}

void Reader::clearReaderRecords(const QString &c_name) {
  QString file_ini = iniDir + "bookini/" + c_name + ".ini";
  if (!QFile::exists(file_ini)) {
    return;
  }

  if (QFile::remove(file_ini))
    qInfo() << "阅读记录已清除：" << file_ini;
}

QString Reader::getCoverPicFile(QString htmlFile) {
  QStringList list = readText(htmlFile);
  QString str0, str1;
  for (int i = 0; i < list.count(); i++) {
    str0 = list.at(i);
    str0 = str0.trimmed();
    // qDebug() << "str0=" << str0;
    str0 = str0.replace("<image", "<img");
    str0 = str0.replace("xlink:href=", "src=");
    if (str0.contains("<img") && str0.contains("src=")) {
      for (int j = 0; j < str0.length(); j++) {
        if (str0.mid(j, 5) == "src=\"") {
          for (int m = j + 5; m < str0.length(); m++) {
            if (str0.mid(m, 1) == "\"") {
              str1 = str0.mid(j + 5, m - j - 5);
              qDebug() << "img src=" << strOpfPath + str1;
              str1 = str1.replace("../", "");
              return strOpfPath + str1;
              break;
            }
          }
          break;
        }
      }
      break;
    }
  }
  return "";
}

// 拷贝文件夹：
bool Reader::copyDirectoryFiles(const QString &fromDir, const QString &toDir,
                                bool coverFileIfExist) {
  QDir sourceDir(fromDir);
  QDir targetDir(toDir);
  if (!targetDir.exists()) { /**< 如果目标目录不存在，则进行创建 */
    if (!targetDir.mkdir(targetDir.absolutePath()))
      return false;
  }

  QFileInfoList fileInfoList = sourceDir.entryInfoList();
  foreach (QFileInfo fileInfo, fileInfoList) {
    if (fileInfo.fileName() == "." || fileInfo.fileName() == "..")
      continue;

    if (fileInfo.isDir()) { /**< 当为目录时，递归的进行copy */
      if (!copyDirectoryFiles(fileInfo.filePath(),
                              targetDir.filePath(fileInfo.fileName()),
                              coverFileIfExist))
        return false;
    } else { /**< 当允许覆盖操作时，将旧文件进行删除操作 */
      if (coverFileIfExist && targetDir.exists(fileInfo.fileName())) {
        targetDir.remove(fileInfo.fileName());
      }

      /// 进行文件copy
      if (!QFile::copy(fileInfo.filePath(),
                       targetDir.filePath(fileInfo.fileName()))) {
        return false;
      }
    }
  }
  return true;
}

QString Reader::getNavFileInternalPath(const QByteArray &opfContent) {
  // 先将QByteArray转为QString（按UTF-8编码，EPUB标准编码）
  QString opfStr = QString::fromUtf8(opfContent);

  // 简单处理：直接查找包含 'id="nav"' 的item标签
  int navItemStart = opfStr.indexOf("=\"nav\"");
  if (navItemStart == -1) {
    qWarning() << "未找到id=\"nav\"的导航文件";
    return QString();
  }

  // 从item标签开始向前找href属性（简单字符串匹配）
  int itemStart = opfStr.lastIndexOf("<item", navItemStart);
  if (itemStart == -1) {
    qWarning() << "未找到包含id=\"nav\"的item标签";
    return QString();
  }

  // 从item标签内提取href的值
  int hrefStart = opfStr.indexOf("href=\"", itemStart);
  if (hrefStart == -1) {
    qWarning() << "id=\"nav\"的item标签中未找到href属性";
    return QString();
  }
  hrefStart += 6; // 跳过 "href=\""

  int hrefEnd = opfStr.indexOf("\"", hrefStart);
  if (hrefEnd == -1) {
    qWarning() << "href属性值格式错误";
    return QString();
  }

  // 提取href的值（导航文件相对路径）
  return opfStr.mid(hrefStart, hrefEnd - hrefStart);
}

QStringList Reader::ncx2html() {
  catalogueFile = privateDir + "catalogue.html";
  QStringList htmlList;
  ncxList.clear();
  bool isNCX = false;
  QString ncxFile = strOpfPath + "toc.ncx";
  QStringList epubFiles = reader->getAllFilePaths();
  for (int i = 0; i < epubFiles.count(); i++) {
    QString file = epubFiles.at(i);
    QString l_file = file.toLower();
    if (l_file.contains(".ncx")) {
      ncxFile = file;
      isNCX = true;
      qDebug() << "ncxFile=" << ncxFile;
      break;
    }
  }

  if (!isNCX) {
    QByteArray ba = reader->readFile(strOpfFile);
    QString nav = strOpfPath + getNavFileInternalPath(ba);
    qDebug() << "nav=" << nav;

    QByteArray nav_data = reader->readFile(nav);
    QList<TocItem> tocItems = parseTocFromNavFile(nav_data);

    for (int i = 0; i < tocItems.count(); i++) {
      qDebug() << tocItems.at(i).title << "====>>" << tocItems.at(i).href;
      ncxList.append(tocItems.at(i).title + "===" + strOpfPath +
                     tocItems.at(i).href);
    }

    strEpubTitle = getEpub3Title(strOpfFile);

    // debugPrintTocItems(tocItems, 0);

    return htmlList;
  }

  if (!reader->fileExists(ncxFile)) {
    return htmlList;
  }

  QPlainTextEdit *plain_edit = new QPlainTextEdit;
  plain_edit->appendPlainText("<html>");
  plain_edit->appendPlainText("<body>");
  plain_edit->appendPlainText("<style>.my-link {color: #336699;} </style>");

  QTextEdit *text_edit = new QTextEdit;
  QTextEdit *text_edit0 = new QTextEdit;

  QByteArray data = reader->readFile(ncxFile);
  QString strHtml0 = m_Method->convertDataToUnicode(data);

  strHtml0 = strHtml0.replace("　", " ");
  strHtml0 = strHtml0.replace("<", "\n<");
  strHtml0 = strHtml0.replace(">", ">\n");

  text_edit0->setPlainText(strHtml0);
  for (int i = 0; i < text_edit0->document()->lineCount(); i++) {
    QString str = getTextEditLineText(text_edit0, i);
    str = str.trimmed();
    if (str != "") {
      text_edit->append(str);
    }
  }

  QString strAuthor;
  for (int i = 0; i < text_edit->document()->lineCount(); i++) {
    QString str = getTextEditLineText(text_edit, i);
    str = str.trimmed();
    QString str0, str1, str2;
    bool isAdd = false;
    bool isAddTitle = false;

    if (str == "<docTitle>") {
      str0 = getTextEditLineText(text_edit, i + 2);
      str0 = str0.trimmed();
      strEpubTitle = str0;
      isAddTitle = true;
    }

    if (str == "<docAuthor>") {
      strAuthor = getTextEditLineText(text_edit, i + 2);
      strAuthor = strAuthor.trimmed();
    }

    if (isAddTitle) {
      plain_edit->appendPlainText("<div>");
      plain_edit->appendPlainText("<h3>" + str0 + "</h3>");
      plain_edit->appendPlainText("</div>");

      plain_edit->appendPlainText("<ul>");
    }

    if (str == "<navLabel>") {
      str1 = getTextEditLineText(text_edit, i + 2);
      str1 = str1.trimmed();

      str2 = getTextEditLineText(text_edit, i + 5);
      str2.replace("<content src=", "");
      str2.replace("/>", "");
      str2.replace("\"", "");
      str2 = str2.trimmed();

      if (!str1.contains("</")) {
        isAdd = true;
      }
    }

    if (isAdd) {
      // qDebug() << "ncx2html:" << str1 << str2;

      plain_edit->appendPlainText("<div>");
      plain_edit->appendPlainText("<li><a href=" + strOpfPath + str2 +
                                  " class=my-link >" + str1 + "</a></li>");
      plain_edit->appendPlainText("</div>");

      ncxList.append(str1 + "===" + strOpfPath + str2);

      QString str3 = str2;
      QStringList list3 = str3.split("#");
      if (list3.count() == 2) {
        str3 = list3.at(0);
      }
      if (!htmlList.contains(strOpfPath + str3)) {
        htmlList.append(strOpfPath + str3);
      }
    }
  }

  plain_edit->appendPlainText("</ul>");
  plain_edit->appendPlainText("</body>");
  plain_edit->appendPlainText("</html>");

  PlainTextEditToFile(plain_edit, catalogueFile);

  if (strEpubTitle != "") {
    if (strAuthor != "")
      strEpubTitle = strEpubTitle + " ( " + strAuthor + " ) ";

    qDebug() << "ncx title=" << strEpubTitle << "author=" << strAuthor;
  }

  return htmlList;
}

void Reader::setHtmlSkip(QString htmlFile, QString skipID) {}

QString Reader::getSkipText(QString htmlFile, QString skipID) {
  QStringList list = readText(htmlFile);
  QString hxHeight = "24";
  for (int i = 0; i < list.count(); i++) {
    QString item = list.at(i);
    if (item.contains(skipID)) {
      if (item.contains("h1"))
        hxHeight = "32";
      if (item.contains("h2"))
        hxHeight = "24";
      if (item.contains("h3"))
        hxHeight = "18";
      if (item.contains("h4"))
        hxHeight = "16";
      if (item.contains("h5"))
        hxHeight = "13";
      if (item.contains("h6"))
        hxHeight = "12";

      QStringList l0 = item.split(">");
      QString txt = l0.at(1);
      txt = txt.split(">").at(0);
      txt = txt.trimmed();

      if (txt == "") {
        item = list.at(i + 1);
        l0 = item.split(">");
        txt = l0.at(1);
        txt = txt.split("<").at(0);
        txt = txt.trimmed();
      }

      qDebug() << "skipID=" << skipID << "txt=" << txt << hxHeight;
      return txt + "===" + hxHeight;
      break;
    }
  }

  return "";
}

void Reader::removeBookList(int idx) {
  bookList.remove(idx);
  saveReader("", false);
}

void Reader::openBookByLocal() {
  QSettings Reg(privateDir + "choice_book.ini", QSettings::IniFormat);

  QString file = Reg.value("book/file", "").toString();
  QString type = Reg.value("book/type", "filepicker").toString();
  if (QFile::exists(file)) {
    if (type == "defaultopen") {
      mw_one->m_ReceiveShare->closeAllChildWindows();

      m_Method->Sleep(100);

      mw_one->m_ReceiveShare->bringAppToForeground();

      QTimer::singleShot(1000, this,
                         [this, file]() { m_Reader->startOpenFile(file); });
    } else
      m_Reader->startOpenFile(file);
  }
}

void Reader::openByMuPdf(const QString &bookfile) {
  fileName = bookfile;
  for (int i = 0; i < bookList.count(); i++) {
    QString str = bookList.at(i);
    if (str.contains(fileName)) {
      bookList.removeAt(i);
      break;
    }
  }

  QFileInfo fi(bookfile);
  QString bookName = fi.fileName();
  currentBookName = sanitizeFileName(bookName);
  strTitle =
      bookName + "    " + m_Method->getFileSize(QFile(bookfile).size(), 2);
  bookList.insert(0, strTitle + "|" + fileName + "|" + currentBookName);

  saveReader("", false);

  openMyPDF(fileName);
}

void Reader::readBookDone() {
  if (isEpubError) {
    mw_one->ui->btnReader->setEnabled(true);

    mw_one->safeCloseProgress();

    showInfo("Knot", tr("The EPUB file was opened with an error."));

    if (!isText) {
      if (htmlFiles.count() > 0)
        isEpub = true;
    }
    return;
  }

  QFileInfo fi(fileName);
  QString epubName = strEpubTitle;
  QString name_l = epubName.toLower();
  if (epubName == "" || name_l.contains("unknown"))
    epubName = fi.baseName();
  if (isEpub)
    currentBookName = epubName;
  else
    currentBookName = fi.baseName();

  const int MAX_BASIC_FILENAME_LENGTH = 250;
  if (currentBookName.length() > MAX_BASIC_FILENAME_LENGTH) {
    currentBookName = currentBookName.left(MAX_BASIC_FILENAME_LENGTH);
  }
  QString extName = fi.suffix();
  currentBookName = currentBookName + "_" + extName;

  // 依次替换所有禁止的特殊字符为空字符串
  currentBookName.replace("\\", "");
  currentBookName.replace("/", "");
  currentBookName.replace(":", "");
  currentBookName.replace("*", "");
  currentBookName.replace("?", "");
  currentBookName.replace("\"", "");
  currentBookName.replace("<", "");
  currentBookName.replace(">", "");
  currentBookName.replace("|", "");

  for (int i = 0; i < bookList.count(); i++) {
    QString str = bookList.at(i);
    if (str.contains(fileName)) {
      bookList.removeAt(i);
      break;
    }
  }
  bookList.insert(0, strTitle + "|" + fileName + "|" + currentBookName);

  if (isText || isEpub) {
    strShowMsg = "Read  EBook End...";

    mw_one->ui->frameMain->hide();

    if (isEpub) {
      openMyPDF(fileName);
    }

    if (isText) {
      openMyPDF(fileName);
    }
  }

  if (isPDF) {
    qDebug() << "===Read Pdf... ..." << fileName;

#ifdef Q_OS_ANDROID

    if (!mw_one->initMain) {
      mw_one->ui->frameMain->hide();

      QTimer::singleShot(100, this, [this]() { openMyPDF(fileName); });
    }

#endif
  }

  saveReader("", false);

  mw_one->on_DelayCloseProgressBar();

  if (!isInitReader) {
    if (!isPDF) {
      while (!mw_one->ui->btnReader->isEnabled()) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
        QThread::msleep(1);
      }

      setDefaultOpen("none");
    }
  } else
    isInitReader = false;

  qDebug() << "read book done...";
}

void Reader::ContinueReading() {
  while (!mw_one->ui->btnReader->isEnabled()) {
    QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
    QThread::msleep(1);
  }

  m_Reader->openReader();
}

bool Reader::eventFilterReader(QObject *watch, QEvent *evn) {
  return QWidget::eventFilter(watch, evn);
}

bool Reader::getDefaultOpen() {
  QSettings Reg(privateDir + "choice_book.ini", QSettings::IniFormat);

  QString type = Reg.value("book/type", "filepicker").toString();
  if (type == "defaultopen")
    return true;
  else
    return false;
}

void Reader::setDefaultOpen(QString value) {
  QSettings Reg(privateDir + "choice_book.ini", QSettings::IniFormat);

  Reg.setValue("book/type", value);
}

///////////////////////////////////////////////////////////////////////////////////
// TextChunkModel
///////////////////////////////////////////////////////////////////////////////////

// 1：正确初始化
TextChunkModel::TextChunkModel(QObject *parent) : QAbstractListModel(parent) {
  // 初始化角色名
  m_roleNames[TextRole] = "text";
}

void TextChunkModel::splitContent(const QString &fullText) {
  beginResetModel();
  m_chunks.clear();
  m_chunks.append(fullText);
  endResetModel();

  return;

  // 扩展正则表达式匹配范围
  static QRegularExpression regex(
      R"((</?([a-zA-Z]+)[^>]*>)(.*?)(?=</?\2[^>]*>|$))", // 匹配完整标签结构
      QRegularExpression::CaseInsensitiveOption |
          QRegularExpression::DotMatchesEverythingOption |
          QRegularExpression::UseUnicodePropertiesOption);

  // 分阶段处理策略
  QString remainingText = fullText;
  int lastPos = 0;

  // 第一阶段：匹配完整标签块
  QRegularExpressionMatchIterator it = regex.globalMatch(remainingText);
  while (it.hasNext()) {
    QRegularExpressionMatch match = it.next();
    QString fullTagBlock = match.captured(0);

    // 验证嵌套层级
    if (isValidNesting(fullTagBlock)) {
      m_chunks.append(fullTagBlock);
      lastPos = match.capturedEnd();
    } else {
      // 处理异常情况
      handleComplexStructure(remainingText, lastPos);
    }
  }

  // 第二阶段：处理剩余文本
  if (lastPos < remainingText.length()) {
    QString remaining = remainingText.mid(lastPos);
    if (!remaining.trimmed().isEmpty()) {
      m_chunks.append(remaining);
    }
  }

  endResetModel();
}

// 辅助方法：验证标签嵌套有效性
bool TextChunkModel::isValidNesting(const QString &htmlBlock) {
  QStack<QString> tagStack;
  QRegularExpression tagRegex(R"(<(/?)([a-zA-Z]+)[^>]*>)");

  QRegularExpressionMatchIterator it = tagRegex.globalMatch(htmlBlock);
  while (it.hasNext()) {
    QRegularExpressionMatch match = it.next();
    QString tagName = match.captured(2).toLower();
    if (match.captured(1).isEmpty()) { // 开始标签
      tagStack.push(tagName);
    } else { // 结束标签
      if (tagStack.isEmpty() || tagStack.pop() != tagName) {
        return false;
      }
    }
  }
  return tagStack.isEmpty();
}

// 处理复杂结构（递归实现）
void TextChunkModel::handleComplexStructure(QString &text, int &currentPos) {
  QRegularExpression deepRegex(R"(<(div|section|article)\b[^>]*>)",
                               QRegularExpression::CaseInsensitiveOption);
  QRegularExpressionMatch match = deepRegex.match(text, currentPos);

  if (match.hasMatch()) {
    QString containerTag = match.captured(1);
    QString endTag = QString("</%1>").arg(containerTag);

    int start = match.capturedStart();
    int end = text.indexOf(endTag, match.capturedEnd());

    if (end != -1) {
      m_chunks.append(text.mid(start, end - start + endTag.length()));
      currentPos = end + endTag.length();
    }
  }
}

// 3：完善角色定义
QHash<int, QByteArray> TextChunkModel::roleNames() const {
  return {
      {TextRole, "text"},          // 自定义角色
      {Qt::DisplayRole, "display"} // 保留默认角色
  };
}

// 4：正确实现数据访问
QVariant TextChunkModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() >= m_chunks.size())
    return QVariant();

  if (role == TextRole || role == Qt::DisplayRole)
    return m_chunks.at(index.row());

  return QVariant();
}

// 5：正确清空数据
void TextChunkModel::clear() {
  beginResetModel();
  m_chunks.clear();
  endResetModel();
}

// 6：正确实现追加方法
void TextChunkModel::appendChunks(const QStringList &chunks) {
  if (chunks.isEmpty())
    return;

  beginInsertRows(QModelIndex(), m_chunks.size(),
                  m_chunks.size() + chunks.size() - 1);
  m_chunks.append(chunks);
  endInsertRows();
}

int TextChunkModel::rowCount(const QModelIndex &parent) const {
  return parent.isValid() ? 0 : m_chunks.size();
}

QVariantMap TextChunkModel::get(int index) const {
  QVariantMap result;

  // 检查索引是否有效
  if (index < 0 || index >= m_chunks.size()) {
    qWarning() << "Invalid index:" << index;
    return result; // 返回空对象
  }

  // 通过角色名填充数据（需与 roleNames() 中的定义一致）
  result["text"] = m_chunks.at(index); // 文本数据存储在 m_chunks

  return result;
}

//////////////////////////////////////////////////////////////////////////////////////

// 解析nav文件内容，生成目录结构
QList<TocItem> Reader::parseTocFromNavFile(const QByteArray &navContent) {
  QList<TocItem> tocItems; // 最终的目录列表
  QXmlStreamReader reader(navContent);

  // 解析XML，查找目录容器
  while (!reader.atEnd() && !reader.hasError()) {
    QXmlStreamReader::TokenType token = reader.readNext();

    // 1. 定位到目录根容器 <nav epub:type="toc">
    if (token == QXmlStreamReader::StartElement) {
      // 修正：QStringView -> QString 比较
      if (reader.name().toString() == "nav") { // 此处添加.toString()
        // 检查是否为目录容器（epub:type="toc"）
        QXmlStreamAttributes attrs = reader.attributes();
        QString epubType = attrs.value("epub:type").toString();
        if (epubType == "toc") {
          //  进入容器后，解析内部的列表结构
          tocItems = parseOlElement(reader);
          break; // 解析完目录后退出
        }
      }
    }
  }

  // 处理解析错误
  if (reader.hasError()) {
    qWarning() << "解析目录失败：" << reader.errorString();
  } else if (tocItems.isEmpty()) {
    qWarning() << "未在nav文件中找到有效的目录结构（<nav epub:type=\"toc\">）";
  }

  return tocItems;
}

// 递归解析 <ol> 元素（提取章节列表）
QList<TocItem> Reader::parseOlElement(QXmlStreamReader &reader) {
  QList<TocItem> items;

  while (!reader.atEnd() && !reader.hasError()) {
    QXmlStreamReader::TokenType token = reader.readNext();

    // 遇到 </ol> 则结束当前层级解析（修正比较）
    if (token == QXmlStreamReader::EndElement &&
        reader.name().toString() == "ol") { // 此处添加.toString()
      break;
    }

    // 解析每个列表项 <li>（修正比较）
    if (token == QXmlStreamReader::StartElement &&
        reader.name().toString() == "li") {  // 此处添加.toString()
      TocItem item = parseLiElement(reader); // 解析单个章节
      if (!item.title.isEmpty()) {
        items.append(item);
      }
    }
  }

  return items;
}

// 解析 <li> 元素（提取单个章节的标题、链接和子章节）
TocItem Reader::parseLiElement(QXmlStreamReader &reader) {
  TocItem item;

  while (!reader.atEnd() && !reader.hasError()) {
    QXmlStreamReader::TokenType token = reader.readNext();

    // 遇到 </li> 则结束当前章节解析（修正比较）
    if (token == QXmlStreamReader::EndElement &&
        reader.name().toString() == "li") { // 此处添加.toString()
      break;
    }

    // 解析章节链接 <a> 标签（标题和href）（修正比较）
    if (token == QXmlStreamReader::StartElement &&
        reader.name().toString() == "a") { // 此处添加.toString()
      // 提取链接（href属性）
      QXmlStreamAttributes attrs = reader.attributes();
      item.href = attrs.value("href").toString();

      // 提取标题（<a>标签内的文本）
      if (reader.readNext() == QXmlStreamReader::Characters) {
        item.title = reader.text().toString().trimmed(); // 去除首尾空格
      }
    }

    // 解析子章节（嵌套的 <ol> 元素）（修正比较）
    if (token == QXmlStreamReader::StartElement &&
        reader.name().toString() == "ol") {     // 此处添加.toString()
      item.childItems = parseOlElement(reader); // 递归解析子章节
    }
  }

  return item;
}

// 递归打印目录项（辅助函数）
void Reader::debugPrintTocItems(const QList<TocItem> &tocItems, int level) {
  // 层级缩进（每级缩进4个空格，方便区分层级）
  QString indent(level * 4, ' ');

  for (const TocItem &item : tocItems) {
    // 打印当前目录项的标题和链接
    qDebug() << indent << "标题：" << item.title << "，链接：" << item.href;

    // 递归打印子目录（层级+1）
    if (!item.childItems.isEmpty()) {
      debugPrintTocItems(item.childItems, level + 1);
    }
  }
}

QString Reader::getEpub3Title(const QString &opfFile) {
  // 读取OPF文件内容
  QByteArray opfContent = reader->readFile(opfFile);

  // 检查文件内容是否读取成功
  if (opfContent.isEmpty()) {
    qWarning() << "无法读取OPF文件内容:" << opfFile;
    return QString();
  }

  // 创建XML解析器（注意：直接使用QByteArray作为参数，无需取地址）
  QXmlStreamReader xml(opfContent);

  // 解析XML内容
  while (!xml.atEnd() && !xml.hasError()) {
    // 读取下一个元素
    QXmlStreamReader::TokenType token = xml.readNext();

    // 只处理开始元素
    if (token == QXmlStreamReader::StartElement) {
      // 检查是否是dc:title元素
      if (isDcTitleElement(xml)) {
        // 读取元素文本内容（包含所有子节点文本）
        QString title =
            xml.readElementText(QXmlStreamReader::IncludeChildElements);
        return title;
      }
    }
  }

  // 检查是否有解析错误
  if (xml.hasError()) {
    qWarning() << "XML解析错误:" << xml.errorString()
               << "位置:" << xml.lineNumber() << "行," << xml.columnNumber()
               << "列";
  } else {
    qWarning() << "在OPF文件中未找到dc:title元素";
  }

  return QString();
}

// 判断 XML 当前节点是不是 DC 标准的 <dc:title> 标题节点
bool Reader::isDcTitleElement(const QXmlStreamReader &xml) {
  using namespace Qt::StringLiterals;
  const QStringView dcNamespace = u"http://purl.org/dc/elements/1.1/"_s;
  return xml.name() == u"title"_s && xml.namespaceUri() == dcNamespace;
}

QString Reader::getReadTotalTime() {
  endDateTime = QDateTime::currentDateTime();
  qint64 seconds = startDateTime.secsTo(endDateTime);
  double hours = qMax(0.0, seconds / 3600.0);
  writeTotalHours(totalHours + hours);
  QString display = QString::number(totalHours + hours, 'f', 1);
  return display;
}

void Reader::closeReader() {
  QString time = getReadTotalTime();
  qDebug() << "getReadTotalTime=" << time;

  saveReader("", false);

  if (isAndroid) {
    openReadListWindow(bookList);
  } else {

    getReadList();
  }
}

void Reader::closeReadList() {
  m_Method->openMainEntranceWindow();
  m_Method->refreshMainEntranceCards();
}

void Reader::openReader() {
  startDateTime = QDateTime::currentDateTime();
  totalHours = readTotalHours();

  if (!isGpsRun)
    keepScreenOn();

  initTTS();

  if (isAndroid) {
    openReadListWindow(bookList);
  } else {
    mw_one->ui->frameMain->hide();

    getReadList();
  }
}

double Reader::readTotalHours() {
  QString path = iniDir + "reader.json";
  QFile file(path);
  if (!file.exists())
    return 0.0;

  if (!file.open(QIODevice::ReadOnly))
    return 0.0;

  QByteArray data = file.readAll();
  file.close();

  QJsonDocument doc = QJsonDocument::fromJson(data);
  if (doc.isNull())
    return 0.0;

  QJsonObject obj = doc.object();
  return obj.value("totalHours").toDouble(0.0);
}

bool Reader::writeTotalHours(double value) {
  QString path = iniDir + "reader.json";
  QJsonObject obj;
  obj.insert("totalHours", value);

  QJsonDocument doc(obj);

  QFile file(path);
  if (!file.open(QIODevice::WriteOnly))
    return false;

  file.write(doc.toJson(QJsonDocument::Indented));
  file.close();
  return true;
}

void Reader::showTextFun() {}

void Reader::showBookPageNext() {}

void Reader::showBookPageUp() {}

void Reader::closeBookPage() {}

void Reader::modifyText2(int currentIndex, const QString &text) {}

void Reader::keepScreenOn() {
#ifdef Q_OS_ANDROID
  // 获取当前 Android Activity
  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  if (activity.isValid()) {
    QJniObject::callStaticMethod<void>(
        "com/x/MyActivity",          // Java 类路径（注意用 / 代替 .）
        "keepScreenOn",              // 方法名
        "(Landroid/app/Activity;)V", // 方法签名
        activity.object<jobject>());
  } else {
    qWarning() << "keepScreenOn: activity is invalid";
  }
#endif
}

void Reader::cancelKeepScreenOn() {
#ifdef Q_OS_ANDROID

  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  if (activity.isValid()) {
    QJniObject::callStaticMethod<void>("com/x/MyActivity", "cancelKeepScreenOn",
                                       "(Landroid/app/Activity;)V",
                                       activity.object<jobject>());
  } else {
    qWarning() << "cancelKeepScreenOn: activity is invalid";
  }

#endif
}

QString Reader::sanitizeFileName(const QString &name) {
  // 1. 获取当前操作系统的所有非法文件名字符
  // Qt 内部已处理 Windows/Android/Linux/macOS 的差异
  QString illegalChars =
      QDir::separator() == '/'
          ? QStringLiteral("[/\\0]")              // Unix-like: 仅 / 和 \0
          : QStringLiteral("[<>:\"/\\\\|?*\\0]"); // Windows: 完整非法集

  // 2. 一行替换 + 去首尾空白点
  QString safe = name;
  safe.replace(QRegularExpression(illegalChars), QStringLiteral("_"));

  // 去除首尾的空白和点号（防止生成 ".json"）
  while (!safe.isEmpty() && (safe.front() == ' ' || safe.front() == '.'))
    safe.removeFirst();
  while (!safe.isEmpty() && (safe.back() == ' ' || safe.back() == '.'))
    safe.removeLast();

  return safe.isEmpty() ? QStringLiteral("unnamed_note") : safe;
}
