#include <QDebug>
#include <QFile>
#include <QObject>
#include <QSettings>

#include "MainWindow.h"
#include "defines.h"

#ifdef Q_OS_ANDROID

static void JavaNotify_8();

static void JavaNotify_10();

static void JavaNotify_14();

static void JavaNotify_15();
static void JavaNotify_16();
static void JavaNotify_17();
static void JavaNotify_18();
static void JavaNotify_19();
static void JavaNotify_20(JNIEnv *env, jclass clazz, jstring sentence);

// AI Link Native方法声明（标准JNI静态方法参数）
static void generateAiLinkMetadata(JNIEnv *env, jclass clazz,
                                   jstring noteFullText, jint cursorPos);

// 安卓笔记编辑调用C++获取链接内容进行预览
static jstring nativeParsePreview(JNIEnv *env, jclass clazz, jstring lineText,
                                  jint cursorPos);

static void sendQuestionToCpp(JNIEnv *env, jclass clazz, jstring questionText);

static void PublicJavaCallCpp(JNIEnv *env, jclass clazz, jstring type);

extern void applyAndroidFont();

#endif

#ifdef Q_OS_ANDROID

static void JavaNotify_8() {
  qDebug() << "C++ JavaNotify_8 (JNI thread)";

  // ✅ 将整个处理逻辑派发到 Qt 主线程
  QMetaObject::invokeMethod(
      qApp,
      []() {
        if (!isInitThemeEnd) {
          isNeedExecDeskShortcut = true;
          return;
        }

        bool isInstanceValid = m_Method->getJavaFuncBool(
            "mInstance", "isInstanceValid", "MainEntrance");
        if (!isMainTop)
          return;

        // ✅ 现在在主线程中，QTimer 能正常触发
        QTimer::singleShot(100, mw_one, []() { mw_one->execDeskShortcut(); });
      },
      Qt::QueuedConnection);
}

static void JavaNotify_10() {
  // Open Book
  QMetaObject::invokeMethod(
      qApp, []() { m_Reader->btnOpen_clicked(); }, Qt::QueuedConnection);

  qDebug() << "C++ JavaNotify_10";
}

static void JavaNotify_14() {
  QString flag = m_Method->getDateTimeFlag();
  // UI逻辑通过invokeMethod抛到UI主线程执行
  QMetaObject::invokeMethod(
      qApp,
      [=]() {
        if (flag == "todo") {
          mw_one->m_TodoAlarm->setDateTime();
        } else if (flag == "gpslist") {
          // m_Steps->ui->btnGetGpsListData->click();
        } else {
          mw_one->m_DateSelector->ui->btnOk->click();
        }
      },
      Qt::QueuedConnection);

  qDebug() << "C++ JavaNotify_14";
}

static void JavaNotify_15() {
  qDebug() << "C++ JavaNotify_15";

  if (mw_one != nullptr) {
    mw_one->emitAndroidBackSignal();
  }
}

static void JavaNotify_16() {
  QTimer::singleShot(100, mw_one, []() { m_Notes->refreshNote(); });

  qDebug() << "C++ JavaNotify_16";
}

static void JavaNotify_17() {
  // QTimer::singleShot(100, mw_one, []() { m_NotesList->clickNoteList(); });
  qDebug() << "C++ JavaNotify_17";
}

static void JavaNotify_18() {
  // 屏幕熄了（锁屏）
  QTimer::singleShot(100, mw_one, []() {

  });

  qDebug() << "C++ JavaNotify_18";
}

static void JavaNotify_19() {
  // TTS播放长文本完成
  QMetaObject::invokeMethod(
      qApp,
      []() { // mw_one->ui->btnStopSpeak->click();
      },
      Qt::QueuedConnection);
  qDebug() << "C++ JavaNotify_19";
}

static void JavaNotify_20(JNIEnv *env, jclass clazz, jstring sentence) {
  Q_UNUSED(clazz);

  if (isPDF)
    return;

  // 👇 【安全第一步】先在当前JNI线程把字符串转好
  if (!sentence) {
    qDebug() << "JavaNotify_20: 空句子";
    return;
  }

  const char *utf8 = env->GetStringUTFChars(sentence, nullptr);
  QString currentSentence = QString::fromUtf8(utf8);
  env->ReleaseStringUTFChars(sentence, utf8);

  // 👇 【安全第二步】只把 QString 抛到主线程
  QTimer::singleShot(100, mw_one, [=]() {
    qDebug() << "TTS 朗读句子：" << currentSentence;

    if (mw_one && m_Reader) {
      m_Reader->setTtsCurrentSentence(currentSentence);
    }
  });
}

// ===================== AI Link 生成入口 =====================
static void generateAiLinkMetadata(JNIEnv *env, jclass clazz,
                                   jstring noteFullText, jint cursorPos) {
  Q_UNUSED(clazz);
  // 1. 安全转换Java字符串为Qt字符串，释放JNI引用
  QString fullText;
  if (noteFullText != nullptr) {
    const char *utf8Text = env->GetStringUTFChars(noteFullText, nullptr);
    fullText = QString::fromUtf8(utf8Text);
    env->ReleaseStringUTFChars(noteFullText, utf8Text);
  }
  int cursorIndex = (int)cursorPos;
  qDebug() << "收到AI链接生成请求，光标位置：" << cursorIndex << "文本长度："
           << fullText.size();

  // 2. 启动独立子线程执行AI耗时推理（阻塞JNI会导致ANR）
  std::thread aiWorkThread([fullText, cursorIndex]() {
    QString result = m_Notes->getCursorPosText(fullText, cursorIndex, 10);
    qDebug() << "Android前后各取10各字词：" << result;

    m_Notes->isAndroidAILinkGen = true;
    m_NotesList->startVectorSerach(result);
  });
  // 分离线程，自动回收资源
  aiWorkThread.detach();
}

