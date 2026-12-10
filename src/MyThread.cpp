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

  mw_one->ui->progBar->setMaximum(100);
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

  // qDebug() << "Read Chart End ..." << freqPointList << amountList;

  max_day = getMaxDay(QString::number(QDate::currentDate().year()),
                      QString::number(QDate::currentDate().month()));
  // 1. 初始化完整数组（补0）
  QList<double> freqValues(max_day, 0.0); // 长度max_day，全0
  QList<double> amountValues(max_day, 0.0);

  // 2. 填充频次数据（有数据的日期替换0）
  // 频次循环
  for (int i = 0; i < freqPointList.count(); ++i) {
    const QPointF &p = freqPointList[i];
    int day = qRound(p.x());
    if (day >= 1 && day <= max_day) {
      freqValues[day - 1] = p.y();
    }
  }

  // 3. 金额循环
  for (int i = 0; i < amountList.count(); ++i) {
    const QPointF &p = amountList[i];
    int day = qRound(p.x());
    if (day >= 1 && day <= max_day) {
      amountValues[day - 1] = p.y();
    }
  }

  // 4. 准备x轴分类（1~max_day的字符串列表，比如["1","2",..."31"]）
  chartCategories.clear();
  for (int i = 1; i <= max_day; ++i) {
    chartCategories.append(QString::number(i));
  }

  // 5. 转成QML兼容的QList<QVariant>（BarSet.values需要这个类型）
  qmlFreqValues.clear();
  qmlAmountValues.clear();
  qmlFreqValues = QVariant::fromValue(freqValues).toList();
  qmlAmountValues = QVariant::fromValue(amountValues).toList();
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

  mw_one->ui->progBar->setMaximum(100);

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

  m_MainHelper->startBackgroundTaskUpdateBakFileList();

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

      m_Preferences->appendBakFile(bakInfo, zipfile);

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
