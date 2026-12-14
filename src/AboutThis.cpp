#include "AboutThis.h"
#include "MainWindow.h"
#include "defines.h"
#include "ui_AboutThis.h"
#include "ui_MainWindow.h"
#include "version.h"
#include <qlogging.h>

AboutThis::AboutThis(QWidget *parent) : QDialog(parent), ui(new Ui::AboutThis) {
  ui->setupUi(this);

  ver = KNOT_VERSION_STR; //"2.2.19";
  isAboutVisible = false;

  this->layout()->setContentsMargins(5, 5, 5, 5);

  m_Method->set_ToolButtonStyle(this);

  setModal(true);

  this->installEventFilter(this);
  ui->lblLogo->installEventFilter(this);

  ui->btnDownloadUP->hide();
  ui->btnCopyDownLoadLink->hide();
  ui->lblVectorUpdateStatus->hide();

  ui->lblAbout->adjustSize();
  ui->lblAbout->setWordWrap(true);
  ui->lblLogo->adjustSize();
  ui->lblLogo->setText("");
  ui->lblLogo->setFixedHeight(185);
  ui->lblLogo->setFixedWidth(185);
  ui->lblLogo->setStyleSheet(
      "QLabel{"
      "border-image:url(:/res/apk.png) 4 4 4 4 stretch stretch;"
      "}");

  if (isAndroid) {
    QString src = ":/res/apk.png";
    QString dst = "/storage/emulated/0/.Knot/apk.png";
    if (!QFile::exists(dst)) {
      QFile::copy(src, dst);
    }
  }

  manager = new QNetworkAccessManager(nullptr);
  connect(manager, SIGNAL(finished(QNetworkReply *)), this,
          SLOT(replyFinished(QNetworkReply *)));
}

AboutThis::~AboutThis() {
  // 中止全部未完成请求
  for (QNetworkReply *rep : manager->findChildren<QNetworkReply *>()) {
    rep->abort();
    rep->deleteLater();
  }
  // 延后销毁，给内置线程退出时间
  manager->deleteLater();

  delete ui;
}

bool AboutThis::eventFilter(QObject *obj, QEvent *evn) {
  QMouseEvent *event = static_cast<QMouseEvent *>(evn);
  if (obj == ui->lblLogo) {
    if (event->type() == QEvent::MouseButtonDblClick) {
      if (s_link == "")
        return true;
      QClipboard *pClip = QApplication::clipboard();
      pClip->setText(s_link);
      showInfo("Knot", tr("Download link copied.") + "\n\n" + s_link);
    }
  }

  if (evn->type() == QEvent::KeyRelease) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);
    if (keyEvent->key() == Qt::Key_Back) {
      on_btnBack_About_clicked();
      return true;
    }
  }

  return QWidget::eventFilter(obj, evn);
}

void AboutThis::keyReleaseEvent(QKeyEvent *event) { Q_UNUSED(event); }

void AboutThis::resizeEvent(QResizeEvent *event) { Q_UNUSED(event); }

void AboutThis::on_btnHomePage_clicked() {
  QString str;
  str = "https://github.com/ic005k/Knot/issues";
  QUrl url(str);
  QDesktopServices::openUrl(url);
}

void AboutThis::CheckUpdate() {
  QNetworkRequest quest;
  quest.setUrl(QUrl("https://api.github.com/repos/ic005k/" + appName +
                    "/releases/latest"));
  quest.setHeader(QNetworkRequest::UserAgentHeader, "RT-Thread ART");
  quest.setTransferTimeout(
      45000); // 45 秒，超时会走 finished 且 error=TimeoutError
  manager->get(quest);
}

void AboutThis::replyFinished(QNetworkReply *reply) {
  if (reply->error() != QNetworkReply::NoError) {
    qWarning() << "[UP] network error:" << reply->errorString();
    QString msg = tr("Network error!") + "\n" + reply->errorString();
    if (isAndroid) {
      m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                             "AboutActivity");
      m_Method->execJavaFunc("mInstance", "showMessage", "AboutActivity", msg);
    } else {
      showInfo(appName, msg);
    }
    reply->deleteLater();
    return;
  }
  parse_UpdateJSON(QString::fromUtf8(reply->readAll()));
  reply->deleteLater();
}

