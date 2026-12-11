#include "MainWindow.h"
#include "Todo.h"
#include "defines.h"
#include "ui_Todo.h"

void Todo::playAlarmVoice() {}

void Todo::clearJavaNotify() {
#ifdef Q_OS_ANDROID
  try {
    // ========== 使用Qt6标准方式获取上下文 ==========
    QJniObject context;
    context = QNativeInterface::QAndroidApplication::context();

    if (context == nullptr) {
      qDebug() << "[清除通知] 获取Android上下文失败（context=null）！";
      return;
    }

    // ========== 传递context参数 ==========
    QJniObject::callStaticMethod<void>("com/x/MyService", "clearNotify",
                                       "(Landroid/content/Context;)V",
                                       context.object());

    // ========== 可选：检查Java异常（调试用） ==========
    QJniEnvironment env;
    if (env->ExceptionCheck()) {
      env->ExceptionDescribe();
      env->ExceptionClear();
      qDebug() << "[清除通知] 调用Java方法失败，捕获异常！";
      return;
    }

    qDebug() << "[清除通知] 调用clearNotify成功！";
  } catch (...) {
    qDebug() << "[清除通知] C++端捕获未知异常！";
  }
#endif
}

void Todo::openTodoListWindow(QStringList list) {
#ifdef Q_OS_ANDROID
  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("openTodoListWindow", "(Ljava/util/ArrayList;)V",
                            jArrayList.object());
#endif
}

void Todo::cppRefreshTodoCardList() {
#ifdef Q_OS_ANDROID
  QStringList list = listTodo;

  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("cppRefreshTodoCardList",
                            "(Ljava/util/ArrayList;)V", jArrayList.object());
#else
  setDataToTodoList();
#endif
}

void Todo::openTodoRecycleWindow(QStringList list) {
#ifdef Q_OS_ANDROID
  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("openTodoRecycleWindow", "(Ljava/util/ArrayList;)V",
                            jArrayList.object());
#endif
}

void Todo::openTodoAlarmWindow(QStringList list) {
#ifdef Q_OS_ANDROID
  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("openTodoAlarmWindow", "(Ljava/util/ArrayList;)V",
                            jArrayList.object());
#else
  mw_one->m_TodoAlarm->showAlarmWin(list);
#endif
}

void Todo::openClockActivity(const QString &content) {
  Q_UNUSED(content);
#ifdef Q_OS_ANDROID
  QJniObject activity =
      QJniObject(QNativeInterface::QAndroidApplication::context());
  if (activity.isValid()) {
    QJniObject jContent = QJniObject::fromString(content);
    activity.callMethod<void>("openClockActivityWithContent",
                              "(Ljava/lang/String;)V",
                              jContent.object<jstring>());
  }
#endif
}
