#include <QKeyEvent>

#include "Method.h"
#include "src/Comm/IOSCircularProgress.h"
#include "src/MainWindow.h"

void Method::exitSystemFullscreen() {
#ifdef Q_OS_ANDROID

  QJniObject activity =
      QJniObject(QCoreApplication::instance()
                     ->nativeInterface<QNativeInterface::QAndroidApplication>()
                     ->context());
  activity.callMethod<void>("exitSystemFullscreen", "()V");

#endif
}

QString Method::getTempSwapStr() {
#ifdef Q_OS_ANDROID
  QJniObject activity =
      QJniObject(QCoreApplication::instance()
                     ->nativeInterface<QNativeInterface::QAndroidApplication>()
                     ->context());
  // JNI签名 ()Ljava/lang/String;
  QJniObject jRet =
      activity.callObjectMethod("getTempSwapStr", "()Ljava/lang/String;");
  if (jRet.isValid()) {
    return jRet.toString();
  }
  return QString();
#else
  // 非安卓平台返回空字符串
  return QString();
#endif
}

void Method::setTempSwapStr(const QString &str) {
  Q_UNUSED(str);

#ifdef Q_OS_ANDROID
  auto *androidApp =
      QCoreApplication::instance()
          ->nativeInterface<QNativeInterface::QAndroidApplication>();
  if (!androidApp)
    return;

  QJniObject activity = QJniObject(androidApp->context());
  if (!activity.isValid())
    return;

  // 将QString转为JNI字符串对象
  QJniObject jStr = QJniObject::fromString(str);

  // Java: public void setTempSwapStr(String tempSwapStr)
  // 签名：(Ljava/lang/String;)V
  activity.callMethod<void>("setTempSwapStr", "(Ljava/lang/String;)V",
                            jStr.object());
#endif
}

void Method::openMainEntranceWindow() {
#ifdef Q_OS_ANDROID
  mw_one->ui->frameMain->hide();
  isMainTop = true;

  QStringList list1;

  for (int i = 0; i < tabData->count(); i++) {
    QString tabText = tabData->tabText(i);
    QTreeWidget *tw = mw_one->get_tw(i);
    int isFlagToday = m_Method->getFlagToday(tw);
    list1.append(tabText + "|==|" + QString::number(isFlagToday));
  }

  int index = tabData->currentIndex();
  setMainTabLastSelectedPos(index);

  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("openMainEntranceWindow",
                            "(Ljava/util/ArrayList;)V", jArrayList.object());
#endif
}

void Method::closeMainEntranceWindow() {
#ifdef Q_OS_ANDROID
  isMainTop = false;
  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  activity.callMethod<void>("closeMainEntranceWindow", "()V");
#endif
}

float Method::getSystemFontScale() {
#ifdef Q_OS_ANDROID

  QJniObject ctx = QNativeInterface::QAndroidApplication::context();
  if (!ctx.isValid())
    return 1.0f;

  jfloat scale = QJniObject::callStaticMethod<jfloat>(
      "com/x/MyActivity", "getSystemFontScale", "(Landroid/content/Context;)F",
      ctx.object());
  return static_cast<qreal>(scale);
#else
  // 桌面端固定缩放系数1.0
  return 1.0f;
#endif
}

void Method::setMainTabLastSelectedPos(int index) {
#ifdef Q_OS_ANDROID
  QJniObject::callStaticMethod<void>("com/x/MyActivity",
                                     "setMainTabLastSelectedPos", "(I)V",
                                     static_cast<jint>(index));
#endif
}

int Method::getMainTabLastSelectedPos() {
#ifdef Q_OS_ANDROID
  return QJniObject::callStaticMethod<jint>("com/x/MyActivity",
                                            "getMainTabLastSelectedPos", "()I");
#else
  return -1;
#endif
}