QString AboutThis::getUrl(QVariantList list) {
  QString androidUrl, macUrl, winUrl, linuxUrl;

  for (int i = 0; i < list.count(); i++) {
    QVariantMap map = list[i].toMap();
    QString fName = map["name"].toString();
    QString url = map["browser_download_url"].toString();
    QString lowerName = fName.toLower();

    // Android: 只取 apk
    if (androidUrl.isEmpty() && lowerName.endsWith(".apk")) {
      androidUrl = url;
    }
    // macOS: 只取 arm64 的 dmg
    else if (macUrl.isEmpty() && lowerName.endsWith(".dmg") &&
             lowerName.contains("arm64")) {
      macUrl = url;
    }
    // Windows: 只取 Win64 的 zip
    else if (winUrl.isEmpty() && lowerName.contains("win") &&
             lowerName.endsWith(".zip")) {
      winUrl = url;
    }
    // Linux: 只取 AppImage
    else if (linuxUrl.isEmpty() && lowerName.endsWith(".appimage")) {
      linuxUrl = url;
    }
  }

#ifdef Q_OS_ANDROID
  return androidUrl;
#endif
#ifdef Q_OS_MAC
  return macUrl;
#endif
#ifdef Q_OS_WIN
  return winUrl;
#endif
  return linuxUrl;
}

int AboutThis::parse_UpdateJSON(QString str) {
  QJsonParseError err_rpt;
  QJsonDocument root_Doc = QJsonDocument::fromJson(str.toUtf8(), &err_rpt);

  if (err_rpt.error != QJsonParseError::NoError) {

    QString msg = tr("Network error!");
    if (isAndroid) {
      m_Method->execJavaFunc("mInstance", "dismissAiLoadingDialog",
                             "AboutActivity");
      m_Method->execJavaFunc("mInstance", "showMessage", "AboutActivity", msg);
    } else {
      showInfo(appName, msg);
    }

    return -1;
  }
  if (root_Doc.isObject()) {
    QJsonObject root_Obj = root_Doc.object();

    QVariantList list = root_Obj.value("assets").toArray().toVariantList();
    // qInfo() << "list=" << list;
    QString Url = getUrl(list);
    if (isZH_CN) {
#ifdef Q_OS_ANDROID
      // gitee
      s_link = "https://gitee.com/ic005k/Knot/releases/download/Latest/"
               "android-build-Knot-release-signed.apk";
#else
      // github
      QString mirror0 = "";
      QString mirror1 = "https://ghproxy.com/";
      QString mirror2 = "https://gh.flyinbug.top/gh/";
      Q_UNUSED(mirror1);
      Q_UNUSED(mirror2);

      s_link = mirror0 + Url;
#endif
    } else
      s_link = Url;

    qDebug() << "s_link = " << s_link << Url;
    ui->btnDownloadUP->show();
    ui->btnCopyDownLoadLink->show();

    QString Version = root_Obj.value("tag_name").toString();
    QString UpdateTime = root_Obj.value("published_at").toString();
    QString ReleaseNote = root_Obj.value("body").toString();
    QVersionNumber ver1 = QVersionNumber::fromString(Version);
    QVersionNumber ver2 = QVersionNumber::fromString(ver);
    qDebug() << "Version" << Version << ver << ver1 << ver2;

    if (ver1 > ver2 && Url != "") {
      QString warningStr = tr("New version detected!") + "\n" +
                           tr("Version: ") + "V" + Version + "\n" +
                           tr("Published at: ") + UpdateTime + "\n" +
                           tr("Release Notes: ") + "\n" + ReleaseNote;

      if (isAndroid) {
        m_Method->execJavaFunc("mInstance", "showDownloadConfirmDialog",
                               "AboutActivity", warningStr);
        // java bridge call show_download();
      } else {
        bool ret = showConfirm("Knot", warningStr);
        if (ret) {
          QDesktopServices::openUrl(QUrl(s_link));
        }
      }

    } else {

      QString msg = tr("You are currently using the latest version!");
      if (isAndroid) {
        m_Method->execJavaFunc("mInstance", "showMessage", "AboutActivity",
                               msg);
      } else {
        showInfo(tr("Upgrade Check"), msg);
      }
    }
  }

  return 0;
}

