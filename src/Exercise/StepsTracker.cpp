#include "StepsTracker.h"

#include <QDate>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QSaveFile>
#include <algorithm>

StepsTracker::StepsTracker(QObject *parent) : QObject(parent) {}

StepsTracker::~StepsTracker() { flush(); }

void StepsTracker::init(const QString &dataDir) {
  if (m_inited)
    return;
  m_inited = true;

  m_dataDir = dataDir;
  if (!m_dataDir.endsWith('/'))
    m_dataDir += '/';
  QDir().mkpath(m_dataDir);
  m_filePath = m_dataDir + "steps_data.json";

  load();

  if (!m_flushTimer) {
    m_flushTimer = new QTimer(this);
    m_flushTimer->setInterval(FLUSH_INTERVAL_MS);
    connect(m_flushTimer, &QTimer::timeout, this,
            &StepsTracker::onFlushTimeout);
  }
  m_flushTimer->start();

  qDebug() << "[StepsTracker] init done:"
           << "todaySteps=" << m_todaySteps << "history=" << m_history.size()
           << "baseline=" << m_baseline << "lastDay=" << m_lastRecordDay;
}

QString StepsTracker::todayDate() const {
  return QDate::currentDate().toString("yyyy-MM-dd");
}

void StepsTracker::load() {
  QFile f(m_filePath);
  if (f.exists() && f.open(QIODevice::ReadOnly)) {
    QByteArray data = f.readAll();
    f.close();
    loadNewFormat(data);
    return;
  }
  // 新文件不存在，尝试从旧格式迁移
  migrateFromOldFormat();
}

void StepsTracker::loadNewFormat(const QByteArray &data) {
  QJsonParseError err;
  QJsonDocument doc = QJsonDocument::fromJson(data, &err);
  if (err.error != QJsonParseError::NoError || !doc.isObject()) {
    qWarning() << "[StepsTracker] new format parse error:" << err.errorString();
    return;
  }

  QJsonObject root = doc.object();
  m_lastRecordDay = root["lastRecordDay"].toString();
  m_baseline = root["baseline"].toInteger(0);
  m_todaySteps = root["todaySteps"].toInteger(0);

  m_history.clear();
  QJsonArray hist = root["history"].toArray();
  for (const QJsonValue &v : hist) {
    QJsonObject o = v.toObject();
    DayRecord rec;
    rec.date = o["date"].toString();
    rec.steps = o["steps"].toInteger(0);
    if (!rec.date.isEmpty())
      m_history.append(rec);
  }
}

void StepsTracker::migrateFromOldFormat() {
  const QString initPath = m_dataDir + "initsteps.json";
  const QString stepsPath = m_dataDir + "steps.json";

  QString initDate;
  qint64 initValue = 0;

  // 1. 读 initsteps.json
  {
    QFile f(initPath);
    if (f.exists() && f.open(QIODevice::ReadOnly)) {
      QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
      if (doc.isObject()) {
        QJsonObject o = doc.object();
        initDate = o["Date"].toString();
        initValue = qint64(o["InitValue"].toDouble());
      }
      f.close();
    }
  }

  // 2. 读 steps.json 的 Steps.Table
  QVector<DayRecord> allFromTable;
  {
    QFile f(stepsPath);
    if (f.exists() && f.open(QIODevice::ReadOnly)) {
      QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
      if (doc.isObject()) {
        QJsonObject root = doc.object();
        QJsonObject stepsObj = root["Steps"].toObject();
        QJsonArray table = stepsObj["Table"].toArray();
        for (const QJsonValue &v : table) {
          QJsonArray row = v.toArray();
          if (row.size() < 2)
            continue;
          // 旧格式日期形如 "2026-12-28 周一"
          QString datePart = row[0].toString().split(" ").value(0).trimmed();
          QDate d = QDate::fromString(datePart, "yyyy-M-d");
          if (!d.isValid())
            continue;
          qint64 steps = qint64(row[1].toDouble());
          allFromTable.append({d.toString("yyyy-MM-dd"), steps});
        }
      }
      f.close();
    }
  }

  // 3. 拆分今天和其他日期
  const QString today = todayDate();
  m_history.clear();
  m_todaySteps = 0;
  for (const DayRecord &rec : allFromTable) {
    if (rec.date == today) {
      m_todaySteps = rec.steps;
    } else if (rec.date < today) {
      m_history.append(rec);
    }
  }
  std::sort(
      m_history.begin(), m_history.end(),
      [](const DayRecord &a, const DayRecord &b) { return a.date > b.date; });
  while (m_history.size() > MAX_HISTORY_DAYS)
    m_history.removeLast();

  // 4. baseline
  m_lastRecordDay = today;
  if (initDate == today && initValue > 0) {
    m_baseline = initValue;
  } else {
    m_baseline = 0; // 未初始化，等第一次 onSensorSample 反推
  }

  m_dirty = true;
  qDebug() << "[StepsTracker] migrated from legacy:"
           << "todaySteps=" << m_todaySteps << "history=" << m_history.size()
           << "baseline=" << m_baseline << "initDate=" << initDate;
}