// Java: public static native String nativeParsePreview(String lineText);
// JNI签名：(Ljava/lang/String;)Ljava/lang/String;
static jstring nativeParsePreview(JNIEnv *env, jclass clazz, jstring lineText,
                                  jint cursorPos) {
  Q_UNUSED(clazz);

  // JNI 字符串转换必须在当前 JNI 线程完成
  QString inputText;
  if (lineText != nullptr) {
    const char *utf8Raw = env->GetStringUTFChars(lineText, nullptr);
    inputText = QString::fromUtf8(utf8Raw);
    env->ReleaseStringUTFChars(lineText, utf8Raw);
  }

  int pos = static_cast<int>(cursorPos);

  qDebug() << "[Preview-JNI] IN:" << inputText << "cursorPos:" << pos;

  // 强制在主线程执行，使用值捕获避免悬垂引用
  QString parseResult;
  bool invoked = QMetaObject::invokeMethod(
      m_Notes, // ✅ 直接使用全局 m_Notes 作为目标对象
      [inputText, pos]() -> QString {
        try {
          return m_Notes->parsePreviewData(inputText, pos);
        } catch (const std::exception &ex) { // ✅ 改名避免混淆，且 ex 是 catch
                                             // 块局部变量，无需捕获
          qDebug() << "[Preview-JNI] EXCEPTION:" << ex.what();
        } catch (...) {
          qDebug() << "[Preview-JNI] UNKNOWN EXCEPTION";
        }
        return QString();
      },
      Qt::BlockingQueuedConnection,
      &parseResult // ✅ 通过返回值参数接收结果
  );

  if (!invoked) {
    qWarning() << "[Preview-JNI] invokeMethod FAILED!";
    parseResult = QString();
  }

  qDebug() << "[Preview-JNI] OUT:" << parseResult;

  if (parseResult.isEmpty()) {
    return nullptr;
  }
  return env->NewStringUTF(parseResult.toUtf8().constData());
}

static void sendQuestionToCpp(JNIEnv *env, jclass clazz, jstring questionText) {
  Q_UNUSED(env);
  Q_UNUSED(clazz);
  QString question;

  if (questionText != nullptr) {
    const char *str = env->GetStringUTFChars(questionText, nullptr);
    question = QString::fromUtf8(str);
    env->ReleaseStringUTFChars(questionText, str);
  }

  qDebug() << "[JNI] sendQuestionToCpp:" << question;

  isAndroidAIQA = true;

  // ========== 业务入口 =========================
  // 异步投递到主线程，JNI 线程立即返回，不阻塞
  bool invoked = QMetaObject::invokeMethod(
      mw_one,
      [question]() {
        try {
          mw_one->aiChatQuery(question);
        } catch (const std::exception &ex) {
          qDebug() << "[AI-JNI] EXCEPTION:" << ex.what();
        } catch (...) {
          qDebug() << "[AI-JNI] UNKNOWN EXCEPTION";
        }
      },
      Qt::QueuedConnection // ← 关键：异步，不阻塞 JNI 线程
  );

  if (!invoked) {
    qWarning() << "[AI-JNI] invokeMethod FAILED!";
  }
  // =======================================================
}

void notesBridge(const QString &strType) {
  if (strType == "gen_cursor_text") {
    safeDelayedInvoke(100, []() { m_NotesList->genCursorText(); });
  }

  if (strType == "exec_desktop_shortcut") {
    JavaNotify_8();
  }

  if (strType == "insert_image_to_note") {
    m_Notes->insertImage(privateDir + "receive_share_pic.png", true);
  }

  if (strType == "javaNoteToQMLNote") {
    QTimer::singleShot(100, mw_one, [=]() {
      if (m_Notes != nullptr && m_NotesList != nullptr) {
        m_Notes->javaNoteToQMLNote();
      }
    });
  }

  // Notes Recyclebin ////////////////////////////////////////////////
  if (strType.startsWith("note_recycle_bin_restore|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      QStringList list1;
      for (int i = 0; i < list.count(); i++) {
        if (i != 0)
          list1.append(list.at(i));
      }
      m_NotesList->restoreToNotes(list1);
    });
  }

  if (strType.startsWith("note_recycle_bin_delete|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      QStringList list1;
      for (int i = 0; i < list.count(); i++) {
        if (i != 0)
          list1.append(list.at(i));
      }
      m_NotesList->delRecycleBinNotes(list1);
    });
  }

  if (strType == "note_recyclebin_back") {
    QTimer::singleShot(100, mw_one, [=]() {

    });
  }

  // Notes/////////////////////////////////////////////////////////////

  if (strType == "note_import") {
    safeDelayedInvoke(100, [strType]() {
      m_Method->closeMainEntranceWindow();
      m_NotesList->on_btnImport_clicked();
    });
  }

  if (strType.startsWith("note_export|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        m_Method->closeMainEntranceWindow();
        int idx = list.at(1).toInt();
        m_NotesList->on_btnExport_clicked(idx);
      }
    });
  }

  if (strType.startsWith("note_export_pdf|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        m_Method->closeMainEntranceWindow();
        int idx = list.at(1).toInt();
        m_Notes->on_btnPDF_clicked();
      }
    });
  }

  if (strType.startsWith("note_rename|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 3) {
        int idx = list.at(1).toInt();
        QString name = list.at(2);

        m_NotesList->renameNote(name, idx);
      }
    });
  }

  if (strType.startsWith("note_ai_rename|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->execAiReanme();
      }
    });
  }

  if (strType.startsWith("note_delete|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->delNote(idx);
      }
    });
  }

  if (strType.startsWith("note_relation_graph|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->on_actionRelationshipGraph();
      }
    });
  }

  if (strType.startsWith("note_view_graph|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        currentMDFile = iniDir + list.at(1);
        m_Notes->previewNote();
      }
    });
  }

  if (strType.startsWith("note_edit_graph|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        currentMDFile = iniDir + list.at(1);
        QFileInfo fi(currentMDFile);
        if (!fi.exists())
          return;

        m_Notes->openEditUI();
      }
    });
  }

  if (strType.startsWith("note_open_history|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->on_actionModificationHistory();
      }
    });
  }

  if (strType.startsWith("note_history_oldtext|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->newtextToOldtextFromDiffStr(idx);
      }
    });
  }

  if (strType.startsWith("note_history_select|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int idx = list.at(1).toInt();
        m_NotesList->showJavaDiff(idx);
      }
    });
  }

  if (strType.startsWith("note_share|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      int index = list.at(1).toInt();
      QString note_name = list.at(2);
      QString org_note_file = MyAllNotes.at(index);
      QString new_note_file = bakfileDir + note_name + ".md";
      if (QFile::exists(new_note_file))
        QFile::remove(new_note_file);
      QFile::copy(org_note_file, new_note_file);

      qInfo() << "org_note_file=" << org_note_file
              << "new_note_file=" << new_note_file;

      mw_one->m_ReceiveShare->shareImage(QObject::tr("Share to"), new_note_file,
                                         "*/*");
    });
  }

  if (strType == "notes_statistics") {
    QTimer::singleShot(100, mw_one,
                       [=]() { m_NotesList->on_actionStatistics(); });
  }

  if (strType == "note_create_new") {
    QTimer::singleShot(100, mw_one, [=]() { m_NotesList->newCreateNote(); });
  }

  if (strType == "back_note") {
    QTimer::singleShot(100, mw_one, [=]() {
      mw_one->backNoteList();
      m_Method->openMainEntranceWindow();
    });
  }

  if (strType.startsWith("note_click|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();
        m_NotesList->clickNoteList(index);
      }
    });
  }

  if (strType == "note_search") {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list;
      m_Method->openActivity("openNoteSearchActivity", list);
    });
  }

  if (strType.startsWith("note_exact_search|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        QString kw = list.at(1).trimmed();
        m_NotesList->startFind(kw);
      }
    });
  }

  if (strType.startsWith("note_ai_search|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        QString kw = list.at(1).trimmed();
        m_NotesList->onSearchTextChanged(kw);
      }
    });
  }

  if (strType.startsWith("note_view|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();
        m_Notes->previewNote();
      }
    });
  }

  if (strType.startsWith("note_search_view|==|") ||
      strType.startsWith("recent_note_view|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        QString filePath = list.at(1);
        currentMDFile = filePath;
        m_Notes->previewNote();
      }
    });
  }

  if (strType.startsWith("note_edit|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();
        m_Notes->openEditUI();
      }
    });
  }

  if (strType.startsWith("recent_note_edit|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        currentMDFile = list.at(1);
        m_Notes->openEditUI();
      }
    });
  }

  if (strType.startsWith("note_search_edit|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 3) {
        mw_one->isOpenSearchResult = true;
        mw_one->mySearchText = list.at(1);

        currentMDFile = list.at(2);
        m_Notes->openEditUI();
      }
    });
  }

  if (strType.startsWith("note_favorite")) {
    QTimer::singleShot(100, mw_one, [=]() { mw_one->btnRecentOpen_clicked(); });
  }

  if (strType.startsWith("note_open_recycle")) {
    QTimer::singleShot(100, mw_one, [=]() { m_NotesList->loadAllRecycle(); });
  }
}

