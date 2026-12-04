#include "WeatherFetcher.h"

#include <QLocale>
#include <QMetaObject>
#include <QMutexLocker>
#include <QString>

// ---------------------------------------------------------------------------
// 单例 / 线程（把实例提到文件作用域，供 destroyInstance 访问）
// ---------------------------------------------------------------------------
namespace {
WeatherFetcher *g_instance = nullptr;
QMutex g_instanceMutex;
} // namespace

WeatherFetcher *WeatherFetcher::instance() {
  QMutexLocker locker(&g_instanceMutex);
  if (!g_instance) {
    g_instance = new WeatherFetcher();
    g_instance->m_workerThread = new QThread();
    g_instance->m_workerThread->setObjectName("WeatherFetcherThread");
    g_instance->moveToThread(g_instance->m_workerThread); // 先 move
    g_instance->m_workerThread->start();                  // 再 start
  }
  return g_instance;
}

void WeatherFetcher::destroyInstance() {
  // 必须由主线程调用（不要从 worker 线程里调，会死锁）
  QMutexLocker locker(&g_instanceMutex);
  if (!g_instance)
    return;

  // 1) 在 worker 线程里清理网络资源（Blocking，确保执行完才继续）
  QMetaObject::invokeMethod(g_instance, "shutdown",
                            Qt::BlockingQueuedConnection);

  // 2) 停线程
  if (g_instance->m_workerThread) {
    g_instance->m_workerThread->quit();
    if (!g_instance->m_workerThread->wait(3000)) {
      qWarning() << "[Weather] worker thread 未在 3s 内退出，强制终止";
      g_instance->m_workerThread->terminate();
      g_instance->m_workerThread->wait(500);
    }
    delete g_instance->m_workerThread;
    g_instance->m_workerThread = nullptr;
  }

  // 3) 删对象
  delete g_instance;
  g_instance = nullptr;
}

// ---------------------------------------------------------------------------
// 请求
// ---------------------------------------------------------------------------
void WeatherFetcher::fetchWeather(double latitude, double longitude) {
  if (QThread::currentThread() != thread()) {
    QMetaObject::invokeMethod(this, "fetchWeather", Qt::QueuedConnection,
                              Q_ARG(double, latitude),
                              Q_ARG(double, longitude));
    return;
  }

  // 并发保护：上一请求未完成就跳过
  if (m_inFlight) {
    qDebug() << "[Weather] 上一请求未完成，跳过";
    return;
  }

  // 节流
  const QDateTime now = QDateTime::currentDateTime();
  if (m_lastRequestTime.isValid()) {
    qint64 elapsed = m_lastRequestTime.secsTo(now);
    if (elapsed >= 0 && elapsed < m_minIntervalSec) {
      qDebug() << "[Weather] 节流中：" << elapsed << "s <" << m_minIntervalSec
               << "s，跳过";
      return;
    }
  }

  if (!m_networkManager)
    initNetworkManager();

  // 超时兜底（否则弱网 reply 挂住，m_inFlight 永远 true）
  if (m_networkManager->transferTimeout() <= 0) {
    m_networkManager->setTransferTimeout(60000);
  }

  QString urlString = QString("https://api.open-meteo.com/v1/forecast?"
                              "latitude=%1&longitude=%2&"
                              "current=apparent_temperature,weather_code&"
                              "timezone=auto&"
                              "units=metric")
                          .arg(latitude, 0, 'f', 6)
                          .arg(longitude, 0, 'f', 6);

  m_inFlight = true;
  m_lastRequestTime = now;
  m_networkManager->get(QNetworkRequest(QUrl(urlString)));
}

// ---------------------------------------------------------------------------
// 天气码 / 描述
// ---------------------------------------------------------------------------
WeatherFetcher::WeatherCondition
WeatherFetcher::weatherCodeToCondition(int code) {
  if (code >= 0 && code <= 2)
    return Clear;
  if (code == 3)
    return PartlyCloudy;
  if (code >= 45 && code <= 48)
    return Fog;
  if ((code >= 51 && code <= 57) || (code >= 61 && code <= 67))
    return Rain;
  if (code >= 71 && code <= 77)
    return Snow;
  if (code >= 80 && code <= 86)
    return Shower;
  if (code >= 95 && code <= 99)
    return Thunderstorm;
  return Unknown;
}

QString WeatherFetcher::conditionToChinese(WeatherCondition condition) {
  switch (condition) {
  case Clear:
    return "晴";
  case PartlyCloudy:
    return "多云";
  case Cloudy:
    return "阴";
  case Fog:
    return "雾";
  case Rain:
    return "雨";
  case Snow:
    return "雪";
  case Shower:
    return "阵雨";
  case Thunderstorm:
    return "雷暴";
  default:
    return "";
  }
}

