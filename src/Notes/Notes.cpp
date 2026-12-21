#include "Notes/Notes.h"

#include "TextMatchDelegate.h"
#include "UpdateJson.h"
#include "cmark-gfm-core-extensions.h"
#include "cmark_wrapper.h"
#include "defines.h"
#include "src/MainWindow.h"
#include "subscript.h"
#include "superscript.h"

static QAtomicInt n_Files = 0;

Notes::Notes(QWidget *parent) : QDialog(parent), ui(new Ui::Notes) {
  ui->setupUi(this);

  QString old_file = privateDir + "notes_counter.json";
  QString new_file = iniDir + "config/notes_counter.json";
  if (!QFile::exists(new_file)) {
    QDir targetDir(QFileInfo(new_file).absolutePath());
    if (!targetDir.exists()) {
      targetDir.mkpath(".");
    }
    QFile::copy(old_file, new_file);
  }

  m_NoteManager = new NoteManager();

  ui->listSearchResults->setItemDelegate(new TextMatchDelegate(this));

  initEditor();
  init_md();

  QString path = iniDir + "memo/";
  QDir dir(path);
  if (!dir.exists())
    dir.mkdir(path);
  htmlFileName = iniDir + "memo.html";

  this->installEventFilter(this);
  this->setModal(true);
  this->layout()->setContentsMargins(5, 5, 5, 5);
  ui->frameEdit->layout()->setContentsMargins(0, 0, 0, 0);

  ui->editQuestion->installEventFilter(this);
  ui->editQuestion->viewport()->installEventFilter(this);

  ui->progQA->setRange(0, 100);
  ui->progQA->setValue(0);

  timerEditNote = new QTimer(this);
  connect(timerEditNote, SIGNAL(timeout()), this, SLOT(on_editNote()));

  ui->btnColor->hide();
  ui->lblCount->hide();
  ui->editFind->setMinimumWidth(65);
  if (isLocalAIModel)
    ui->btnAILink->show();
  else
    ui->btnAILink->hide();

  m_Method->set_ToolButtonStyle(this);

  ui->lblNoteImage->setFixedHeight(100);
  ui->lblNoteImage->setFixedWidth(100);

  // 预编译 Markdown 图片正则
  m_imgRegex = QRegularExpression(R"(!\[[^\]]*\]\(([^)]+)\))");
  // 匹配 [任意文本](memo/xxx.md) 格式，排除 ! 开头的图片语法
  m_linkRegex = QRegularExpression(R"((?<!!)\[([^\]]*)\]\(([^)]+\.md)\))");

  // Ctrl+F 快捷键
  QShortcut *shortcut1 = new QShortcut(QKeySequence("Ctrl+F"), this);
  connect(shortcut1, &QShortcut::activated, this, [this]() {
    ui->editFind->setFocus();
    ui->editFind->selectAll();
  });

  // 清理旧备份
  QDir memoDir(iniDir + "memo/");
  memoDir.setNameFilters(QStringList() << "*.md.bak" << "*.json.bak");
  foreach (const QString &bakFile, memoDir.entryList()) {
    memoDir.remove(bakFile);
  }

  resetEditorPos();
}

Notes::~Notes() {
  delete m_NoteManager;
  delete ui;
}

void Notes::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);
  if (!m_initialized) {
    int btn_h = ui->btnNext->height();
    ui->btnDone->setFixedSize(btn_h, btn_h);
    ui->btnView->setFixedSize(btn_h, btn_h);

#ifndef Q_OS_ANDROID
    QFont font = mw_one->font();
    m_EditSource->setFont(font);

#endif

    m_initialized = true;
  }
}

void Notes::init() {
  if (isDark) {
    ui->editAnswer->verticalScrollBar()->setStyleSheet(
        m_Method->darkScrollbarStyle);
    ui->editQuestion->verticalScrollBar()->setStyleSheet(
        m_Method->darkScrollbarStyle);
  } else {
    ui->editAnswer->verticalScrollBar()->setStyleSheet(
        m_Method->lightScrollbarStyle);
    ui->editQuestion->verticalScrollBar()->setStyleSheet(
        m_Method->lightScrollbarStyle);
  }
}

void Notes::wheelEvent(QWheelEvent *e) { Q_UNUSED(e); }
void Notes::keyReleaseEvent(QKeyEvent *event) { event->accept(); }
void Notes::editVSBarValueChanged() {}
void Notes::resizeEvent(QResizeEvent *event) { Q_UNUSED(event); }

