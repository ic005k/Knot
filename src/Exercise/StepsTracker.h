#ifndef STEPSTRACKER_H
#define STEPSTRACKER_H

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QVector>

class StepsTracker : public QObject {
  Q_OBJECT
public:
  struct DayRecord {
    QString date; // 内部统一 "yyyy-MM-dd"
    qint64 steps = 0;
  };

  explicit StepsTracker(QObject *parent = nullptr);
  ~StepsTracker() override;

  // 初始化：加载已有数据；若新文件不存在则尝试从旧格式迁移
  // dataDir 为 iniDir（末尾可带/可不带）
  void init(const QString &dataDir);

  // 传入传感器累计值（由外部调用 getAndroidSteps() 后传入）
  void onSensorSample(qint64 rawStep);

  // 强制落盘
  void flush();

  // 今日步数
  qint64 todaySteps() const { return m_todaySteps; }

  // 历史记录（倒序，不含今天）
  QVector<DayRecord> history() const { return m_history; }

  // 全部记录：今天 + 历史，倒序，供柱状图/表格展示
  QVector<DayRecord> allRecords() const;

  // 累计总步数（history + today）
  qint64 totalSteps() const;

  // 供安卓端显示的表格：每行 [日期(带星期), 步数, 公里数]
  // chineseLocale=true 时日期格式为 "yyyy-M-d ddd"（中文星期）
  QVariantList toAndroidTable(double stepLengthCm, bool chineseLocale) const;

  // 供安卓端 openStepListActivity 用的字符串列表
  // 格式："date===steps===km===calorie===threshold"
  QStringList toAndroidList(double stepLengthCm, const QString &threshold,
                            bool chineseLocale) const;

  QString toAiText(bool chineseLocale) const;

signals:
  void todayStepsChanged(qint64 steps);
  void historyChanged();

private slots:
  void onFlushTimeout();

private:
  void load();
  void loadNewFormat(const QByteArray &data);
  void migrateFromOldFormat();
  bool save();
  QString todayDate() const;
  void archiveTodayIfNeeded();
  QString formatDateForDisplay(const QString &isoDate,
                               bool chineseLocale) const;

  QString m_dataDir;
  QString m_filePath;

  QString m_lastRecordDay;      // 上次记录的日期 "yyyy-MM-dd"
  qint64 m_baseline = 0;        // 今日基准值（重启恢复时可能为负）
  qint64 m_todaySteps = 0;      // 今日步数
  QVector<DayRecord> m_history; // 历史记录（倒序，不含今天）

  bool m_dirty = false;
  bool m_inited = false;
  QTimer *m_flushTimer = nullptr;

  static constexpr int MAX_HISTORY_DAYS = 90;
  static constexpr int FLUSH_INTERVAL_MS = 5000;
};

#endif // STEPSTRACKER_H