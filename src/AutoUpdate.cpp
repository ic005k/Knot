#include "AutoUpdate.h"

#include "MainWindow.h"
#include "defines.h"
#include "ui_AutoUpdate.h"

AutoUpdate::AutoUpdate(QWidget *parent)
    : QDialog(parent), ui(new Ui::AutoUpdate) {
  ui->setupUi(this);

  setWindowFlag(Qt::FramelessWindowHint);

  m_Method->set_ToolButtonStyle(this);
  setModal(true);
  ui->lblTxt->adjustSize();
  ui->lblTxt->setText(tr("Download Progress") + " : \n" + "");

  myfile = new QFile(this);
  manager = new QNetworkAccessManager(nullptr);
}

bool AutoUpdate::eventFilter(QObject *watch, QEvent *evn) {
  if (evn->type() == QEvent::KeyRelease) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);
    // if (keyEvent->key() == Qt::Key_Back) {
    //   return false;
    // }
  }

  return QWidget::eventFilter(watch, evn);
}

AutoUpdate::~AutoUpdate() {
  // 1. 中止正在进行的下载reply
  if (reply) {
    QObject::disconnect(reply, nullptr, this,
                        nullptr); // 先断开，abort 不再回调槽
    reply->abort();
    reply->deleteLater();
    reply = nullptr;
  }
  // 2. 销毁所有子请求
  for (QNetworkReply *rep : manager->findChildren<QNetworkReply *>()) {
    rep->abort();
    rep->deleteLater();
  }
  // 3. 延后释放NAM，给内置网络线程退出时间
  manager->deleteLater();
  // 4. 关闭文件
  if (myfile->isOpen())
    myfile->close();
  delete myfile;

  delete ui;
}

void AutoUpdate::doProcessReadyRead() {
  if (isCancel || !reply)
    return;
  myfile->write(reply->readAll()); // 不要 while(!atEnd())
}

void AutoUpdate::doProcessFinished() {
  if (isAndroid) {
    m_Method->execJavaFunc("mInstance", "closeWindow", "ProgressActivity");
  }

  const bool canceled =
      isCancel ||
      (reply && reply->error() == QNetworkReply::OperationCanceledError);

  if (myfile->isOpen())
    myfile->close();
  if (reply) {
    reply->deleteLater();
    reply = nullptr;
  } // 必须释放，否则连接残留

  if (canceled) {
    QFile::remove(tarFile);
    return; // 不要 this->close()，取消路径由按钮自己关
  }

  this->close();

#ifdef Q_OS_ANDROID
  // "/storage/emulated/0/KnotBak/"

  // install apk
  if (tarFile.endsWith(".apk", Qt::CaseInsensitive)) {
    QJniObject jo = QJniObject::fromString(tarFile);
    QJniObject m_activity = QNativeInterface::QAndroidApplication::context();
    m_activity.callMethod<void>("installApk", "(Ljava/lang/String;)V",
                                jo.object<jstring>());
  }

#endif

  if (tarFile.endsWith(".gguf", Qt::CaseInsensitive)) {
    QString m_file = privateDir + "model/multilingual-e5-small-fp32.gguf";
    QFileInfo fi(m_file);
    QString filename = fi.fileName();
    if (QFile::exists(m_file)) {
      QFile::remove(m_file);
    }
    QFile::rename(tarFile, m_file);
    mw_one->m_Preferences->ui->btnSelectModel->setText(filename);
    mw_one->m_Preferences->on_cboxModel_currentTextChanged(filename);
  }
}

void AutoUpdate::doProcessDownloadProgress(qint64 recv_total,
                                           qint64 all_total) {
  if (isCancel || !reply)
    return;

  ui->progressBar->setMaximum(all_total);
  ui->progressBar->setValue(recv_total);
  QString str = tr("Download Progress") + " : \n" + GetFileSize(recv_total, 2) +
                " -> " + GetFileSize(all_total, 2);
  ui->lblTxt->setText(str);

  m_Method->execJavaFunc("mInstance", "setInfoText", "ProgressActivity", str);
  int value =
      static_cast<int>((static_cast<double>(recv_total) / all_total) * 100.0);
  m_Method->execJavaFunc("mInstance", "setProgressValue", "ProgressActivity",
                         value);

  if (recv_total == all_total) {
    if (recv_total < 10000) {
      return;
    }

    this->repaint();
  }
}