bool Notes::eventFilter(QObject *obj, QEvent *evn) {
  QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);
  if (evn->type() == QEvent::KeyRelease) {
    if (keyEvent->key() == Qt::Key_Back) {
    }
  }

  if (evn->type() == QEvent::KeyPress) {
    if (keyEvent->key() == Qt::Key_Escape) {
      close();
      evn->accept();
    }
  }

  if (obj == ui->editQuestion && evn->type() == QEvent::KeyPress) {
    const bool shiftPressed = keyEvent->modifiers() & Qt::ShiftModifier;

    if (keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter) {
      if (!shiftPressed) {
        // 单纯回车提交问题
        qInfo() << "笔记问答回车键按下...";
        ui->btnQuestion->click();
        evn->accept();
        return true; // 拦截事件，阻止编辑器换行
      }
      // Shift + Enter：放行事件，允许换行，不return true
    }
  }

#ifndef Q_OS_ANDROID
  if (obj == m_EditSource) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);

    // Ctrl+F 处理
    if (keyEvent->matches(QKeySequence::Find)) {
      QString text;

      // 获取选中区间的字节长度（不含终止符）
      int selLen = m_EditSource->send(SCI_GETSELTEXT, 0, 0);
      if (selLen > 0) {
        QByteArray buf(selLen, '\0');
        // SCI_GETSELTEXT 返回实际写入字节数（不含 \0），第二个参数是缓冲区指针
        m_EditSource->send(SCI_GETSELTEXT, 0,
                           reinterpret_cast<sptr_t>(buf.data()));
        text = QString::fromUtf8(buf);
      } else {
        QString text; // 无选中内容
      }

      if (!text.isEmpty()) {
        ui->editFind->setText(text);
        ui->editFind->setFocus();
      }
      keyEvent->accept();
      return true; // 事件过滤器返回true = 拦截事件
    }

    if (evn->type() == QEvent::KeyPress) {
      if (keyEvent->key() != Qt::Key_Back) {
      }
    }
  }

  if (obj == m_EditSource->viewport()) {
    if (evn->type() == QEvent::MouseButtonPress) {
    }
  }
#endif

  return QWidget::eventFilter(obj, evn);
}

void Notes::closeEvent(QCloseEvent *event) {
  Q_UNUSED(event);

  isBtnAILinkClicked = false;

  saveEditorState(currentMDFile);

#ifndef Q_OS_ANDROID

  newText = getFullText().trimmed();
#endif

  m_Method->Sleep(100);

  if (isTextChange) {
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, tr("Notes"), tr("Do you want to save the notes?"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::Yes // 默认选中 Yes
    );

    if (reply == QMessageBox::Yes) {
      saveMDFile();
    }
  }

  if (isSetNewNoteTitle()) {
    TitleGenerator generator;
    new_title = generator.genNewTitle(newText);

    int idx = m_NotesList->getNoteListOrgIndex();
    if (idx == -1)
      idx = 0;
    m_NotesList->renameNote(new_title, idx);
  }
}

void Notes::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event);
  return;
}