QString WeatherFetcher::conditionToEnglish(WeatherCondition condition) {
  switch (condition) {
  case Clear:
    return "Clear";
  case PartlyCloudy:
    return "PartlyCloudy";
  case Cloudy:
    return "Cloudy";
  case Fog:
    return "Fog";
  case Rain:
    return "Rain";
  case Snow:
    return "Snow";
  case Shower:
    return "Shower";
  case Thunderstorm:
    return "Thunderstorm";
  default:
    return "";
  }
}

QString WeatherFetcher::conditionToUnicode(WeatherCondition condition) {
  switch (condition) {
  case Clear:
    return "/res/weather/clear.svg";
  case PartlyCloudy:
    return "/res/weather/partly_cloudy.svg";
  case Cloudy:
    return "/res/weather/cloudy.svg";
  case Fog:
    return "/res/weather/fog.svg";
  case Rain:
    return "/res/weather/rain.svg";
  case Snow:
    return "/res/weather/snow.svg";
  case Shower:
    return "/res/weather/shower.svg";
  case Thunderstorm:
    return "/res/weather/thunderstorm.svg";
  default:
    return "";
  }
}

QString WeatherFetcher::conditionToUnicode_test(WeatherCondition condition) {
  switch (condition) {
  case Clear:
    return "☀️";
  case PartlyCloudy:
    return "🌤️";
  case Cloudy:
    return "☁️";
  case Fog:
    return "🌫️";
  case Rain:
    return "🌧️";
  case Snow:
    return "❄️";
  case Shower:
    return "🌦️";
  case Thunderstorm:
    return "🌩️";
  default:
    return "";
  }
}

// ---------------------------------------------------------------------------
// 请求完成
// ---------------------------------------------------------------------------
void WeatherFetcher::onReplyFinished(QNetworkReply *reply) {
  m_inFlight = false;

  auto cleanup = [reply]() { reply->deleteLater(); };

  if (reply->error() != QNetworkReply::NoError) {
    emit errorOccurred(tr("网络错误: %1").arg(reply->errorString()));
    cleanup();
    return;
  }

  const QByteArray data = reply->readAll();
  cleanup();

  QJsonDocument doc = QJsonDocument::fromJson(data);
  if (doc.isNull()) {
    emit errorOccurred(tr("无法解析天气数据"));
    return;
  }

  QJsonObject rootObj = doc.object();
  if (!rootObj.contains("current") || !rootObj["current"].isObject()) {
    emit errorOccurred(tr("天气数据格式错误"));
    return;
  }

  QJsonObject currentObj = rootObj["current"].toObject();
  if (!currentObj.contains("apparent_temperature") ||
      !currentObj["apparent_temperature"].isDouble() ||
      !currentObj.contains("weather_code") ||
      !currentObj["weather_code"].isDouble()) {
    emit errorOccurred(tr("天气字段缺失"));
    return;
  }

  double apparentTemperature = currentObj["apparent_temperature"].toDouble();
  int weatherCode = currentObj["weather_code"].toInt();

  const bool isChinese = QLocale::system().language() == QLocale::Chinese;
  QString desc = isChinese
                     ? conditionToChinese(weatherCodeToCondition(weatherCode))
                     : conditionToEnglish(weatherCodeToCondition(weatherCode));

  // 更新缓存
  m_hasLastGood = true;
  m_lastGoodTemp = apparentTemperature;
  m_lastGoodCode = weatherCode;
  m_lastGoodDesc = desc;

  // 只 emit 3 参版本（Steps 里连的就是它）
  emit weatherUpdated(apparentTemperature, weatherCode, desc);
}

// ---------------------------------------------------------------------------
// 生命周期
// ---------------------------------------------------------------------------
WeatherFetcher::WeatherFetcher(QObject *parent)
    : QObject(parent), m_networkManager(nullptr) {}

void WeatherFetcher::initNetworkManager() {
  if (!m_networkManager) {
    m_networkManager = new QNetworkAccessManager(this);
    connect(m_networkManager, &QNetworkAccessManager::finished, this,
            &WeatherFetcher::onReplyFinished);
  }
}

void WeatherFetcher::replayLastKnown() {
  if (QThread::currentThread() != thread()) {
    QMetaObject::invokeMethod(this, "replayLastKnown", Qt::QueuedConnection);
    return;
  }
  if (!m_hasLastGood || m_lastGoodCode < 0)
    return;
  emit weatherUpdated(m_lastGoodTemp, m_lastGoodCode, m_lastGoodDesc);
}

void WeatherFetcher::shutdown() {
  if (QThread::currentThread() != thread()) {
    // Blocking：调用方返回时清理已执行完
    QMetaObject::invokeMethod(this, "shutdown", Qt::BlockingQueuedConnection);
    return;
  }

  if (m_networkManager) {
    for (QNetworkReply *reply :
         m_networkManager->findChildren<QNetworkReply *>()) {
      reply->abort();
      reply->deleteLater();
    }
    m_networkManager->deleteLater();
    m_networkManager = nullptr;
  }
  m_inFlight = false;
}