void Method::refreshMainEntranceCards() {
#ifdef Q_OS_ANDROID
  isMainTop = true;

  // 1. 构建与打开时相同格式的数据列表
  QStringList list1;
  for (int i = 0; i < tabData->count(); i++) {
    QString tabText = tabData->tabText(i);
    QTreeWidget *tw = mw_one->get_tw(i);
    int isFlagToday = m_Method->getFlagToday(tw);
    list1.append(tabText + "|==|" + QString::number(isFlagToday));
  }

  int index = tabData->currentIndex();
  setMainTabLastSelectedPos(index);

  // 2. 构造 Java ArrayList<String>
  QJniObject jArrayList("java/util/ArrayList", "()V");
  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    // jArrayList.callMethod<bool>("add", "(Ljava/lang/Object;)Z",
    // jItem.object());
    bool ok = static_cast<bool>(jArrayList.callMethod<jboolean>(
        "add", "(Ljava/lang/Object;)Z", jItem.object()));
  }

  // 3. 通过静态实例调用 refreshCardList
  QJniObject instance = QJniObject::getStaticObjectField(
      "com/x/MainEntrance", "mInstance", "Lcom/x/MainEntrance;");

  if (instance.isValid()) {
    instance.callMethod<void>("refreshCardList", "(Ljava/util/ArrayList;)V",
                              jArrayList.object());
  }

  // qInfo() << "Tab Text List=" << list1 << index;
#endif
}

void Method::openMyEventWindow() {
#ifdef Q_OS_ANDROID
  mw_one->listMyEventTitle.clear();
  int index = tabData->currentIndex();
  if (index >= 0) {
    QString eventName = tabData->tabBar()->tabText(index);
    mw_one->listMyEventTitle.append(eventName);
    mw_one->listMyEventTitle.append(strStats);
  }

  QStringList list1, list2, list3;
  list1 = mw_one->listMyEventTitle;
  list2 = mw_one->listMainDate;
  list3 = mw_one->listMainDateDetail;

  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    // jArrayList.callMethod<bool>("add", "(Ljava/lang/Object;)Z",
    // jItem.object());
    bool ok = static_cast<bool>(jArrayList.callMethod<jboolean>(
        "add", "(Ljava/lang/Object;)Z", jItem.object()));
  }

  activity.callMethod<void>("openMyEventWindow", "(Ljava/util/ArrayList;)V",
                            jArrayList.object());
#endif
}

void Method::refreshMainDate() {
#ifdef Q_OS_ANDROID
  // 1. 构建与打开时相同格式的数据列表
  QStringList list1 = mw_one->listMainDate;

  QJniObject jStr = QJniObject::fromString(strStats);

  // 2. 构造 Java ArrayList<String>
  QJniObject jArrayList("java/util/ArrayList", "()V");
  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    // jArrayList.callMethod<bool>("add", "(Ljava/lang/Object;)Z",
    // jItem.object());
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  // 3. 通过静态实例调用
  QJniObject instance = QJniObject::getStaticObjectField(
      "com/x/MyEventActivity", "mInstance", "Lcom/x/MyEventActivity;");

  if (instance.isValid()) {
    instance.callMethod<void>("refreshLeftGroupList",
                              "(Ljava/util/ArrayList;)V", jArrayList.object());

    instance.callMethod<void>("refreshTotalValue", "(Ljava/lang/String;)V",
                              jStr.object());
  }

  // qInfo() << "MainDate=" << list1;

#endif
}

void Method::refreshMainDateDetail() {
#ifdef Q_OS_ANDROID

  QStringList list1 = mw_one->listMainDateDetail;

  QJniObject jArrayList("java/util/ArrayList", "()V");
  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    // jArrayList.callMethod<bool>("add", "(Ljava/lang/Object;)Z",
    // jItem.object());
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  QJniObject instance = QJniObject::getStaticObjectField(
      "com/x/MyEventActivity", "mInstance", "Lcom/x/MyEventActivity;");

  if (instance.isValid()) {
    instance.callMethod<void>("refreshRightDetailList",
                              "(Ljava/util/ArrayList;)V", jArrayList.object());
  }

  // qInfo() << "MainDataDetail=" << list1;

#endif
}

void Method::openTabRecycleBinActivity(QStringList list) {
#ifdef Q_OS_ANDROID

  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>("openTabRecycleBinActivity",
                            "(Ljava/util/ArrayList;)V", jArrayList.object());
#endif
}

void Method::openActivity(QString callJavaName, QStringList list) {
#ifdef Q_OS_ANDROID

  QJniObject activity = QNativeInterface::QAndroidApplication::context();
  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  activity.callMethod<void>(callJavaName.toUtf8().constData(),
                            "(Ljava/util/ArrayList;)V", jArrayList.object());

  // qInfo() << callJavaName << "=" << list;
#endif
}