void Notes::openEditUI() {
  qInfo() << "currentMDFile=" << currentMDFile
          << m_Notes->m_NoteManager->getNoteTitle(currentMDFile);

  if (!isAndroid) {
    if (!QFile::exists(currentMDFile)) {
      QMessageBox::information(mw_one, appName,
                               tr("The note file does not exist."));

      return;
    }
  }

  oldText = loadText(currentMDFile);

  setNotesCounter();

  if (isAndroid) {
    m_Method->setMDFile(currentMDFile);
    m_Method->setTempSwapStr(m_NoteManager->getJsonData());
    openAndroidNoteEditor();

    return;
  }

#ifndef Q_OS_ANDROID

  init();

  m_EditSource->send(SCI_SETWRAPMODE, SC_WRAP_NONE, 0);

  // ✅ 加载前：只设字号，遍历所有 style（不碰颜色/字体名）
  for (int s = 0; s <= STYLE_MAX; ++s)
    m_EditSource->send(SCI_STYLESETSIZE, s, defaultFontSize);

  QByteArray utf8Data = oldText.toUtf8();
  qInfo() << "UTF8 length:" << utf8Data.size()
          << "first bytes:" << utf8Data.left(20).toHex();
  m_EditSource->send(SCI_CLEARALL, 0, 0);
  m_EditSource->send(SCI_ADDTEXT, utf8Data.size(),
                     reinterpret_cast<sptr_t>(utf8Data.constData()));

  m_EditSource->send(SCI_SETWRAPMODE, SC_WRAP_WORD, 0);

  if (isLocalAIModel)
    ui->btnAILink->show();
  else
    ui->btnAILink->hide();

  QTimer::singleShot(100, this,
                     [this]() { restoreEditorState(currentMDFile); });

  isTextChange = false;

  if (mw_one->isOpenSearchResult) {
    QString findText = mw_one->mySearchText;
    if (findText.length() > 0) {
      m_EditSource->send(SCI_SETANCHOR, 0, 0);
      m_EditSource->send(SCI_SETCURRENTPOS, 0, 0);

      ui->editFind->setText("");
      ui->editFind->setText(findText);
      on_btnNext_clicked();
    }

    mw_one->isOpenSearchResult = false;
  }

  setWindowTitle(m_Notes->m_NoteManager->getNoteTitle(currentMDFile));
  show();

#endif
}

void Notes::previewNote() {
  if (!QFile::exists(currentMDFile))
    return;

  if (!isAndroid)
    mw_one->showProgress();

  QString title = m_NoteManager->getNoteTitle(currentMDFile);

  QFuture<void> future = QtConcurrent::run([=]() {
    // m_NotesList->refreshRecentOpen();
    // m_NotesList->saveRecentOpen();
    MD2Html(currentMDFile);
  });

  // 使用 QFutureWatcher 监控进度
  QFutureWatcher<void> *watcher = new QFutureWatcher<void>(this);
  connect(watcher, &QFutureWatcher<void>::finished, this, [=]() {
    mw_one->safeCloseProgress();

    m_NotesList->moveToFirst();

    if (isAndroid) {
      m_Method->setMDTitle(title);
      oldText = loadText(currentMDFile);
      m_Method->setMDFile(currentMDFile);
      // openMDWindow();

      openLocalHtmlFileInAndroid();

    } else {
      openBrowserOnce(htmlFileName);
    }

    setNotesCounter();

    qDebug() << "Preview note completed";
    watcher->deleteLater();
  });
  watcher->setFuture(future);
}

//===========================================================
// 检查是否需要清理 + 自动更新下次清理日期（二合一）
// 返回：true=需要清理  false=不需要
//===========================================================
bool Notes::checkAndUpdateCleanDate() {
  QSettings cfg(iniDir + "config.ini", QSettings::IniFormat);
  QDate today = QDate::currentDate();

  QString lastDateStr = cfg.value("Clean/LastCleanDate", "").toString();
  QDate lastClean = QDate::fromString(lastDateStr, "yyyyMMdd");

  // 无记录/无效日期 → 初始化，不清理
  if (!lastClean.isValid()) {
    cfg.setValue("Clean/LastCleanDate", today.toString("yyyyMMdd"));
    cfg.sync();
    return false;
  }

  QDate nextClean = lastClean.addDays(90);
  bool needClean = (today >= nextClean);

  // 需要清理 → 立即更新日期
  if (needClean) {
    cfg.setValue("Clean/LastCleanDate", today.toString("yyyyMMdd"));
    cfg.sync();
  }

  if (needClean)
    buildCleanFileList();

  return needClean;
}

//===========================================================
// 构建自动清理列表（追加模式，不清空原有列表）
// 传统at(i)遍历，无clazy警告，最安全
//===========================================================
void Notes::buildCleanFileList() {
  QDate today = QDate::currentDate();
  // 匹配开头 14 位数字，提取前 8 位日期数字
  QRegularExpression reg("^(\\d{8})\\d{6}_");

  // 传统下标遍历，无detach，无clazy警告
  int count = orgRemoteFiles.size();
  for (int i = 0; i < count; ++i) {
    const QString &fullPath = orgRemoteFiles.at(i);

    // 跳过包含 mainnotes / todo 的备份文件（永不删除）
    if (fullPath.contains("mainnotes") || fullPath.contains("todo")) {
      continue;
    }

    bool istest = false;
    if (istest) {
      // test
      if (i == 0) {
        needDelWebDAVFiles.append(fullPath);
        qDebug() << "测试自动清理服务器文件：" << fullPath;
      }
    }

    // 提取日期
    QRegularExpressionMatch match = reg.match(fullPath);
    if (!match.hasMatch())
      continue;

    QDate fileDate = QDate::fromString(match.captured(1), "yyyyMMdd");
    if (!fileDate.isValid())
      continue;

    // ==============================
    // ✅ 新安全策略：只删除超过 60 天的旧文件
    // ✅ 90 天触发一次清理
    // ✅ 保留最近 30 天，给足多端同步时间
    if (fileDate.daysTo(today) > 60) {
      needDelWebDAVFiles.append(fullPath);
    }
  }
}

