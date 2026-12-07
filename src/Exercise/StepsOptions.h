#ifndef STEPSOPTIONS_H
#define STEPSOPTIONS_H

#include "src/Comm/TextEditToolbar.h"

#include <QDialog>

namespace Ui {
class StepsOptions;
}

class StepsOptions : public QDialog {
  Q_OBJECT

public:
  explicit StepsOptions(QWidget *parent = nullptr);
  ~StepsOptions();
  Ui::StepsOptions *ui;

  void init();
  bool isTextChange;

  void totalCorrection(double t_value);
  void testMapKey(const QString &mapKey);

  void saveSportOption(const QString &mapKey);

protected:
  bool eventFilter(QObject *obj, QEvent *evn) override;
  void closeEvent(QCloseEvent *event) override;

public slots:
  void on_btnWeb_clicked();

private slots:
  void on_btnBack_clicked();

  void on_editStepsThreshold_textChanged(const QString &arg1);

  void on_editStepLength_textChanged(const QString &arg1);

  void on_editMapKey_textChanged();

  void on_btnTestKey_clicked();

  void on_rbOsm_clicked(bool checked);

  void on_rbTencent_clicked(bool checked);

  void on_btnCorrection_clicked();

private:
  EditEventFilter *editFilter = nullptr;
};

#endif // STEPSOPTIONS_H
