#include "MyThread.h"

#include "MainWindow.h"
#include "defines.h"

MyThread::MyThread() {}

ReadTWThread::ReadTWThread(QObject *parent) : QThread{parent} {
  setObjectName("ReadTWThread");
}
void ReadTWThread::run() {
  isReadTWEnd = false;
  MainWindow::readDataInThread(currentTabIndex);
  emit isDone();
}

void MainWindow::readTWDone() {
  for (int i = 0; i < tabData->tabBar()->count(); i++) {
    QTreeWidget *tw = (QTreeWidget *)tabData->widget(i);
    tw->setCurrentItem(tw->topLevelItem(tw->topLevelItemCount() - 1));
  }

  mw_one->ui->actionImport_Data->setEnabled(true);
  mw_one->ui->actionExport_Data->setEnabled(true);
  mw_one->ui->actionDel_Tab->setEnabled(true);
  mw_one->ui->actionAdd_Tab->setEnabled(true);
  mw_one->ui->actionView_App_Data->setEnabled(true);
  isReadTWEnd = true;
}

ReadChartThread::ReadChartThread(QObject *parent) : QThread{parent} {
  setObjectName("ReadChartThread");
}
void ReadChartThread::run() {
  if (isBreak) {
    emit isDone();
    return;
  }
  isReadEnd = false;
  MainWindow::ReadChartData();
  emit isDone();
}

void MainWindow::readChartDone() {
  if (isShowDetails)
    mw_one->ui->lblStats->setText(strShowDetails);
  else
    mw_one->ui->lblStats->setText(strStats);
  isReadEnd = true;
}

SaveThread::SaveThread(QObject *parent) : QThread{parent} {
  setObjectName("SaveThread");
}
void SaveThread::run() {
  isSaveEnd = false;
  MainWindow::SaveFile(SaveType);
  emit isDone();
}

void MainWindow::saveDone() {
  if (isBreak) {
    isSaveEnd = true;
    return;
  }

  isSaveEnd = true;

  if (SaveType == "tab" || SaveType == "alltab")
    startRead(strDate);
}

UpdateGpsMapThread::UpdateGpsMapThread(QObject *parent) : QThread{parent} {
  setObjectName("UpdateGpsMapThread");
}
void UpdateGpsMapThread::run() {
  m_Steps->updateGpsTrack();

  emit isDone();
}

void MainWindow::updateGpsMapDone() { m_Steps->updateGpsMapUi(); }

void GetGpsDataThread::stop() { m_running = false; }

GetGpsDataThread::GetGpsDataThread(QObject *parent) : QThread{parent} {
  setObjectName("GetGpsDataThread");
}
void GetGpsDataThread::run() {
  m_running = true; // 启动循环标记

  // 核心循环：每隔1秒执行一次，直到调用stop()
  while (m_running) {
    if (!isRunPaused) {
      // 1. 执行GPS数据获取
      m_Steps->updateGetGpsData();

      // 2. 发送完成信号
      emit isDone();
    }

    // 3. 休眠1秒
    QThread::msleep(1000);
  }
}

void MainWindow::GetGpsDataThreadDone() { m_Steps->updateGpsUI(); }

ReadEBookThread::ReadEBookThread(QObject *parent) : QThread{parent} {
  setObjectName("ReadEBookThread");
}
void ReadEBookThread::run() {
  isReadEBookEnd = false;

  if (isEBook) {
    m_Reader->openFile(ebookFile);
  }

  if (isReport) {
    mw_one->m_Report->getMonthData();
  }

  QThread::msleep(100);

  emit isDone();
}

void MainWindow::readEBookDone() {
  if (isEBook) {
    isEBook = false;

    if (!isOpen) {
      on_DelayCloseProgressBar();
      mw_one->m_Report->readReportDone();
      return;
    }

    m_Reader->readBookDone();
  }

  if (isReport) {
    QTimer::singleShot(100, this, [this]() {
      this->m_Report->updateTable();

      isReport = false;

      this->m_Report->readReportDone();

      safeCloseProgress();
    });
  }

  isReadEBookEnd = true;
}