void Notes::init_all_notes() {
  m_NotesList->initAllFromJson();

  QString dirPath = iniDir + "memo";
  MyAllNotes = findMarkdownFilesToSort(dirPath);

  MyNoteRecycle = m_NotesList->getRecycleNoteFiles();
  MyAllNotes.removeIf(
      [](const QString &f) { return MyNoteRecycle.contains(f); });

  // 以 MyAllNotes（全局唯一）为准，同步/去重 m_NoteManager
  m_Notes->m_NoteManager->pruneToFiles(MyAllNotes);

  m_NotesList->listNoteEntry.clear();
  for (int i = 0; i < MyAllNotes.count(); i++) {
    QString file = MyAllNotes.at(i);
    m_NotesList->listNoteEntry.append(
        m_Notes->m_NoteManager->getNoteTitle(file));
  }
}

void Notes::openNotes() {
  m_NotesList->cancelRebuildNotesVector();
  if (isLocalAIModel) {
  } else {
  }
  m_Method->setLocalAIModelEnabled(isLocalAIModel);

  isPasswordError = false;
  isWebDAVError = false;
  isGetWebDavModiTime = false;

  loadNotesCounter();

  if (mw_one->ui->chkAutoSync->isChecked()) {
    if (isAndroid) {
      msgTip = tr("Fetching the latest note data...");
      m_Method->execJavaFunc("mInstance", "showAiLoadingDialog", "MainEntrance",
                             msgTip);
    } else
      m_Method->showInfoWindow(tr("Processing..."));

    if (!m_CloudBackup->checkWebDAVConnection()) {
      if (isAndroid)
        m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                               "MainEntrance");
      else
        m_Method->safeCloseInfoWindow(m_Method);

      isWebDAVError = true;
      QString msg = tr("WebDAV connection failed. Please check the network, "
                       "website address or login information.");

      if (isAndroid)
        m_Method->execJavaFunc("mInstance", "showMessage", "MainEntrance", msg);
      else
        showInfo(appName, msg);

      QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
      return;
    }

    orgRemoteDateTime.clear();
    orgRemoteFiles.clear();
    remoteFiles.clear();
    QString url = m_CloudBackup->getWebDAVArgument();

    // get md files
    m_CloudBackup->getRemoteFileList(url + "KnotData/memo/");
    while (!m_CloudBackup->isGetRemoteFileListEnd) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
      QThread::msleep(1);
    }

    // qDebug() << m_CloudBackup->webdavFileList
    //          << m_CloudBackup->webdavDateTimeList;

    for (int i = 0; i < m_CloudBackup->webdavFileList.count(); i++) {
      orgRemoteFiles.append(m_CloudBackup->webdavFileList.at(i));
      orgRemoteDateTime.append(m_CloudBackup->webdavDateTimeList.at(i));

      if (i == 0) {
        qDebug() << "远程原始文件取样：orgRemoteFiles=" << orgRemoteFiles.at(0);
      }
    }

    // get md image files
    m_CloudBackup->getRemoteFileList(url + "KnotData/memo/images/");
    while (!m_CloudBackup->isGetRemoteFileListEnd) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
      QThread::msleep(1);
    }

    // qDebug() << m_CloudBackup->webdavFileList
    //          << m_CloudBackup->webdavDateTimeList;

    for (int i = 0; i < m_CloudBackup->webdavFileList.count(); i++) {
      orgRemoteFiles.append(m_CloudBackup->webdavFileList.at(i));
      orgRemoteDateTime.append(m_CloudBackup->webdavDateTimeList.at(i));
    }

    WebDavHelper *helper =
        listWebDavFiles(url + "KnotData/", m_CloudBackup->USERNAME,
                        m_CloudBackup->APP_PASSWORD);
    helper->setParent(this);

    m_Method->setAccessCount(6);

    // 连接信号
    QObject::connect(
        helper, &WebDavHelper::listCompleted, this,
        [=](const QList<QPair<QString, QDateTime>> &files) {
          qDebug() << "获取KnotData根目录文件列表:" << url + "KnotData/";
          m_Method->setInfoText(">>" + url + "KnotData/");
          QString info = "共找到 " + QString::number(files.size()) + " 文件";
          qDebug() << info;

          for (const auto &[path, mtime] : files) {
            qDebug() << "路径:" << path
                     << "修改时间:" << mtime.toString("yyyy-MM-dd hh:mm:ss");
            QString remote_f = path;

            remote_f = m_CloudBackup->getRemoteKnotDataFullPath(remote_f);

            qDebug() << "处理之后的远程文件：" << remote_f;

            if (path.contains("mainnotes.json.zip")) {
              orgRemoteFiles.append(remote_f);
              orgRemoteDateTime.append(mtime);
            }
          }

          for (int j = 0; j < orgRemoteFiles.count(); j++) {
            QString or_file = orgRemoteFiles.at(j);

            // qDebug() << "or_file=" << or_file;

            QDateTime or_datetime = orgRemoteDateTime.at(j);
            or_datetime.toTimeZone(QTimeZone::utc());
            or_datetime = or_datetime.toLocalTime();

            QString local_file = privateDir + or_file;

            QString local_realfile, localLastModi;
            QFileInfo fi(local_file);
            QString fn = fi.fileName();
            fn = fn.replace(".zip", "");
            if (local_file.contains("mainnotes.json"))
              local_realfile = iniDir + fn;
            if (local_file.contains(".md"))
              local_realfile = iniDir + "memo/" + fn;
            if (local_file.contains(".json") &&
                !local_file.contains("mainnotes.json"))
              local_realfile = iniDir + "memo/" + fn;
            if (local_file.contains("images"))
              local_realfile = iniDir + "memo/images/" + fn;

            QString remoteLastModi;
            QStringList list = fn.split("_");
            if (list.count() == 4 || or_file.contains("_mainnotes.json")) {
              remoteLastModi = list.at(0).trimmed();

              local_realfile = local_realfile.replace(remoteLastModi + "_", "");
              localLastModi = m_Method->getFileUTCString(local_realfile);

              if (remoteLastModi > localLastModi) {
                remoteFiles.append(or_file);

                qDebug() << "Remote time: " << remoteLastModi
                         << "Local time: " << localLastModi << or_file
                         << local_realfile;
              }
            }
          }

          if (remoteFiles.count() > 0) {
            // 初始化下载器
            WebDavDownloader *downloader = new WebDavDownloader(
                m_CloudBackup->USERNAME, m_CloudBackup->APP_PASSWORD, this);

            // 连接信号
            QObject::connect(downloader, &WebDavDownloader::progressChanged,
                             [](int current, int total, QString file) {
                               QString info = QString("prog: %1/%2  cur: %3")
                                                  .arg(current)
                                                  .arg(total)
                                                  .arg(file);
                               qDebug() << info;
                             });

            QObject::connect(
                downloader, &WebDavDownloader::downloadFinished, this,
                [=](bool success, QString error) {
                  qDebug() << (success ? "下载成功" : "下载失败: " + error);
                  if (success) {
                    startBackgroundProcessRemoteFiles_MultiThread();
                  } else {
                    qDebug() << "下载失败：" << error;

                    QString msg =
                        tr("Synchronization failed. Please try again later.");
                    if (isAndroid)
                      m_Method->execJavaFunc("mInstance", "showMessage",
                                             "MainEntrance", msg);
                    else
                      showInfo(appName, msg);

                    QTimer::singleShot(100, mw_one,
                                       [this]() { openNotesUI(); });
                  }
                });

            // 开始下载（2并发,根据webdav供应商，一般2会很安全）
            QString lf = privateDir;
            qDebug() << "lf=" << lf;
            int maxConcurrentDownloads = maxNetConcurrent;
            downloader->downloadFiles(remoteFiles, lf, maxConcurrentDownloads);
            m_Method->setAccessCount(remoteFiles.count());
          }

          if (remoteFiles.count() == 0)
            QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
        });

    QObject::connect(
        helper, &WebDavHelper::errorOccurred, this, [=](const QString &error) {
          qDebug() << "操作失败:" << error;
          QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
        });
  } else {
    QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
  }
}