void mainmenuBridge(const QString &strType) {
  // MainMenu==========================================================

  if (strType.startsWith("add_tab_confirm|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString name = list.at(1);
      QTimer::singleShot(100, mw_one, [name]() {
        mw_one->addMyTab(name);
        m_Method->refreshMainEntranceCards();
      });
    }
  }

  if (strType.startsWith("rename_tab_confirm|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString newName = list.at(1);
      QTimer::singleShot(100, mw_one, [newName]() {
        mw_one->renameTab(newName);
        m_Method->refreshMainEntranceCards();
      });
    }
  }

  if (strType.startsWith("delete_tab_confirm|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 3) {
      // QString rawItem = list.at(1);
      // QString flag = list.at(2);
      QTimer::singleShot(100, mw_one, []() {
        mw_one->delTab();
        m_Method->refreshMainEntranceCards();
      });
    }
  }

  if (strType == "menu_id_export_data") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->on_actionExport_Data_triggered(); });
  }
  if (strType == "menu_id_import_data") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->on_actionImport_Data_triggered(); });
  }
  if (strType == "menu_id_preference") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->on_actionPreferences_triggered(); });
  }
  if (strType == "menu_id_cloud_backup_restore") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->on_actionCloudBackupData(); });
  }
  if (strType == "menu_id_backup_file_list") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_BakFileList->loadBakFile(); });
  }
  if (strType == "menu_id_tab_recycle_bin") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_MainHelper->openTabRecycle(); });
  }
  if (strType == "menu_id_about") {
    QTimer::singleShot(100, mw_one, [=]() { mw_one->on_actionAbout(); });
  }

  // Tab Recyclebin //////////////////////////////////////////////
  if (strType.startsWith("tab_recycle_bin_delete|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      // QString tabName = list.at(1);
      QString tabFilePath = list.at(2);
      mw_one->m_MainHelper->delTabRecycleFile(tabFilePath);
    });
  }

  if (strType.startsWith("tab_recycle_bin_restore|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      QString tabName = list.at(1);
      QString tabFilePath = list.at(2);
      mw_one->m_MainHelper->restoreTabRecycleFile(tabName, tabFilePath);
    });
  }
}

void todoBridge(const QString &strType) {
  // Todo ========================================================
  if (strType == "back_todo") {
    QTimer::singleShot(100, mw_one, [=]() { mw_one->m_Todo->closeTodo(); });
  }

  if (strType == "todo_recycle") {
    safeDelayedInvoke(100, []() { mw_one->m_Todo->on_btnRecycle(); });
  }

  if (strType == "todo_recycle_clearall") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_Todo->clearAllRecycle(); });
  }

  if (strType.startsWith("todo_recycle_del|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { mw_one->m_Todo->delItemRecycle(index); });
    }
  }

  if (strType.startsWith("todo_recycle_restore|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString todoContent = list.at(1);
      QTimer::singleShot(100, mw_one, [todoContent]() {
        mw_one->m_Todo->addToList(todoContent, false);
      });
    }
  }

  if (strType.startsWith("todo_add|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString todoContent = list.at(1);
      QTimer::singleShot(100, mw_one, [todoContent]() {
        mw_one->m_Todo->addToList(todoContent, true);
      });
    }
  }

  if (strType.startsWith("todo_high|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { mw_one->m_Todo->on_btnHigh(index); });
    }
  }

  if (strType.startsWith("todo_low|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { mw_one->m_Todo->on_btnLow(index); });
    }
  }

  if (strType.startsWith("todo_confirm_edit|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 3) {
      int index = list.at(1).toInt();
      QString strText = list.at(2);
      QTimer::singleShot(100, mw_one, [index, strText]() {
        mw_one->m_Todo->modifyTodoText(index, strText);
      });
    }
  }

  if (strType.startsWith("todo_done|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { mw_one->m_Todo->addToRecycle(index); });
    }
  }

  if (strType.startsWith("todo_alarm|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { mw_one->m_Todo->on_btnSetTime(index); });
    }
  }

  if (strType.startsWith("todo_alarm_set|==|")) {
    QStringList parts = strType.split("|==|");
    // 校验参数数量：todo_alarm_set + w1~w7(7个) + y mon d h m(5个)
    // 一共13项
    if (parts.size() == 13) {
      bool w1 = parts[1].toInt() != 0;
      bool w2 = parts[2].toInt() != 0;
      bool w3 = parts[3].toInt() != 0;
      bool w4 = parts[4].toInt() != 0;
      bool w5 = parts[5].toInt() != 0;
      bool w6 = parts[6].toInt() != 0;
      bool w7 = parts[7].toInt() != 0;

      int y = parts[8].toInt();
      int mon = parts[9].toInt();
      int d = parts[10].toInt();
      int h = parts[11].toInt();
      int m = parts[12].toInt();

      // 切到UI线程执行业务接口
      QTimer::singleShot(100, mw_one, [=]() {
        mw_one->m_Todo->on_SetAlarm(w1, w2, w3, w4, w5, w6, w7, y, mon, d, h,
                                    m);
      });
    }
  }

  if (strType == "todo_alarm_delete") {
    QTimer::singleShot(100, mw_one, []() { mw_one->m_Todo->on_DelAlarm(); });
  }

  if (strType == "exec_alarm_notification") {
    QString strTime0 = mw_one->m_Todo->strAlarmTime;
    QString strText0 = mw_one->m_Todo->strAlarmText;
    QString strTodoAlarmActiveTime0 =
        QDateTime::currentDateTime().toString("yyyy-MM-dd  HH:mm:ss");

    mw_one->m_Todo->refreshAlarm();

    QStringList list;
    list.append(strTime0);
    list.append(strText0);
    list.append(strTodoAlarmActiveTime0);
    m_Method->openActivity("openTodoReminderActivity", list);
  }
}

