#ifndef WEATHERFETCHER_H
#define WEATHERFETCHER_H

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QObject>
#include <QString>
#include <QThread>
#include <QUrl>

class WeatherFetcher : public QObject {
  Q_OBJECT
public:
  enum WeatherCondition {
    Clear,
    PartlyCloudy,
    Cloudy,
    Fog,
    Rain,
    Snow,
    Shower,
    Thunderstorm,
    Unknown
  };
  Q_ENUM(WeatherCondition)

  static WeatherFetcher *instance();

  // 进程退出前调用；内部 shutdown + quit + wait + delete 全部走完
  static void destroyInstance();

  Q_INVOKABLE void shutdown();

  QThread *workerThread() const { return m_workerThread; }

  Q_INVOKABLE void fetchWeather(double latitude, double longitude);

  // 若已有缓存，立刻 emit 一次 weatherUpdated(3
  // 参)，用于"打开界面先显示上次结果"
  Q_INVOKABLE void replayLastKnown();

  Q_INVOKABLE void setMinIntervalSec(int sec) { m_minIntervalSec = sec; }

  static WeatherCondition weatherCodeToCondition(int code);
  static QString conditionToChinese(WeatherCondition condition);
  static QString conditionToEnglish(WeatherCondition condition);
  static QString conditionToUnicode(WeatherCondition condition);
  static QString conditionToUnicode_test(WeatherCondition condition);

signals:
  void weatherUpdated(double apparentTemperature, int weatherCode);
  void weatherUpdated(double apparentTemperature, int weatherCode,
                      const QString &weatherDesc);
  void errorOccurred(const QString &errorMessage);

private slots:
  void onReplyFinished(QNetworkReply *reply);

private:
  explicit WeatherFetcher(QObject *parent = nullptr);
  WeatherFetcher(const WeatherFetcher &) = delete;
  WeatherFetcher &operator=(const WeatherFetcher &) = delete;

  void initNetworkManager();

  QNetworkAccessManager *m_networkManager = nullptr;
  QThread *m_workerThread = nullptr;

  // ★ 节流 + 并发保护（之前缺失的成员）
  QDateTime m_lastRequestTime;
  int m_minIntervalSec = 60;
  bool m_inFlight = false;

  // ★ 上次成功结果缓存
  bool m_hasLastGood = false;
  double m_lastGoodTemp = 0.0;
  int m_lastGoodCode = -1;
  QString m_lastGoodDesc;
};

#endif // WEATHERFETCHER_H