void Notes::startBackgroundProcessRemoteFiles_MultiThread() {
  if (remoteFiles.isEmpty()) {
    QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
    return;
  }

  n_Files = 0;

  // 后台异步，但 串行执行本地处理（安全、稳定、不崩溃）
  QThreadPool::globalInstance()->start([this]() {
    for (const QString &file : std::as_const(remoteFiles)) {
      if (isPasswordError)
        break;
      processSingleRemoteFile(file);
    }

    QMetaObject::invokeMethod(this, [this]() { openNotesUI(); });
  });
}

void Notes::processSingleRemoteFile(const QString &file) {
  QString temp_f = file;

  QString pDir, pFile, kFile, asFile, zFile;
  pFile = privateDir + temp_f;
  zFile = pFile;
  asFile = temp_f;

  QFileInfo fi(file);
  QString fn = fi.fileName();
  QStringList list = fn.split("_");
  QString remoteLastModi;
  if (list.count() == 4 || list.count() == 2)
    remoteLastModi = list.at(0).trimmed();

  isPasswordError = false;

  // ================================
  // 处理 mainnotes.json.zip
  // ================================
  if (file.contains("mainnotes.json.zip")) {
    pDir = privateDir + "KnotData";
    pFile = pFile.replace(".zip", "");
    kFile = iniDir + asFile.replace("KnotData/", "");
    kFile = kFile.replace(".zip", "");
    kFile = kFile.replace(remoteLastModi + "_", "");

    QString dec_file = m_Method->useDec(zFile);
    if (dec_file != "")
      zFile = dec_file;

    if (!m_Method->decompressFileWithZlib(zFile, pFile)) {
      mw_one->safeCloseProgress();
      m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                             "MainEntrance");

      errorInfo = tr(
          "Decompression failed. Please verify the data encryption password.");

      if (isAndroid)
        m_Method->execJavaFunc("mInstance", "showMessage", "MainEntrance",
                               errorInfo);
      else
        QMetaObject::invokeMethod(mw_one,
                                  []() { showInfo(appName, errorInfo); });

      isPasswordError = true;
      QFile::remove(zFile);
      return;
    }

    QString pUtcStr = m_Method->getFileUTCString(pFile);
    QString kUtcStr = m_Method->getFileUTCString(kFile);
    if (pUtcStr > kUtcStr) {
      QString tempFile = iniDir + "temp_notes_ini.tmp";
      if (QFile::exists(tempFile))
        QFile::remove(tempFile);

      /*if (QFile::copy(pFile, tempFile)) {
        m_Method->upIniFile(tempFile, kFile);
        m_Method->delayDelFile(pFile);
        m_Method->delayDelFile(zFile);
      }*/

      if (mergeJsonFile(pFile, kFile, QString())) {
        m_Method->delayDelFile(pFile);
        m_Method->delayDelFile(zFile);
      }
    }

  }

  // ================================
  // 处理 .md.zip
  // ================================
  else if (file.contains(".md.zip")) {
    pDir = privateDir + "KnotData/memo";
    pFile = pFile.replace(".zip", "");
    kFile = iniDir + asFile.replace("KnotData/", "");
    kFile = kFile.replace(".zip", "");
    kFile = kFile.replace(remoteLastModi + "_", "");

    QString dec_file = m_Method->useDec(zFile);
    if (dec_file != "")
      zFile = dec_file;

    if (QFile::exists(zFile)) {
      if (!m_Method->decompressFileWithZlib(zFile, pFile)) {
        mw_one->safeCloseProgress();
        m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                               "MainEntrance");

        errorInfo =
            tr("Decompression failed. Please verify the data encryption "
               "password.");

        if (isAndroid)
          m_Method->execJavaFunc("mInstance", "showMessage", "MainEntrance",
                                 errorInfo);
        else
          QMetaObject::invokeMethod(mw_one,
                                    []() { showInfo("Knot", errorInfo); });

        isPasswordError = true;
        QFile::remove(zFile);
        QFile::remove(privateDir + "KnotData/mainnotes.json.zip");
        return;
      }
    }

    QString pUtcStr = m_Method->getFileUTCString(pFile);
    QString kUtcStr = m_Method->getFileUTCString(kFile);
    if (pUtcStr > kUtcStr) {
      QFile::remove(kFile);
      QFile::copy(pFile, kFile);

      // 🆕 精确失效该文件的缓存
      m_NotesList->m_graphController->parser()->invalidateNoteCache(
          kFile, NoteRelationParser::CACHE_MODIFY);

      m_Method->delayDelFile(pFile);
      m_Method->delayDelFile(zFile);
    }

  }

  // ================================
  // 处理 .json.zip（非 mainnotes）
  // ================================
  else if (file.contains(".json.zip") && !file.contains("mainnotes.json.zip")) {
    pDir = privateDir + "KnotData/memo";
    pFile = pFile.replace(".zip", "");
    kFile = iniDir + asFile.replace("KnotData/", "");
    kFile = kFile.replace(".zip", "");
    kFile = kFile.replace(remoteLastModi + "_", "");

    QString dec_file = m_Method->useDec(zFile);
    if (dec_file != "")
      zFile = dec_file;

    if (QFile::exists(zFile)) {
      if (!m_Method->decompressFileWithZlib(zFile, pFile)) {
        mw_one->safeCloseProgress();
        m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                               "MainEntrance");

        errorInfo =
            tr("Decompression failed. Please verify the data encryption "
               "password.");

        if (isAndroid)
          m_Method->execJavaFunc("mInstance", "showMessage", "MainEntrance",
                                 errorInfo);
        else
          QMetaObject::invokeMethod(mw_one,
                                    []() { showInfo("Knot", errorInfo); });

        isPasswordError = true;
        QFile::remove(zFile);
        QFile::remove(privateDir + "KnotData/mainnotes.json.zip");
        return;
      }
    }

    QString pUtcStr = m_Method->getFileUTCString(pFile);
    QString kUtcStr = m_Method->getFileUTCString(kFile);
    if (pUtcStr > kUtcStr) {
      QFile::remove(kFile);
      QFile::copy(pFile, kFile);
      m_Method->delayDelFile(pFile);
      m_Method->delayDelFile(zFile);
    }

  }

  // ================================
  // 处理 .png 图片
  // ================================
  else if (file.contains(".png")) {
    pFile = m_Method->useDec(pFile);
    kFile = iniDir + asFile.replace("KnotData/", "");
    kFile = kFile.replace(remoteLastModi + "_", "");

    if (kFile.endsWith(".png.zip")) {
      kFile.replace(".png.zip", ".png");
    }

    QString pUtcStr = m_Method->getFileUTCString(pFile);
    QString kUtcStr = m_Method->getFileUTCString(kFile);
    if (pUtcStr > kUtcStr) {
      QFile::remove(kFile);
      QFile::copy(pFile, kFile);
      m_Method->delayDelFile(pFile);
    }
  }

  // 进度更新（安全跨线程）
  QString showText = "[" + QString::number(n_Files.fetchAndAddOrdered(1) + 1) +
                     "/" + QString::number(remoteFiles.size()) + "] " + pFile;
  if (!isAndroid) {
    QMetaObject::invokeMethod(m_Method, [=]() {
      m_Method->emit sigUpdateProgressAndText(showText, remoteFiles.size(),
                                              n_Files);
    });
  } else {
    m_Method->setInfoText(showText);
  }
}