void Method::refreshJavaData(QString callJavaName, QString className,
                             QStringList list) {
#ifdef Q_OS_ANDROID

  QJniObject jArrayList("java/util/ArrayList", "()V");
  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";

  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), "mInstance", c2.toUtf8().constData());

  if (instance.isValid()) {
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/util/ArrayList;)V", jArrayList.object());
  }

  // qInfo() << callJavaName << "=" << list;

#endif
}

void Method::refreshJavaData(QString mInstance, QString callJavaName,
                             QString className, QStringList list) {
#ifdef Q_OS_ANDROID

  QJniObject jArrayList("java/util/ArrayList", "()V");
  for (const QString &item : list) {
    QJniObject jItem = QJniObject::fromString(item);
    jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z", jItem.object());
  }

  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";

  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());

  if (instance.isValid()) {
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/util/ArrayList;)V", jArrayList.object());
  }

  // qInfo() << callJavaName << "=" << list;

#endif
}

// 无参数版本
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className) {
#ifdef Q_OS_ANDROID

  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";

  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());

  if (instance.isValid()) {
    instance.callMethod<void>(callJavaName.toUtf8().constData(), "()V");
  }

#endif
  qInfo() << mInstance << callJavaName << className;
}

// 重载：传入单个 QString
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, const QString &arg) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    QJniObject jArg = QJniObject::fromString(arg);
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/lang/String;)V", jArg.object());
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg;
}

// 重载：传入 bool
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, bool arg) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    instance.callMethod<void>(callJavaName.toUtf8().constData(), "(Z)V", arg);
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg;
}

// 重载：传入 int
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, int arg) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    instance.callMethod<void>(callJavaName.toUtf8().constData(), "(I)V", arg);
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg;
}

// 重载：传入 double
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, double arg) {
#ifdef Q_OS_ANDROID
  // 构造 JNI 类路径和字段签名
  QByteArray c1 = ("com/x/" + className).toUtf8();
  QByteArray c2 = ("Lcom/x/" + className + ";").toUtf8();

  // 获取静态对象实例
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.constData(), mInstance.toUtf8().constData(), c2.constData());

  if (instance.isValid()) {
    // 签名为 "(D)V" 以匹配 double 参数
    // D 代表 jdouble，V 代表 void 返回值
    instance.callMethod<void>(callJavaName.toUtf8().constData(), "(D)V", arg);
  } else {
    qWarning() << "Failed to get static object field:" << mInstance
               << "from class:" << className;
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg;
}

// 重载：传入 QStringList
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, const QStringList &arg) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    QJniObject jArrayList("java/util/ArrayList", "()V");
    for (const auto &s : arg) {
      jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z",
                                  QJniObject::fromString(s).object());
    }
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/util/ArrayList;)V", jArrayList.object());
  }
#endif
  // qInfo() << mInstance << callJavaName << className << arg;
}

// 重载：传入整数数组
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, const std::vector<int> &arg) {
#ifdef Q_OS_ANDROID
  QString c1 = "com/x/" + className;
  QString c2 = "Lcom/x/" + className + ";";

  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    QJniEnvironment env;

    jsize len = static_cast<jsize>(arg.size());
    jintArray jIntArray = env->NewIntArray(len);
    if (jIntArray != nullptr) {
      env->SetIntArrayRegion(
          jIntArray, 0, len,
          reinterpret_cast<const jint *>(arg.data())); // data() 即可

      instance.callMethod<void>(callJavaName.toUtf8().constData(), "([I)V",
                                jIntArray);

      env->DeleteLocalRef(jIntArray);
    }
  }
#endif
}

// 重载： QStringList + 单独 QString
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, const QStringList &arg,
                          const QString &extra) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    QJniObject jArrayList("java/util/ArrayList", "()V");
    for (const auto &s : arg) {
      jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z",
                                  QJniObject::fromString(s).object());
    }
    QJniObject jExtra = QJniObject::fromString(extra);
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/util/ArrayList;Ljava/lang/String;)V",
                              jArrayList.object(), jExtra.object());
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg << extra;
}

// 重载： QStringList + 单独 int
void Method::execJavaFunc(QString mInstance, QString callJavaName,
                          QString className, const QStringList &arg,
                          int extra) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    QJniObject jArrayList("java/util/ArrayList", "()V");
    for (const auto &s : arg) {
      jArrayList.callMethod<void>("add", "(Ljava/lang/Object;)Z",
                                  QJniObject::fromString(s).object());
    }
    // 签名：(Ljava/util/ArrayList;I)V
    instance.callMethod<void>(callJavaName.toUtf8().constData(),
                              "(Ljava/util/ArrayList;I)V", jArrayList.object(),
                              extra);
  }