void AutoUpdate::startDownload(QString strLink, QString tarFile) {
  isCancel = false;

  QNetworkRequest request;
  request.setUrl(QUrl(strLink));

  // github redirects the request, so this attribute must be set to true,
  // otherwise returns nothing from qt5.6
  // request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);

  reply = manager->get(request); // 发送请求
  connect(reply, &QNetworkReply::readyRead, this,
          &AutoUpdate::doProcessReadyRead); // 可读
  connect(reply, &QNetworkReply::finished, this,
          &AutoUpdate::doProcessFinished);
  connect(reply, &QNetworkReply::downloadProgress, this,
          &AutoUpdate::doProcessDownloadProgress); // 大小

  QFile m_file(tarFile);
  m_file.remove();

  myfile->setFileName(tarFile);
  bool ret =
      myfile->open(QIODevice::WriteOnly | QIODevice::Truncate); // 创建文件
  if (!ret) {
    QMessageBox::warning(this, "warning", "Failed to open.");
    return;
  }
  ui->progressBar->setValue(0);
  ui->progressBar->setMinimum(0);
}

// 用于预解析302拿到最终真实下载地址
void AutoUpdate::resolveHfRedirect(const QString &srcUrl) {
  QNetworkRequest req(srcUrl);
  req.setRawHeader("User-Agent", "Mozilla/5.0");
  QNetworkReply *headReply = manager->head(req);

  connect(headReply, &QNetworkReply::finished, this, [=]() {
    QUrl finalUrl;
    if (headReply->error() == QNetworkReply::NoError) {
      int status =
          headReply->attribute(QNetworkRequest::HttpStatusCodeAttribute)
              .toInt();
      // 302 / 301 重定向
      if (status == 301 || status == 302) {
        QVariant locVar = headReply->rawHeader("Location");
        QString locUrl = locVar.toString();
        finalUrl = QUrl(locUrl);
      } else {
        // 无重定向，源链接就是最终地址
        finalUrl = QUrl(srcUrl);
      }
    }
    headReply->deleteLater();

    mw_one->safeCloseProgress();

    if (finalUrl.isValid()) {
      if (!isAndroid) {
        m_Method->showGrayWindows();
        show();
      } else {
        m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                               "PreferenceActivity");

        m_Method->execJavaFunc("mInstance", "openProgressActivity",
                               "MyActivity", tr("Downloading..."));
      }
      // 拿到真实直链，调用下载函数，复用全部已有下载逻辑
      startDownload(finalUrl.toString(), tarFile);
    } else {
      if (!isAndroid) {
        QMessageBox::warning(this, tr("warning"),
                             tr("Failed to resolve download link."));
      }
    }
  });
}

void AutoUpdate::startUpdate() {
  QString strZip, strPath, strExec;
  QFileInfo appInfo(qApp->applicationDirPath());
  strZip = privateDir + filename;

  QDir dir;
  dir.setCurrent(privateDir);

  qApp->exit();

#ifdef Q_OS_MAC

  QString fileName = tempDir + "up.sh";
  QTextEdit *txtEdit = new QTextEdit();
  QString strTarget = appInfo.path().replace("Contents", "");
  strTarget = strTarget + ".";
  strTarget = "\"" + strTarget + "\"";

  txtEdit->append("hdiutil mount -mountpoint /Volumes/Knot " + strZip);
  txtEdit->append("cp -R -p -f "
                  "/Volumes/Knot/Knot.app/. " +
                  strTarget);

  txtEdit->append("hdiutil eject /Volumes/Knot");

  strPath = appInfo.path().replace("Contents", "");
  strExec = strPath.mid(0, strPath.length() - 1);
  strExec = "\"" + strExec + "\"";
  txtEdit->append("open " + strExec);

  TextEditToFile(txtEdit, fileName);

  QProcess::startDetached("bash", QStringList() << fileName);

#endif

#ifdef Q_OS_WIN
  QString strUnzip;
  QString fileName = privateDir + "up.bat";
  strPath = appInfo.filePath();

  QTextEdit *txtEdit = new QTextEdit();
  strUnzip = strPath + "/unzip.exe";
  strUnzip = "\"" + strUnzip + "\"";
  strZip = "\"" + strZip + "\"";
  strPath = "\"" + strPath + "\"";
  strExec = qApp->applicationFilePath();
  strExec = "\"" + strExec + "\"";
  QString strCommand1, strCommand2;
  QString strx = "\"" + privateDir + "\"";
  strCommand1 = strUnzip + " -o " + strZip + " -d " + strx;
  QString stry = privateDir + QFileInfo(filename).baseName();
  stry = "\"" + stry + "\"";
  strCommand2 = "xcopy " + stry + " " + strPath + " /s/y";
  txtEdit->append(strCommand1 + " && " + strCommand2 + " && " + strExec);

  TextEditToFile(txtEdit, fileName);

  QProcess::startDetached("cmd.exe", QStringList() << "/c" << fileName);
#endif

#ifdef Q_OS_LINUX
  QString fileName = privateDir + "up.sh";
  QTextEdit *txtEdit = new QTextEdit();
  strZip = "\"" + strZip + "\"";
  strLinuxTargetFile = "\"" + strLinuxTargetFile + "\"";
  txtEdit->append("cp -f " + strZip + " " + strLinuxTargetFile);
  txtEdit->append(strLinuxTargetFile);

  TextEditToFile(txtEdit, fileName);

  QProcess::execute("chmod", QStringList() << "+x" << fileName);
  QProcess::startDetached("bash", QStringList() << fileName);
#endif
}