void readerBridge(const QString &strType) {
  // 打开书籍文件
  // ////////////////////////////////////////////////////////
  if (strType == "read_book_file") {
    QTimer::singleShot(100, mw_one, [=]() {
      QString bookfile = m_Method->getTempSwapStr();
      QFileInfo fi(bookfile);
      QString suffix = fi.suffix().toLower();
      if (suffix != "txt" && suffix != "mobi" && suffix != "pdf" &&
          suffix != "xps" && suffix != "oxps" && suffix != "epub" &&
          suffix != "fb2" && suffix != "cbz" && suffix != "cbt") {
        return;
      }
      m_Reader->startOpenFile(bookfile);
    });
  }

  // 从安卓文件选择器打开本地书籍
  if (strType == "open_local_book_file") {
    QTimer::singleShot(100, mw_one, [=]() { m_Reader->openBookByLocal(); });
  }

  if (strType.contains("open_book_uri|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        QString bookUri = list.at(1);
        m_Reader->startOpenFile(bookUri);
      }
    });
  }

  if (strType.contains("remove_read_list|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();

        m_Reader->removeBookList(index);
      }
    });
  }

  if (strType == "clear_reader_records") {
    QString c_name = m_Method->getTempSwapStr();
    m_Reader->clearReaderRecords(c_name);
  }

  if (strType == "back_read_list") {
    QTimer::singleShot(100, mw_one, [=]() { m_Reader->closeReadList(); });
  }

  if (strType.contains("pdf_save_note|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      // pdf_save_note|==|{searchContext}|==|{keyword}|==|{noteContent}|==|currentPage
      QStringList list = strType.split("|==|");

      if (list.count() == 6) {
        QString searchContext = list.at(1);
        QString keyword = list.at(2);
        QString noteContent = list.at(3);
        QString currentPage = list.at(4);
        QString bookmark = list.at(5);
        m_Reader->saveReadNote(searchContext, keyword, noteContent, currentPage,
                               bookmark);
      }
    });
  }

  if (strType.contains("pdf_note_update|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      // pdf_note_update|==|{noteId}|==|{searchContext}|==|{keyword}|==|noteContent
      QStringList list = strType.split("|==|");

      if (list.count() == 5) {
        QString noteId = list.at(1);
        QString searchContext = list.at(2);
        QString keyword = list.at(3);
        QString noteContent = list.at(4);

        m_Reader->updateReadNote(noteId, searchContext, keyword, noteContent);
      }
    });
  }

  if (strType.contains("pdf_note_delete|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        QString noteId = list.at(1);
        m_Reader->delReadNote(noteId);
      }
    });
  }

  if (strType.contains("pdf_ai_search|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");
      if (list.count() == 2) {
        QString selectedText = list.at(1);
        m_Reader->isAIReaderExplanation = true;
        mw_one->btnAIBookExplanation_clicked(selectedText);
      }
    });
  }

  if (strType.contains("open_reading_notes|==|")) {
    QTimer::singleShot(100, mw_one, [=]() { m_Reader->readReadNote(); });
  }

  // txt to epub
  // /////////////////////////////////////////////////////////////
  if (strType.startsWith("txt_convert_to_epub|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString file = fileName; // list.at(1);

      QTimer::singleShot(100, mw_one,
                         [file]() { m_Reader->setEpubDataToJava(file); });
    }
  }
}

void addEventBridge(const QString &strType) {
  // 增加事件记录////////////////////////////////////////////////////////////
  if (strType == "add_event_record") {
    QTimer::singleShot(100, mw_one, [=]() {
      if (mw_one && mw_one->m_EditRecord) {
        mw_one->m_EditRecord->on_btnOk_clicked();
      }
    });
  }

  if (strType == "cancel_add_event_record") {
    QTimer::singleShot(100, mw_one, [=]() {
      // m_Method->execJavaFunc("mInstance", "closeWindow", "MyEventActivity");
      if (mw_one->ui->frameMain->isHidden()) {
        m_Method->refreshMainEntranceCards();
      }
    });
  }

  if (strType == "open_category_dialog") {
    QTimer::singleShot(100, mw_one, [=]() {
      mw_one->m_EditRecord->showCategorySelectDialog();
    });
  }

  if (strType.contains("category_delete|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();

        m_CategoryList->ui->listWidget->setCurrentRow(index);
        m_CategoryList->on_btnDel_clicked();
        mw_one->m_EditRecord->showCategorySelectDialog();
      }
    });
  }

  if (strType.contains("category_rename|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 3) {
        int index = 0;
        index = list.at(1).toInt();
        QString newName = list.at(2).trimmed();
        m_CategoryList->ui->listWidget->setCurrentRow(index);
        m_CategoryList->on_Rename(index, newName);
        mw_one->m_EditRecord->showCategorySelectDialog();
      }
    });
  }

  if (strType == "select_tab") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_MainHelper->selectTab(); });
  }
}