void AboutThis::show_download() {
  if (isAndroid) {
    m_Method->execJavaFunc("mInstance", "openProgressActivity", "MyActivity",
                           tr("Downloading..."));
  }

  int aver = getAndroidVer();
  // Android7.0及以上
  if (aver >= 24) {
    m_AutoUpdate = std::make_unique<AutoUpdate>(this);
    int y = (mw_one->height() - m_AutoUpdate->height()) / 2;
    m_AutoUpdate->setGeometry(mw_one->geometry().x(), y, mw_one->width(),
                              m_AutoUpdate->height());

    m_Method->showGrayWindows();
    m_AutoUpdate->show();

#ifdef Q_OS_ANDROID
    // "/storage/emulated/0/KnotBak/"
    tarFile = privateDir + "Knot.apk";
#endif
    m_AutoUpdate->startDownload(s_link, tarFile);
    qDebug() << "start dl..... " << s_link << tarFile;
    this->close();
  } else {
    // Android6.0及以下通过浏览器下载
    QUrl url(s_link);
    QDesktopServices::openUrl(url);
  }
}

void AboutThis::on_btnCheckUpdate_clicked() { CheckUpdate(); }

void AboutThis::on_btnDownloadUP_clicked() {
  if (s_link == "")
    return;

#ifdef Q_OS_ANDROID
  show_download();
#else
  // const QUrl url("https://github.com/ic005k/" + appName +
  // "/releases/latest");

  QDesktopServices::openUrl(QUrl(s_link));
#endif
}

int AboutThis::getAndroidVer() {
#ifdef Q_OS_ANDROID
  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  return activity.callStaticMethod<int>("com.x/MyActivity", "getAndroidVer",
                                        "()I");
#else
  // 非Android平台返回24
  return 24;
#endif
}

void AboutThis::on_btnBack_About_clicked() {
  close();
  if (!isAndroid) {
    mw_one->ui->frameMain->show();
  } else
    m_Method->refreshMainEntranceCards();
}

void AboutThis::on_btnCopyDownLoadLink_clicked() {
  if (s_link == "")
    return;
  QClipboard *pClip = QApplication::clipboard();
  pClip->setText(s_link);
  showInfo("Knot", tr("Download link copied.") + "\n\n" + s_link);
}

void AboutThis::on_btnViewLog_clicked() {
  AppLogger::instance().copyTodayLogToClipboard();
  QString log = AppLogger::instance().getTodayLogText();
  log = log.replace("\n", "\n\n");
  QTimer::singleShot(100, this, [this, log]() {
    if (!isAndroid) {
      // this 指向当前的模态对话框
      QTextEdit *logEdit = new QTextEdit(this);
      logEdit->setReadOnly(true);
      logEdit->setWindowTitle(tr("Log"));
      logEdit->setAttribute(Qt::WA_DeleteOnClose);

      // 关键：作为模态对话框的子窗口，但自身保持非模态
      logEdit->setWindowModality(Qt::NonModal);
      logEdit->setWindowFlags(logEdit->windowFlags() | Qt::Window);

      m_Method->setWinPos(logEdit, 350, 3);
      logEdit->append(log);
      logEdit->show();
      logEdit->activateWindow();
    } else {
      // QStringList list;
      // list.append(log);
      // m_Method->refreshJavaData("showCommonMsgDialog", "MyActivity", list);
      m_Method->execJavaFunc("mInstance", "showMessage", "AboutActivity", log);
    }
  });
}