void AutoUpdate::closeEvent(QCloseEvent *event) {
  m_Method->closeGrayWindows();
  isCancel = true;
  if (reply)
    reply->abort();
  if (myfile && myfile->isOpen())
    myfile->close();
  QDialog::closeEvent(event); // 交给基类正常收尾
}

QString AutoUpdate::GetFileSize(qint64 size) {
  if (size < 0)
    return "0";
  if (!size) {
    return "0 Bytes";
  }
  static QStringList SizeNames;
  if (SizeNames.empty()) {
    SizeNames << " Bytes"
              << " KB"
              << " MB"
              << " GB"
              << " TB"
              << " PB"
              << " EB"
              << " ZB"
              << " YB";
  }
  int i = qFloor(qLn(size) / qLn(1024));
  return QString::number(size * 1.0 / qPow(1000, qFloor(i)), 'f',
                         (i > 1) ? 2 : 0) +
         SizeNames.at(i);
}

QString AutoUpdate::GetFileSize(const qint64 &size, int precision) {
  double sizeAsDouble = size;
  static QStringList measures;
  if (measures.isEmpty())
    measures << QCoreApplication::translate("QInstaller", "bytes")
             << QCoreApplication::translate("QInstaller", "KiB")
             << QCoreApplication::translate("QInstaller", "MiB")
             << QCoreApplication::translate("QInstaller", "GiB")
             << QCoreApplication::translate("QInstaller", "TiB")
             << QCoreApplication::translate("QInstaller", "PiB")
             << QCoreApplication::translate("QInstaller", "EiB")
             << QCoreApplication::translate("QInstaller", "ZiB")
             << QCoreApplication::translate("QInstaller", "YiB");
  QStringListIterator it(measures);
  QString measure(it.next());
  while (sizeAsDouble >= 1024.0 && it.hasNext()) {
    measure = it.next();
    sizeAsDouble /= 1024.0;
  }
  return QString::fromLatin1("%1 %2")
      .arg(sizeAsDouble, 0, 'f', precision)
      .arg(measure);
}

void AutoUpdate::keyPressEvent(QKeyEvent *event) {
  switch (event->key()) {
  case Qt::Key_Escape:

    break;

  case Qt::Key_Return:

    break;

  case Qt::Key_Backspace:

    break;

  case Qt::Key_Space:

    break;

  case Qt::Key_F1:

    break;
  }

  if (event->modifiers() == Qt::ControlModifier) {
    if (event->key() == Qt::Key_M) {
      this->setWindowState(Qt::WindowMaximized);
    }
  }
}

void AutoUpdate::on_btnCancel_clicked() {
  cancelDownload();
  close();
}

void AutoUpdate::cancelDownload() {
  isCancel = true;
  if (reply) {
    QNetworkReply *r = reply;
    reply = nullptr; // 先摘走，doProcessFinished 里就不会重复处理
    r->abort();      // 同步触发 finished，槽内看到 reply==nullptr，跳过删除分支
    r->deleteLater();
  }
}