void Notes::loadEmptyNote() {
  currentMDFile = "";
  MD2Html(currentMDFile);
}

void Notes::on_editNote() {
  timerEditNote->stop();
  openEditUI();
}

void Notes::showNoteList() {
  QTimer::singleShot(100, mw_one, [this]() { openNotesUI(); });
}

void Notes::loadNotesToUI() {
  init_all_notes();

  m_NotesList->set_memo_dir();

  if (!isAndroid) {
    m_NotesList->showNoteList();

  } else {
    m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                           "MainEntrance");

    openNoteWindow();
  }

  if (isRequestOpenNoteEditor) {
    isRequestOpenNoteEditor = false;
    openEditUI();
  }
}

void Notes::openNotesUI() {
  if (mw_one->ui->chkAutoSync->isChecked()) {
    if (isAndroid) {

    } else
      m_Method->safeCloseInfoWindow(m_Method);

    // 先清空旧连接，避免重复触发
    disconnect(m_Notes, &Notes::syncFinished, this, nullptr);
    // 绑定：等 sync 全部结束 → 再删除
    connect(
        m_Notes, &Notes::syncFinished, this,
        [this]() { startBackgroundTaskDelAndClear(); },
        Qt::ConnectionType(Qt::QueuedConnection | Qt::SingleShotConnection));
    mw_one->execNeedSyncNotes();
  } else {
    loadNotesToUI();
  }
}