bool StepsTracker::save() {
  if (!m_dirty)
    return true;

  QJsonObject root;
  root["version"] = 1;
  root["lastRecordDay"] = m_lastRecordDay;
  root["baseline"] = m_baseline;
  root["todaySteps"] = m_todaySteps;

  QJsonArray hist;
  for (const DayRecord &d : m_history) {
    QJsonObject o;
    o["date"] = d.date;
    o["steps"] = d.steps;
    hist.append(o);
  }
  root["history"] = hist;

  QSaveFile f(m_filePath);
  if (!f.open(QIODevice::WriteOnly)) {
    qWarning() << "[StepsTracker] open for write failed:" << f.errorString();
    return false;
  }
  f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
  if (!f.commit()) {
    qWarning() << "[StepsTracker] commit failed";
    return false;
  }
  m_dirty = false;
  return true;
}

void StepsTracker::archiveTodayIfNeeded() {
  if (m_lastRecordDay.isEmpty())
    return;
  if (m_todaySteps <= 0)
    return;
  for (const DayRecord &rec : m_history) {
    if (rec.date == m_lastRecordDay)
      return; // 已存在
  }
  m_history.prepend({m_lastRecordDay, m_todaySteps});
  while (m_history.size() > MAX_HISTORY_DAYS)
    m_history.removeLast();
  emit historyChanged();
}

void StepsTracker::onSensorSample(qint64 rawStep) {
  if (!m_inited)
    return;
  if (rawStep <= 0)
    return;

  const QString today = todayDate();

  // 1. 跨天
  if (m_lastRecordDay != today) {
    archiveTodayIfNeeded();
    m_baseline = rawStep;
    m_todaySteps = 0;
    m_lastRecordDay = today;
    m_dirty = true;
    emit todayStepsChanged(0);
    return;
  }

  // 2. baseline 未初始化（首次运行或迁移时缺 baseline）
  if (m_baseline == 0) {
    // 若已有 todaySteps（来自迁移），用 raw - todaySteps 反推 baseline
    m_baseline = rawStep - m_todaySteps;
    m_dirty = true;
    return;
  }

  // 3. 设备重启：传感器归零，保留 m_todaySteps
  if (rawStep < m_baseline) {
    m_baseline = rawStep - m_todaySteps; // 可能为负，属正常
    m_dirty = true;
    return;
  }

  // 4. 正常采样
  const qint64 newSteps = rawStep - m_baseline;
  if (newSteps < 0 || newSteps > 100000000)
    return;

  if (newSteps != m_todaySteps) {
    m_todaySteps = newSteps;
    m_dirty = true;
    emit todayStepsChanged(m_todaySteps);
  }
}

void StepsTracker::flush() {
  if (m_inited)
    save();
}

void StepsTracker::onFlushTimeout() {
  if (m_dirty)
    save();
}

QVector<StepsTracker::DayRecord> StepsTracker::allRecords() const {
  QVector<DayRecord> all;
  all.reserve(m_history.size() + 1);
  if (!m_lastRecordDay.isEmpty())
    all.append({m_lastRecordDay, m_todaySteps});
  all.append(m_history);
  return all;
}

qint64 StepsTracker::totalSteps() const {
  qint64 total = m_todaySteps;
  for (const DayRecord &d : m_history)
    total += d.steps;
  return total;
}

QString StepsTracker::formatDateForDisplay(const QString &isoDate,
                                           bool chineseLocale) const {
  QDate d = QDate::fromString(isoDate, "yyyy-MM-dd");
  if (!d.isValid())
    return isoDate;

  if (chineseLocale) {
    QLocale cn(QLocale::Chinese, QLocale::China);
    return cn.toString(d, "yyyy-M-d ddd");
  } else {
    QLocale en(QLocale::English);
    return en.toString(d, "yyyy-M-d ddd");
  }
}

QVariantList StepsTracker::toAndroidTable(double stepLengthCm,
                                          bool chineseLocale) const {
  if (stepLengthCm <= 0)
    stepLengthCm = 35.0;
  QVariantList table;
  for (const DayRecord &d : allRecords()) {
    double km = d.steps * stepLengthCm / 100.0 / 1000.0;
    QVariantList row;
    row << formatDateForDisplay(d.date, chineseLocale) << double(d.steps)
        << QString::number(km, 'f', 2);
    table.append(QVariant(row));
  }
  return table;
}

QStringList StepsTracker::toAndroidList(double stepLengthCm,
                                        const QString &threshold,
                                        bool chineseLocale) const {
  if (stepLengthCm <= 0)
    stepLengthCm = 35.0;
  QStringList list;
  for (const DayRecord &d : allRecords()) {
    double km = d.steps * stepLengthCm / 100.0 / 1000.0;
    double calorie = d.steps * 0.04;
    list.append(formatDateForDisplay(d.date, chineseLocale) + "===" +
                QString::number(d.steps) + "===" + QString::number(km, 'f', 2) +
                "===" + QString::number(calorie, 'f', 2) + "===" + threshold);
  }
  return list;
}

QString StepsTracker::toAiText(bool chineseLocale) const {
  QString text;
  const auto all = allRecords(); // 新→旧
  // 反向遍历 → 旧→新，和原 Table 顺序一致
  for (int i = all.size() - 1; i >= 0; --i) {
    const DayRecord &d = all.at(i);
    text += "\n" + formatDateForDisplay(d.date, chineseLocale) + " " +
            QString::number(d.steps);
  }
  return text;
}