void maineventBridge(const QString &strType) {
  // 主入口 ==============================================
  if (strType == "mainentrance_destroy") {
    QTimer::singleShot(100, mw_one, [=]() {

    });
  }

  if (strType.contains("maintab_selected|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();
        mw_one->clickMainTab(index);

        qInfo() << "当前被点击的卡片：" << index;
      }
    });
  }

  // 主事件////////////////////////////////////////////////////////////

  if (strType.contains("get_maindatedetail|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = 0;
        index = list.at(1).toInt();
        mw_one->clickMainDate(index);
        m_Method->clickMainDateData(index);
      }
    });
  }

  if (strType.contains("open_report|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list;
      m_Method->openActivity("openDataReportActivity", list);
      QString y, m;
      y = QString::number(QDate::currentDate().year());
      m = QString("%1").arg(QDate::currentDate().month(), 2, 10, QChar('0'));

      mw_one->m_Report->getData(y, m);
    });
  }

  if (strType.contains("data_report_year|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        QString y = list.at(1);
        mw_one->m_Report->getData(y);
      }
    });
  }

  if (strType.contains("data_report_ym|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        QString ym = list.at(1);
        QStringList l0 = ym.split("-");
        mw_one->m_Report->getData(l0.at(0).trimmed(), l0.at(1).trimmed());
      }
    });
  }

  if (strType.contains("data_report_range|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 3) {
        QString q1 = list.at(1);
        QString q2 = list.at(2);
        QStringList l1 = q1.split("-");
        QStringList l2 = q2.split("-");
        int y1, m1, d1, y2, m2, d2;
        y1 = l1.at(0).toInt();
        m1 = l1.at(1).toInt();
        d1 = l1.at(2).toInt();
        y2 = l2.at(0).toInt();
        m2 = l2.at(1).toInt();
        d2 = l2.at(2).toInt();
        mw_one->m_Report->getData(y1, m1, d1, y2, m2, d2);
      }
    });
  }

  if (strType.contains("data_report_detail|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        int index = list.at(1).toInt();
        mw_one->m_Report->getDetail(index);
      }
    });
  }

  if (strType.contains("data_report_category")) {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_Report->on_btnCategory_clicked(); });
  }

  if (strType.startsWith("data_category_ai_analysis")) {
    QTimer::singleShot(100, mw_one, [=]() {
      // AI分析分类统计的业务逻辑
      mw_one->btnAIReportAnalysis_clicked();
    });
  }

  if (strType.startsWith("data_category_detail|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString categoryName = list.at(1);
      // 业务逻辑，打开该分类详细
      mw_one->m_Report->on_CateOk(categoryName);
    }
  }

  if (strType.contains("open_aifx|==|")) {
    QTimer::singleShot(100, mw_one, [=]() { mw_one->m_Report->aiAnalysis(); });
  }

  if (strType.contains("refresh_alldata")) {
    QTimer::singleShot(100, mw_one, [=]() {
      m_Method->refreshMainDate();
      m_Method->refreshMainDateDetail();
    });
  }

  if (strType.contains("edit_datadetail|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 3) {
        int index0 = 0;
        int index1 = 0;
        index0 = list.at(1).toInt();
        index1 = list.at(2).toInt();
        mw_one->m_EditRecord->reeditMainEventData(index0, index1);
      }
    });
  }

  if (strType.contains("del_datadetail")) {
    QTimer::singleShot(100, mw_one, [=]() { mw_one->btnDel_clicked(); });
  }

  if (strType.contains("add_datadetail")) {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_EditRecord->on_AddRecord(); });
  }
}

void maintoolbarBridge(const QString &strType) {
  // 主工具栏按钮=============================================
  if (strType == "topbtn_add") {
    isMainTop = false;

    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->m_EditRecord->on_AddRecord(); });
  }

  if (strType == "topbtn_upload") {
    QTimer::singleShot(100, mw_one,
                       [=]() { mw_one->ui->btnWebDAVBackup->click(); });
  }

  if (strType == "topbtn_search") {
    isMainTop = false;

    QTimer::singleShot(100, mw_one, [=]() {
      isMainTop = false;

      QStringList list;
      m_Method->openActivity("openMyEventSearchActivity", list);
    });
  }

  if (strType.startsWith("myevent_search|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString kw = list.at(1);
      QTimer::singleShot(100, mw_one,
                         [kw]() { mw_one->btnStartSearch_clicked(kw); });
    }
  }

  if (strType == "tab_reader") {
    isMainTop = false;

    safeDelayedInvoke(100, []() { m_Reader->openReader(); });
  }

  if (strType == "tab_todo") {
    isMainTop = false;

    QTimer::singleShot(100, mw_one, [=]() { mw_one->m_Todo->openTodo(); });
  }

  if (strType == "tab_notes") {
    isMainTop = false;

    QTimer::singleShot(100, mw_one, [=]() { m_Notes->openNotes(); });
  }

  if (strType == "tab_steps") {
    isMainTop = false;

    QTimer::singleShot(100, mw_one, [=]() { m_Steps->openStepsUI(); });
  }
}

void exerciseBridge(const QString &strType) {
  // 运动图表 ===================================================
  if (strType.startsWith("sport_select_ym|==|")) {
    QTimer::singleShot(100, mw_one, [=]() {
      QStringList list = strType.split("|==|");

      if (list.count() == 2) {
        QString str_ym = list.at(1);
        QStringList list1 = str_ym.split("-");
        int y = list1.at(0).toInt();
        int m = list1.at(1).toInt();
        m_Steps->nYear = y;
        m_Steps->nMonth = m;
        m_Steps->loadGpsList(y, m);
        m_Steps->refreshSportChart(m_Steps->listText, m_Steps->m_Speed,
                                   m_Steps->m_Altitude);
      }
    });
  }

  if (strType.startsWith("sport_chart_track|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { m_Steps->getGpsTrack(index); });
    }
  }

  if (strType.startsWith("sport_chart_path|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      int index = list.at(1).toInt();
      QTimer::singleShot(100, mw_one,
                         [index]() { m_Steps->getRouteList(index); });
    }
  }

  if (strType.startsWith("sport_select_year|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString y = QString::number(m_Steps->nYear);
      int m = m_Steps->nMonth;
      QTimer::singleShot(100, mw_one,
                         [y, m]() { m_Steps->getMySportData(y, 0); });
    }
  }

  if (strType == "step_ai_analyse") {
    QTimer::singleShot(100, mw_one, []() { mw_one->btnAISteps_clicked(); });
  }

  if (strType == "update_steps") {
    m_Steps->updateHardSensorSteps();
  }
}