void Notes::editNote() { openEditUI(); }

// ========== 加载 ==========
void Notes::loadNotesCounter() {
  m_counterMap.clear();
  QString file = iniDir + "config/notes_counter.json";

  QFile f(file);
  if (!f.open(QIODevice::ReadOnly))
    return;

  QJsonParseError err;
  QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
  f.close();

  if (err.error != QJsonParseError::NoError || !doc.isObject())
    return;

  QJsonObject root = doc.object();
  for (auto it = root.begin(); it != root.end(); ++it) {
    QJsonObject obj = it.value().toObject();
    NoteCounterItem item;
    item.count = static_cast<int64_t>(obj["count"].toDouble());
    item.last = static_cast<int64_t>(obj["last"].toDouble());
    m_counterMap.insert(it.key(), item);
  }

  // ⭐ 清理移除已不存在的文件记录
  QMutableHashIterator<QString, NoteCounterItem> cleanupIt(m_counterMap);
  while (cleanupIt.hasNext()) {
    cleanupIt.next();
    if (!QFile::exists(cleanupIt.key())) {
      cleanupIt.remove();
    }
  }
}

// ========== 累计（核心逻辑）==========
void Notes::setNotesCounter() {
  QString m_currentMdId = currentMDFile;
  if (m_currentMdId.isEmpty())
    return;

  int64_t now = QDateTime::currentSecsSinceEpoch();

  auto it = m_counterMap.find(m_currentMdId);
  if (it != m_counterMap.end()) {
    // ⭐ 防重复：30秒内同文件只计1次
    if (now - it->last < 30)
      return;
    it->count++;
    it->last = now;
  } else {
    // 首次访问
    m_counterMap.insert(m_currentMdId, {1, now});
  }
}