SearchThread::SearchThread(QObject *parent) : QThread{parent} {
  setObjectName("SearchThread");
}
void SearchThread::run() {
  // m_Method->startSearch();

  m_Method->startSearch(m_Method->data_for_search, searchStr);

  // emit isDone();
}

void MainWindow::searchDone() {
  m_Method->initSearchResults();
  mw_one->safeCloseProgress();
}

ImportDataThread::ImportDataThread(QObject *parent) : QThread{parent} {
  setObjectName("ImportDataThread");
}
void ImportDataThread::run() {
  mw_one->importBakData(zipfile);

  emit isDone();
}

void MainWindow::importDataDone() {
  m_Method->setOSFlag();

  if (isPasswordError) {
    safeCloseProgress();
    QString msgContent = tr("The password of the encrypted file is wrong!");

    if (isAndroid) {
      m_Method->execJavaFunc("mInstance", "showMessage", "BackupListActivity",
                             msgContent);
      m_Method->execJavaFunc("mInstance", "showMessage", "CloudBackupActivity",
                             msgContent);
    } else {
      showInfo(appName, msgContent);
    }

    return;
  }

  if (!zipfile.isNull() && isZipOK) {
    m_Notes->init_all_notes();
    m_Todo->init_Todo();

    loading = true;
    init_TotalData();
    loading = false;

    while (!isReadTWEnd) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
      QThread::msleep(1);
    }

    while (!isSaveEnd) {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
      QThread::msleep(1);
    }

    on_tabWidget_currentChanged(tabData->currentIndex());

    m_NotesList->startBackgroundTaskUpdateFilesIndex();
  }

  safeCloseProgress();

  QString msgContent = tr("Data import was successful.");
  if (isAndroid) {
    m_Method->execJavaFunc("mInstance", "showMessage", "BackupListActivity",
                           msgContent);
    m_Method->execJavaFunc("mInstance", "showMessage", "CloudBackupActivity",
                           msgContent);
  } else {
    showInfo(appName, msgContent);
  }
}

BakDataThread::BakDataThread(QObject *parent) : QThread{parent} {
  setObjectName("BakDataThread");
}
void BakDataThread::run() {
  mw_one->bakData();

  emit isDone();
}

void MainWindow::bakDataDone() {
  QThread *mainThread = QCoreApplication::instance()->thread();
  if (QThread::currentThread() != mainThread) {
    QMetaObject::invokeMethod(this, &MainWindow::bakDataDone,
                              Qt::QueuedConnection);
    return;
  }

  safeCloseProgress();

  if (!errorInfo.isEmpty()) {
    QMessageBox::critical(this, "Knot", errorInfo);

    return;
  }

  if (isUpData) {
    QString msg = tr("Uploading data?") + "\n\n" +
                  tr("This action updates the data in the cloud.") + "\n\n" +
                  m_Reader->getUriRealPath(zipfile) + "\n\nSIZE: " +
                  m_Method->getFileSize(QFile(zipfile).size(), 2);
    if (isAndroid) {
      QStringList list;
      list.append(msg);
      list.append("cloud_android_upload");
      m_Method->execJavaFunc("mInstance", "showConfirmDialog",
                             "CloudBackupActivity", list);
    } else {
      QString strFlag;
      strFlag = "WebDAV";
      if (!showConfirm(strFlag, msg))
        return;

      m_CloudBackup->uploadData();
    }
  } else {
    QFile zipFile(zipfile);
    if (zipFile.exists()) {
      QString fileSize = m_Method->getFileSize(zipFile.size(), 2);

      QString bakInfo =
          QString("%1\n%2\n%3")
              .arg(QDateTime::currentDateTime().toString("yyyy-M-d HH:mm:ss"),
                   strLatestModify, fileSize);

      QString msgContent = tr("The data was exported successfully.") + "\n\n" +
                           zipfile + "\n\n" + fileSize;

      if (isAndroid) {
        m_Method->execJavaFunc("mInstance", "showMessage", "BackupListActivity",
                               msgContent);
        QStringList list = m_BakFileList->getData();
        m_Method->execJavaFunc("mInstance", "refreshList", "BackupListActivity",
                               list);
      } else {
        QMessageBox::information(this, "Knot", msgContent);
        mw_one->m_BakFileList->refreshBakFile();
      }
    }
  }

  isUpData = false;
}