void systemBridge(const QString &strType) {
  if (strType == "goto_receive_share") {
    safeDelayedInvoke(100, []() { mw_one->m_ReceiveShare->goReceiveShare(); });
  }

  if (strType == "JavaNotify_4") {
    bool isBackMain = false;
    QJniObject activity =
        QJniObject(QNativeInterface::QAndroidApplication::context());
    if (activity.isValid()) {
      jboolean result = activity.callMethod<jboolean>("getIsBackMainUI", "()Z");
      activity.callMethod<void>("setIsBackMainUI", "(Z)V", false);
      isBackMain = result;
    }

    if (!isBackMain) {
      mw_one->setMini();
    }

    qDebug() << "C++ JavaNotify_4";
  }

  if (strType == "refresh_font_size") {
    // 实时刷新字号
    if (mw_one->initMain)
      return;

    QMetaObject::invokeMethod(
        qApp,
        []() {
          applyAndroidFont();
          qInfo() << "[Font] Real-time refresh triggered by system "
                     "fontScale change";
        },
        Qt::QueuedConnection);
  }

  if (strType == "exit_full_screen") {
    QMetaObject::invokeMethod(
        mw_one,
        []() {
          m_Method->exitSystemFullscreen();

          if (isAndroid) {
            m_Reader->openReadListWindow(m_Reader->bookList);
            m_Method->execJavaFunc("mInstance", "refreshBookList",
                                   "ReadListActivity", m_Reader->bookList);
          } else {
            m_Reader->getReadList();
          }
        },
        Qt::QueuedConnection);

    qDebug() << "退出全屏模式";
  }
}

void backuplistBridge(const QString &strType) {
  if (strType == "backup_create") {
    QMetaObject::invokeMethod(
        mw_one, []() { mw_one->on_actionExport_Data_triggered(); },
        Qt::QueuedConnection);
  }

  if (strType == "backup_list_back") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_Method->refreshMainEntranceCards(); },
        Qt::QueuedConnection);
  }

  if (strType == "backup_restore_external") {
    QMetaObject::invokeMethod(
        mw_one, []() { mw_one->on_actionImport_Data_triggered(); },
        Qt::QueuedConnection);
  }

  if (strType.startsWith("backup_share|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString fname = list.at(1);
      QTimer::singleShot(100, mw_one, [fname]() {
        QString zipfile = bakfileDir + fname;
        mw_one->m_ReceiveShare->shareImage(QObject::tr("Share to"), zipfile,
                                           "*/*");
      });
    }
  }

  if (strType.startsWith("backup_restore|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString fname = list.at(1);
      QTimer::singleShot(100, mw_one, [fname]() {
        QString zipfile = bakfileDir + fname;
        mw_one->m_MainHelper->importBakFileList(zipfile);
      });
    }
  }
}

void sportBridge(const QString &strType) {
  if (strType == "sport_list_back") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_Method->refreshMainEntranceCards(); },
        Qt::QueuedConnection);
  }

  if (strType == "sport_ai") {
    QMetaObject::invokeMethod(
        mw_one, []() { mw_one->on_btnAIExerciseSuggestions_clicked(); },
        Qt::QueuedConnection);
  }

  if (strType == "sport_option") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_StepsOptions->init(); }, Qt::QueuedConnection);
  }

  if (strType == "sport_list") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_Steps->on_btnList_clicked(); }, Qt::QueuedConnection);
  }

  if (strType == "sport_step") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_Steps->on_btnStepCount_clicked(); },
        Qt::QueuedConnection);
  }

  if (strType == "sport_map") {
    QMetaObject::invokeMethod(
        mw_one, []() { m_Steps->on_btnMap_clicked(); }, Qt::QueuedConnection);
  }

  if (strType.startsWith("sport_start|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString stype = list.at(1);
      QTimer::singleShot(100, mw_one, [stype]() {
        nSportType = stype.toInt();
        m_Steps->startRecordMotion();
      });
    }
  }

  if (strType.startsWith("sport_stop")) {
    safeDelayedInvoke(100, []() { m_Steps->stopRecordMotion(); });
  }

  if (strType.startsWith("sport_voice|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString schecked = list.at(1);
      QTimer::singleShot(100, mw_one, [schecked]() {
        int nchecked = schecked.toInt();
        m_Steps->on_chkPlayRunVoice_clicked(nchecked);
      });
    }
  }

  if (strType == "draw_steps_chart") {
    m_Steps->updateHardSensorSteps();
  }
}

void sportoptionBridge(const QString &strType) {
  if (strType.startsWith("sport_option_correct|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString value = list.at(1);
      QTimer::singleShot(100, mw_one, [value]() {
        m_StepsOptions->totalCorrection(value.toDouble());
      });
    }
  }

  if (strType.startsWith("sport_option_test_key|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QString value = list.at(1);
      QTimer::singleShot(100, mw_one,
                         [value]() { m_StepsOptions->testMapKey(value); });
    }
  }

  if (strType.startsWith("sport_option_apply_key")) {
    safeDelayedInvoke(100, []() { m_StepsOptions->on_btnWeb_clicked(); });
  }

  if (strType.startsWith("sport_option_save|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 6) {
      QTimer::singleShot(100, mw_one, [list]() {
        QString thresh, stepLen, dist, key, mapProvider;
        thresh = list.at(1);
        stepLen = list.at(2);
        dist = list.at(3);
        key = list.at(4);
        mapProvider = list.at(5);
        QSettings Reg(iniDir + "gpslist.ini", QSettings::IniFormat);
        Reg.setValue("GPS/StepsThreshold", thresh);
        Reg.setValue("GPS/StepsLength", stepLen);
        // Reg.setValue("/GPS/TotalDistance", dist);
        Reg.setValue("/Map/MapKey", key);
        if (mapProvider == "0") {
          Reg.setValue("/Map/MapType1", 1);
          Reg.setValue("/Map/MapType2", 0);
        } else {
          Reg.setValue("/Map/MapType1", 0);
          Reg.setValue("/Map/MapType2", 1);
        }
        Reg.sync();

        m_Steps->setMapKey();
        m_Steps->getAddress(25.0217, 98.4464);
      });
    }
  }
}

void aboutBridge(const QString &strType) {
  if (strType == "about_back") {
    QMetaObject::invokeMethod(
        mw_one,
        []() {
          isAboutVisible = false;
          m_Method->refreshMainEntranceCards();
        },
        Qt::QueuedConnection);
  }

  if (strType.startsWith("about_report")) {
    safeDelayedInvoke(100,
                      []() { mw_one->m_AboutThis->on_btnHomePage_clicked(); });
  }

  if (strType.startsWith("about_download_latest")) {
    safeDelayedInvoke(
        100, []() { mw_one->m_AboutThis->on_btnDownloadUP_clicked(); });
  }

  if (strType.startsWith("about_check_update")) {
    safeDelayedInvoke(
        100, []() { mw_one->m_AboutThis->on_btnCheckUpdate_clicked(); });
  }

  if (strType.startsWith("about_download_latest")) {
    safeDelayedInvoke(100, []() { mw_one->m_AboutThis->show_download(); });
  }

  if (strType.startsWith("about_view_log")) {
    safeDelayedInvoke(100,
                      []() { mw_one->m_AboutThis->on_btnViewLog_clicked(); });
  }

  if (strType.startsWith("progress_cancel")) {
    safeDelayedInvoke(100, []() {
      mw_one->m_AboutThis->m_AutoUpdate->on_btnCancel_clicked();
    });
  }
}