// ========== 保存 ==========
void Notes::saveNotesCounter() {
  QJsonObject root;
  for (auto it = m_counterMap.constBegin(); it != m_counterMap.constEnd();
       ++it) {
    QJsonObject obj;
    obj["count"] = static_cast<double>(it->count);
    obj["last"] = static_cast<double>(it->last);
    root[it.key()] = obj;
  }

  QString file = iniDir + "config/notes_counter.json";
  QFile f(file);
  if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    f.close();
  }
}

void Notes::refreshRecentOpenByCounter() {
  m_NotesList->listRecentOpen.clear();

  // 1. 将 Hash 转为可排序的 List
  QList<QPair<QString, NoteCounterItem>> sortedList;
  sortedList.reserve(m_counterMap.size());

  for (auto it = m_counterMap.constBegin(); it != m_counterMap.constEnd();
       ++it) {
    sortedList.append({it.key(), it.value()});
  }

  // 2. 按 count 降序排列；count 相同时按 last 降序（最近操作的优先）
  std::sort(sortedList.begin(), sortedList.end(),
            [](const QPair<QString, NoteCounterItem> &a,
               const QPair<QString, NoteCounterItem> &b) {
              if (a.second.count != b.second.count)
                return a.second.count > b.second.count;
              return a.second.last > b.second.last;
            });

  // 3. 组装列表，最多保留500条有效记录
  int addedCount = 0;
  constexpr int MAX_RECENT = 500;

  for (const auto &pair : sortedList) {
    if (addedCount >= MAX_RECENT)
      break; // ✅ 按"实际添加数"而非列表总长度判断

    const QString &mdFile = pair.first;

    // 跳过已不存在的文件
    if (!QFile::exists(mdFile))
      continue;

    QString title = m_Notes->m_NoteManager->getNoteTitle(mdFile);
    m_NotesList->listRecentOpen.append(title + "===" + mdFile);
    ++addedCount; // ✅ 只有成功添加才计数
  }

  // 4. 兜底去重（理论上计数器key唯一不会重复）
  m_NotesList->listRecentOpen =
      m_Method->removeDuplicatesFromQStringList(m_NotesList->listRecentOpen);
}