#endif
  qInfo() << mInstance << callJavaName << className << arg << extra;
}

// 基础版本：无参数调用Java，返回 QString
QString Method::getJavaFunc(QString mInstance, QString callJavaName,
                            QString className) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    // QJniObject retObj = instance.callMethod<QJniObject>(
    //     callJavaName.toUtf8().constData(), "()Ljava/lang/String;");
    QJniObject retObj = instance.callObjectMethod(
        callJavaName.toUtf8().constData(), "()Ljava/lang/String;");
    if (retObj.isValid())
      return retObj.toString();
  }
#endif
  qInfo() << mInstance << callJavaName << className;
  return {};
}

// 重载：返回 bool
bool Method::getJavaFuncBool(QString mInstance, QString callJavaName,
                             QString className) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    // return instance.callMethod<bool>(callJavaName.toUtf8().constData(),
    // "()Z");
    return static_cast<bool>(instance.callMethod<jboolean>(
        callJavaName.toUtf8().constData(), "()Z"));
  }
#endif
  qInfo() << mInstance << callJavaName << className;
  return false;
}

// 重载：返回 int
int Method::getJavaFuncInt(QString mInstance, QString callJavaName,
                           QString className) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    // return instance.callMethod<int>(callJavaName.toUtf8().constData(),
    // "()I");
    return static_cast<int>(
        instance.callMethod<jint>(callJavaName.toUtf8().constData(), "()I"));
  }
#endif
  qInfo() << mInstance << callJavaName << className;
  return 0;
}

// 重载：返回 double
double Method::getJavaFuncDouble(QString mInstance, QString callJavaName,
                                 QString className) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    // return instance.callMethod<double>(callJavaName.toUtf8().constData(),
    //                                    "()D");
    return static_cast<double>(
        instance.callMethod<jdouble>(callJavaName.toUtf8().constData(), "()D"));
  }
#endif
  qInfo() << mInstance << callJavaName << className;
  return 0.0;
}

// 重载：返回 QStringList（Java返回ArrayList<String>）
QStringList Method::getJavaFuncStringList(QString mInstance,
                                          QString callJavaName,
                                          QString className) {
#ifdef Q_OS_ANDROID
  QString c1, c2;
  c1 = "com/x/" + className;
  c2 = "Lcom/x/" + className + ";";
  QJniObject instance = QJniObject::getStaticObjectField(
      c1.toUtf8().constData(), mInstance.toUtf8().constData(),
      c2.toUtf8().constData());
  if (instance.isValid()) {
    // QJniObject jList = instance.callMethod<QJniObject>(
    //     callJavaName.toUtf8().constData(), "()Ljava/util/ArrayList;");
    QJniObject jList = instance.callObjectMethod(
        callJavaName.toUtf8().constData(), "()Ljava/util/ArrayList;");
    if (!jList.isValid())
      return {};

    // int size = jList.callMethod<int>("size", "()I");
    int size = static_cast<int>(jList.callMethod<jint>("size", "()I"));

    QStringList res;
    for (int i = 0; i < size; ++i) {
      // QJniObject elem =
      //     jList.callMethod<QJniObject>("get", "(I)Ljava/lang/Object;", i);
      QJniObject elem =
          jList.callObjectMethod("get", "(I)Ljava/lang/Object;", i);
      if (elem.isValid())
        res << elem.toString();
    }
    return res;
  }
#endif
  qInfo() << mInstance << callJavaName << className;
  return {};
}

void Method::openBackupList(QStringList list1) {
#ifdef Q_OS_ANDROID

  QJniObject activity = QNativeInterface::QAndroidApplication::context();

  QJniObject jArrayList("java/util/ArrayList", "()V");

  for (const QString &item : list1) {
    QJniObject jItem = QJniObject::fromString(item);
    bool ok = static_cast<bool>(jArrayList.callMethod<jboolean>(
        "add", "(Ljava/lang/Object;)Z", jItem.object()));
  }

  activity.callMethod<void>("openBackupList", "(Ljava/util/ArrayList;)V",
                            jArrayList.object());
#endif
}