void preferenceBridge(const QString &strType) {
  if (strType.startsWith("pref_back_save|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 6) {
      QTimer::singleShot(100, mw_one, [list]() {
        QString maxcon = list.at(1);
        iniPreferences->setValue("/Options/maxcon", maxcon);
        mw_one->m_Preferences->ui->editConcurrency->setText(maxcon);
        iniPreferences->setValue(
            "/Options/aiindex",
            mw_one->m_Preferences->ui->cboxEndpoint->currentIndex());
        iniPreferences->setValue("/Options/localmodel", list.at(5));
        iniPreferences->sync();

        m_Method->refreshMainEntranceCards();
        m_NotesList->rebuilderNotesVector();
      });
    }
  }

  if (strType.startsWith("pref_api_item_click|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QTimer::singleShot(100, mw_one, [list]() {
        int index = list.at(1).toInt();
        mw_one->m_Preferences->selAIAPI(index);
      });
    }
  }

  if (strType.startsWith("pref_local_item_click|==|")) {
    QStringList list = strType.split("|==|");
    if (list.size() == 2) {
      QTimer::singleShot(100, mw_one, [list]() {
        int index = list.at(1).toInt();
        mw_one->m_Preferences->selLocalModel(index);
      });
    }
  }

  if (strType.startsWith("pref_select_model")) {
    safeDelayedInvoke(
        100, []() { mw_one->m_Preferences->on_btnAISelect_clicked(); });
  }

  if (strType.startsWith("pref_delete_model")) {
    safeDelayedInvoke(100,
                      []() { mw_one->m_Preferences->on_btnDel_clicked(); });
  }

  if (strType.startsWith("pref_test_api|==|")) {
    QStringList list = strType.split("|==|");
    safeDelayedInvoke(100, [list]() {
      QString v2, v3, v4;
      v2 = list.at(2);
      v3 = list.at(3);
      v4 = list.at(4);
      mw_one->m_Preferences->ui->editEndpoint->setText(v2);
      mw_one->m_Preferences->ui->editAIKey->setText(v3);
      mw_one->m_Preferences->ui->editAIModelID->setText(v4);
      mw_one->m_Preferences->on_btnAITest_clicked();
    });
  }

  if (strType.startsWith("pref_download_model")) {
    safeDelayedInvoke(
        100, []() { mw_one->m_Preferences->on_btnDownloadModel_clicked(); });
  }

  if (strType.startsWith("pref_local_model_click")) {
    safeDelayedInvoke(
        100, []() { mw_one->m_Preferences->on_btnSelectModel_clicked(); });
  }
}

void cloudbackupBridge(const QString &strType) {
  if (strType.startsWith("cloud_close_save|==|")) {
    QStringList list = strType.split("|==|");
    safeDelayedInvoke(100, [list]() {
      QString v2 = list.at(2);
      QString v3 = list.at(3);
      if (v2 == v3) {
        mw_one->ui->editPassword->setText(v2.trimmed());
        mw_one->ui->editValidate->setText(v3.trimmed());
      }
      QString v1 = list.at(1);
      bool is_check;
      if (v1 == "1")
        is_check = true;
      else
        is_check = false;
      mw_one->ui->chkZip->setChecked(is_check);
      qInfo() << "Data encryption=" << mw_one->ui->chkZip->isChecked();

      mw_one->m_Preferences->saveOptions();

      QString v4 = list.at(4);
      mw_one->ui->cboxWebDAV->setCurrentText(v4.trimmed());

      QString v5 = list.at(5);
      mw_one->ui->editWebDAVUsername->setText(v5.trimmed());

      QString v6 = list.at(6);
      mw_one->ui->editWebDAVPassword->setText(v6.trimmed());

      QString v7 = list.at(7);
      mw_one->ui->chkAutoSync->setChecked(v7.toInt());

      m_CloudBackup->save_WebDav();

      m_Method->refreshMainEntranceCards();
    });
  }

  if (strType.startsWith("webdav_list_click|==|")) {
    QStringList list = strType.split("|==|");
    safeDelayedInvoke(100, [list, strType]() {
      qInfo() << strType << list;
      QString arg1 = list.at(1);
      m_CloudBackup->changeComBoxWebDAV(arg1);
    });
  }

  if (strType.startsWith("webdav_test|==|")) {
    QStringList list = strType.split("|==|");
    safeDelayedInvoke(100, [list]() {
      QString v4 = list.at(4);
      mw_one->ui->cboxWebDAV->setCurrentText(v4.trimmed());

      QString v5 = list.at(5);
      mw_one->ui->editWebDAVUsername->setText(v5.trimmed());

      QString v6 = list.at(6);
      mw_one->ui->editWebDAVPassword->setText(v6.trimmed());

      mw_one->on_btnTestWebDav_clicked();
    });
  }

  if (strType.startsWith("cloud_backup")) {
    safeDelayedInvoke(100, []() { mw_one->on_btnWebDAVBackup_clicked(); });
  }

  if (strType.startsWith("cloud_android_upload")) {
    safeDelayedInvoke(100, []() { m_CloudBackup->uploadData(); });
  }

  if (strType.startsWith("cloud_restore")) {
    safeDelayedInvoke(100, []() { mw_one->on_btnWebDAVRestore_clicked(); });
  }

  if (strType.startsWith("cloud_download_android")) {
    safeDelayedInvoke(100, []() { m_CloudBackup->webDAVRestoreData(); });
  }

  if (strType.startsWith("import_data_android")) {
    safeDelayedInvoke(100, []() {
      m_Method->execJavaFunc("mInstance", "showAiLoadingDialog",
                             "CloudBackupActivity");
      mw_one->m_MainHelper->importBakFileList(zipfile);
    });
  }

  if (strType.startsWith("webdav_select")) {
    safeDelayedInvoke(100, []() { mw_one->refreshWebDAVList(); });
  }
}

