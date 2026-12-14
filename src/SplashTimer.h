#ifndef SPLASHTIMER_H
#define SPLASHTIMER_H

#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QSplashScreen>
#include <QString>
#include <QTimer>
#include <cmath>

class SplashTimer : public QSplashScreen {
  Q_OBJECT

public:
  // isAndroid 仅为兼容旧调用保留，桌面端不再区分平台
  explicit SplashTimer(bool isAndroid = false, bool isDark = false,
                       int width = 600, int height = 300,
                       Qt::WindowFlags flags = Qt::WindowFlags())
      : QSplashScreen(QPixmap(), flags), m_isDark(isDark), m_width(width),
        m_height(height) {
    Q_UNUSED(isAndroid);
    init();
  }

  ~SplashTimer() override { stopAnimation(); }

  void stopAnimation() {
    if (m_timer)
      m_timer->stop();
  }

private:
  bool m_isDark;
  int m_width;
  int m_height;
  qreal m_dpr = 1.0;
  QColor m_bgColor;
  QColor m_textColor;
  QPixmap m_base;
  QTimer *m_timer = nullptr;
  qreal m_phase = 0.0;

  void init() {
    // 主题色（与 Android styles.xml 对齐）
    if (m_isDark) {
      m_bgColor = QColor(30, 30, 35); // #1E1E23
      m_textColor = QColor(200, 210, 225);
    } else {
      m_bgColor = QColor(240, 242, 245); // #F0F2F5
      m_textColor = QColor(52, 73, 94);
    }

    QScreen *screen = qApp->primaryScreen();
    m_dpr = screen ? screen->devicePixelRatio() : 1.0;

    // 按物理像素建底图，设置 DPR 后用逻辑坐标绘制
    m_base = QPixmap(QSize(m_width, m_height) * m_dpr);
    m_base.setDevicePixelRatio(m_dpr);
    m_base.fill(m_bgColor);

    // 背景网格（一次性绘制）
    QPainter p(&m_base);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(
        m_isDark ? QColor(255, 255, 255, 18) : QColor(200, 205, 215, 30), 1));
    for (int x = 0; x < m_width; x += 20)
      p.drawLine(x, 0, x, m_height);
    for (int y = 0; y < m_height; y += 20)
      p.drawLine(0, y, m_width, y);
    p.end();

    setFixedSize(m_width, m_height);

    // 简单呼吸动画（25 FPS）
    m_timer = new QTimer(this);
    m_timer->setInterval(40);
    connect(m_timer, &QTimer::timeout, this, [this]() {
      m_phase += 0.08;
      render();
    });
    m_timer->start();

    render();
  }

  void render() {
    QPixmap pix = m_base; // COW 浅拷贝，QPainter 触发的 detach 即本帧成本
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    // 呼吸效果：轻微透明度变化（周期约 3 秒）
    const qreal opacity = 0.85 + 0.15 * (0.5 + 0.5 * std::sin(m_phase));

    const int fontSize = qMax(36, int(qMin(m_width, m_height) * 0.25));
    QFont font;
    font.setBold(true);
    font.setPixelSize(fontSize);

    const QString text = QStringLiteral("KNOT");
    QFontMetrics fm(font);
    const int tw = fm.horizontalAdvance(text);

    p.setFont(font);
    p.setOpacity(opacity);
    p.setPen(m_textColor);
    p.drawText(QPointF((m_width - tw) / 2.0,
                       (m_height + fm.ascent() - fm.descent()) / 2.0),
               text);
    p.end();

    setPixmap(pix);
  }

  void closeEvent(QCloseEvent *event) override {
    stopAnimation();
    QSplashScreen::closeEvent(event);
  }
};

#endif // SPLASHTIMER_H