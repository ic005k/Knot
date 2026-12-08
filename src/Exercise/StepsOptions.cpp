#include "StepsOptions.h"
#include "Steps.h"
#include "defines.h"
#include "ui_StepsOptions.h"

StepsOptions::StepsOptions(QWidget *parent)
    : QDialog(parent), ui(new Ui::StepsOptions) {
  ui->setupUi(this);
  this->installEventFilter(this);
  m_Method->set_ToolButtonStyle(this);
  setModal(true);

  ui->rbOsm->setStyleSheet(radioButtonStyle);
  ui->rbTencent->setStyleSheet(radioButtonStyle);

  ui->editMapKey->setFixedHeight(100);

  QValidator *validator1 =
      new QRegularExpressionValidator(regxNumber, ui->editStepLength);
  ui->editStepLength->setValidator(validator1);

  QValidator *validator2 =
      new QRegularExpressionValidator(regxNumber, ui->editStepsThreshold);
  ui->editStepsThreshold->setValidator(validator2);

  QValidator *validator3 =
      new QRegularExpressionValidator(regxNumber, ui->editTotalDistance);
  ui->editTotalDistance->setValidator(validator3);

  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  QString str1 = Reg.value("GPS/StepsThreshold", 10000).toString();
  ui->editStepsThreshold->setText(str1);
  str1 = Reg.value("GPS/StepsLength", 35).toString();
  ui->editStepLength->setText(str1);
}

StepsOptions::~StepsOptions() { delete ui; }

void StepsOptions::closeEvent(QCloseEvent *event) {
  Q_UNUSED(event);
  saveSportOption(ui->editMapKey->toPlainText().trimmed());

  m_Method->closeGrayWindows();
}

void StepsOptions::saveSportOption(const QString &mapKey) {
  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  Reg.setValue("/Map/MapKey", mapKey);
  Reg.sync();

  m_Steps->setMapKey();
  m_Steps->getAddress(25.0217, 98.4464);
}

bool StepsOptions::eventFilter(QObject *obj, QEvent *evn) {
  if (evn->type() == QEvent::KeyPress) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(evn);
    if (keyEvent->key() == Qt::Key_Back) {
      on_btnBack_clicked();
      return true;
    }
  }

  return QWidget::eventFilter(obj, evn);
}

void StepsOptions::init() {
  if (isGpsRun)
    return;

  m_Steps->tmeRefreshSteps->stop();

  if (!isAndroid) {
    int x, y, w, h;
    x = mw_one->geometry().x();
    y = 0;
    w = mw_one->width();
    h = 520;
    setGeometry(x, y, w, h);
    m_Method->showGrayWindows();
    show();
  }

  isTextChange = false;

  ui->btnWeb->setFixedHeight(ui->btnTestKey->height());

  // init edit toolbar
  initTextToolbarDynamic(this);
  if (editFilter != nullptr) {
    ui->editMapKey->removeEventFilter(editFilter);
    delete editFilter;
    editFilter = nullptr;
  }
  editFilter = new EditEventFilter(textToolbarDynamic, this);
  ui->editMapKey->installEventFilter(editFilter);
  ui->editMapKey->viewport()->installEventFilter(editFilter);

  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  double m_td = Reg.value("/GPS/TotalDistance", 0).toDouble();
  ui->editTotalDistance->setText(QString::number(m_td));

  QString key = Reg.value("/Map/MapKey", "").toString();
  bool mapType1 = Reg.value("/Map/MapType1", 0).toBool();
  bool mapType2 = Reg.value("/Map/MapType2", 1).toBool();
  if (isAndroid) {
    QStringList list;
    list.append(ui->editStepsThreshold->text());
    list.append(ui->editStepLength->text());
    list.append(QString::number(m_td));
    list.append(key);
    if (mapType1)
      list.append("0");
    if (mapType2)
      list.append("1");
    m_Method->execJavaFunc("mInstance", "openSportOption", "MyActivity", list);
  }
}

void StepsOptions::on_btnBack_clicked() {
  mw_one->clearWidgetFocus();
  if (isTextChange) {
    m_Steps->saveSteps();
    m_Steps->loadStepsToTable();
  }

  close();
}

void StepsOptions::on_editStepsThreshold_textChanged(const QString &arg1) {
  Q_UNUSED(arg1);
  isTextChange = true;
}

void StepsOptions::on_editStepLength_textChanged(const QString &arg1) {
  Q_UNUSED(arg1);
  isTextChange = true;
}

void StepsOptions::on_btnWeb_clicked() {
  QDesktopServices::openUrl(QUrl("https://lbs.qq.com/"));
}

void StepsOptions::on_editMapKey_textChanged() {}

void StepsOptions::on_btnTestKey_clicked() {
  QString arg1 = ui->editMapKey->toPlainText().trimmed();
  testMapKey(arg1);
}

void StepsOptions::testMapKey(const QString &mapKey) {
  QString arg1 = mapKey.trimmed();
  if (m_Steps->addressResolver) {
    m_Steps->strMapKeyTestInfo = "";
    m_Steps->addressResolver->setTencentApiKey(arg1);
    m_Steps->getAddress(22.529800, 113.934533);

    while (m_Steps->strMapKeyTestInfo == "") {
      QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
      QThread::msleep(1);
    }

    if (isAndroid) {
      m_Method->execJavaFunc("mInstance", "showMessage", "SportOptionActivity",
                             m_Steps->strMapKeyTestInfo);
    } else {
      showInfo(appName, m_Steps->strMapKeyTestInfo);
    }

    // 确保编辑框内容不丢失
    ui->editMapKey->setPlainText(arg1);
  }
}

void StepsOptions::on_rbOsm_clicked(bool checked) {
  ui->rbTencent->setChecked(!checked);
  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  Reg.setValue("/Map/MapType1", 1);
  Reg.setValue("/Map/MapType2", 0);
  Reg.sync();
}

void StepsOptions::on_rbTencent_clicked(bool checked) {
  ui->rbOsm->setChecked(!checked);
  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  Reg.setValue("/Map/MapType1", 0);
  Reg.setValue("/Map/MapType2", 1);
  Reg.sync();
}

void StepsOptions::on_btnCorrection_clicked() {
  double t_value = ui->editTotalDistance->text().trimmed().toDouble();
  totalCorrection(t_value);
}

void StepsOptions::totalCorrection(double t_value) {
  QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
  Reg.setValue("/GPS/TotalDistance", t_value);
  Reg.sync();

  ui->editTotalDistance->setText(QString::number(t_value));
  m_Steps->strTotalDistance = ui->editTotalDistance->text().trimmed() + " km";
  m_Steps->strGpsInfoShow =
      QString(" \n") + " \n" + " \n" + " \n" + " \n" + " \n" + " \n" + " \n" +
      " \n" + tr("Total Distance") + " : " + m_Steps->strTotalDistance;
  m_Steps->strGpsInfoShow =
      " \n" + tr("Total Distance") + " : " + m_Steps->strTotalDistance;
}