static void PublicJavaCallCpp(JNIEnv *env, jclass clazz, jstring type) {
  Q_UNUSED(clazz);
  QString strType;
  if (type != nullptr) {
    const char *raw = env->GetStringUTFChars(type, nullptr);
    strType = QString::fromUtf8(raw);
    env->ReleaseStringUTFChars(type, raw);
  }
  // qDebug() << "[JNI] PublicJavaCallCpp:" << strType;

  // JNI线程立即返回，业务切Qt主线程执行
  bool invoked = QMetaObject::invokeMethod(
      mw_one,
      [strType]() {
        try {
          cloudbackupBridge(strType);

          preferenceBridge(strType);

          aboutBridge(strType);

          sportoptionBridge(strType);

          sportBridge(strType);

          backuplistBridge(strType);

          systemBridge(strType);

          notesBridge(strType);

          readerBridge(strType);

          addEventBridge(strType);

          maineventBridge(strType);

          maintoolbarBridge(strType);

          mainmenuBridge(strType);

          todoBridge(strType);

          exerciseBridge(strType);

          //===========================================================

          // qDebug() << "[PublicJavaCallCpp main thread] type:" << strType;
        } catch (const std::exception &ex) {
          qDebug() << "[PublicJavaCallCpp] EXCEPTION:" << ex.what();
        } catch (...) {
          qDebug() << "[PublicJavaCallCpp] UNKNOWN EXCEPTION";
        }
      },
      Qt::QueuedConnection);
  if (!invoked) {
    qWarning() << "[PublicJavaCallCpp] invokeMethod FAILED!";
  }
}

//============== JNI 方法注册数组  ===========================

static const JNINativeMethod gMethods15[] = {
    {"CallJavaNotify_15", "()V", (void *)JavaNotify_15}};

static const JNINativeMethod gMethods16[] = {
    {"CallJavaNotify_16", "()V", (void *)JavaNotify_16}};

static const JNINativeMethod gMethods17[] = {
    {"CallJavaNotify_17", "()V", (void *)JavaNotify_17}};

static const JNINativeMethod gMethods18[] = {
    {"CallJavaNotify_18", "()V", (void *)JavaNotify_18}};

static const JNINativeMethod gMethods19[] = {
    {"CallJavaNotify_19", "()V", (void *)JavaNotify_19}};

static const JNINativeMethod gMethods20[] = {
    {"CallJavaNotify_20", "(Ljava/lang/String;)V", (void *)JavaNotify_20}};

static const JNINativeMethod gMethodsAiLink[] = {
    {"generateAiLinkMetadata", "(Ljava/lang/String;I)V",
     (void *)generateAiLinkMetadata}};

static const JNINativeMethod gMethodsParsePreview[] = {
    {"nativeParsePreview", "(Ljava/lang/String;I)Ljava/lang/String;",
     (void *)nativeParsePreview}};

static const JNINativeMethod gMethodsSendQuestion[] = {
    {"sendQuestionToCpp", "(Ljava/lang/String;)V", (void *)sendQuestionToCpp}};

static const JNINativeMethod gMethodsPublicJavaCallCpp[] = {
    {"PublicJavaCallCpp", "(Ljava/lang/String;)V", (void *)PublicJavaCallCpp}};

///// 注册函数 //////////////////////////////////////////////////////////////

void RegJni15(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz";
      return;
    }
    jint mj = Environment->RegisterNatives(
        j_class, gMethods15, sizeof(gMethods15) / sizeof(gMethods15[0]));
    if (mj != JNI_OK) {
      qDebug() << "register native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives15 success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJni16(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz";
      return;
    }
    jint mj = Environment->RegisterNatives(
        j_class, gMethods16, sizeof(gMethods16) / sizeof(gMethods16[0]));
    if (mj != JNI_OK) {
      qDebug() << "register native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives16 success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJni17(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz";
      return;
    }
    jint mj = Environment->RegisterNatives(
        j_class, gMethods17, sizeof(gMethods17) / sizeof(gMethods17[0]));
    if (mj != JNI_OK) {
      qDebug() << "register native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives17 success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJni18(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz";
      return;
    }
    jint mj = Environment->RegisterNatives(
        j_class, gMethods18, sizeof(gMethods18) / sizeof(gMethods18[0]));
    if (mj != JNI_OK) {
      qDebug() << "register native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives18 success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJni19(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz";
      return;
    }
    jint mj = Environment->RegisterNatives(
        j_class, gMethods19, sizeof(gMethods19) / sizeof(gMethods19[0]));
    if (mj != JNI_OK) {
      qDebug() << "register native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives19 success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJni20(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment env;
    jclass cls = env->FindClass(myClassName);
    env->RegisterNatives(cls, gMethods20, 1);
  });
}

void RegJniAiLink(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz AiLink";
      return;
    }
    jint mj = Environment->RegisterNatives(j_class, gMethodsAiLink,
                                           sizeof(gMethodsAiLink) /
                                               sizeof(gMethodsAiLink[0]));
    if (mj != JNI_OK) {
      qDebug() << "register AiLink native method failed!";
      return;
    } else {
      qDebug() << "RegisterNatives AiLink success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJniParsePreview(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    const char *mClassName = myClassName;
    jclass j_class;
    j_class = Environment->FindClass(mClassName);
    if (j_class == nullptr) {
      qDebug() << "erro clazz ParsePreview";
      return;
    }
    jint mj = Environment->RegisterNatives(j_class, gMethodsParsePreview,
                                           sizeof(gMethodsParsePreview) /
                                               sizeof(gMethodsParsePreview[0]));
    if (mj != JNI_OK) {
      qDebug() << "register nativeParsePreview failed!";
      return;
    } else {
      qDebug() << "RegisterNatives ParsePreview success!";
    }
  });
  qDebug() << "++++++++++++++++++++++++";
}

void RegJniSendQuestion(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    jclass j_class = Environment->FindClass(myClassName);
    if (j_class == nullptr) {
      qDebug() << "error: find class failed sendQuestionToCpp";
      return;
    }

    jint ret = Environment->RegisterNatives(
        j_class, gMethodsSendQuestion,
        sizeof(gMethodsSendQuestion) / sizeof(gMethodsSendQuestion[0]));

    if (ret != JNI_OK) {
      qDebug() << "register sendQuestionToCpp failed";
    } else {
      qDebug() << "RegisterNatives sendQuestionToCpp success!";
    }
  });
}

void RegJniPublicJavaCallCpp(const char *myClassName) {
  QNativeInterface::QAndroidApplication::runOnAndroidMainThread([=]() {
    QJniEnvironment Environment;
    jclass j_class = Environment->FindClass(myClassName);
    if (j_class == nullptr) {
      qDebug() << "error: find class failed PublicJavaCallCpp";
      return;
    }
    jint ret =
        Environment->RegisterNatives(j_class, gMethodsPublicJavaCallCpp,
                                     sizeof(gMethodsPublicJavaCallCpp) /
                                         sizeof(gMethodsPublicJavaCallCpp[0]));
    if (ret != JNI_OK) {
      qDebug() << "register PublicJavaCallCpp failed";
    } else {
      qDebug() << "RegisterNatives PublicJavaCallCpp success!";
    }
  });
}

#endif

//=========================================================================
