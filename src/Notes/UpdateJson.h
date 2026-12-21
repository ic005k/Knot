#include <QDebug>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSaveFile>
#include <QSet>
#include <algorithm>

// 整体替换白名单：状态快照型字段，不能做元素级合并（需支持恢复/清空）
static const QSet<QString> kFullReplaceKeys = {
    QStringLiteral("recycleBin"),
};

// 前置声明（mergeArray 内部会调用 mergeJson，定义在后）
static QJsonValue mergeJson(const QJsonValue &base, const QJsonValue &overlay,
                            const QString &arrayKeyField = QString());

static bool sameArrayElement(const QJsonValue &a, const QJsonValue &b,
                             const QString &keyField) {
  if (a.isObject() && b.isObject() && !keyField.isEmpty()) {
    const QJsonObject oa = a.toObject();
    const QJsonObject ob = b.toObject();
    if (oa.contains(keyField) && ob.contains(keyField))
      return oa.value(keyField) == ob.value(keyField);
  }
  return false;
}

static QJsonArray mergeArray(const QJsonArray &base, const QJsonArray &overlay,
                             const QString &keyField) {
  if (overlay.isEmpty())
    return base;
  if (base.isEmpty())
    return overlay;

  const QJsonValue firstOv = overlay.first();

  // 分支 1（新增）：标量数组 → 并集去重
  // needDelNotes 等多平台累积队列靠它保证条目不互相冲掉
  if (firstOv.isString() || firstOv.isDouble() || firstOv.isBool()) {
    QJsonArray result = base;
    for (const QJsonValue &v : overlay) {
      if (!result.contains(v))
        result.append(v);
    }
    return result;
  }

  // 分支 2：对象数组 + 有唯一键 → 按唯一键匹配，元素内部递归合并
  if (firstOv.isObject() && !keyField.isEmpty() &&
      firstOv.toObject().contains(keyField)) {
    QJsonArray result = base;
    for (const QJsonValue &ov : overlay) {
      bool merged = false;
      for (int i = 0; i < result.size(); ++i) {
        if (sameArrayElement(result.at(i), ov, keyField)) {
          result.replace(i, mergeJson(result.at(i), ov, keyField));
          merged = true;
          break;
        }
      }
      if (!merged)
        result.append(ov);
    }
    return result;
  }

  // 分支 3：兜底 → 按索引合并
  const int n = std::max(base.size(), overlay.size());
  QJsonArray result;
  for (int i = 0; i < n; ++i) {
    if (i < base.size() && i < overlay.size())
      result.append(mergeJson(base.at(i), overlay.at(i), keyField));
    else if (i < overlay.size())
      result.append(overlay.at(i));
    else
      result.append(base.at(i));
  }
  return result;
}

static QJsonValue mergeJson(const QJsonValue &base, const QJsonValue &overlay,
                            const QString &arrayKeyField) {
  if (overlay.isUndefined())
    return base;
  if (overlay.isNull())
    return base; // null 约定为"不修改"

  if (overlay.isObject() && base.isObject()) {
    QJsonObject result = base.toObject();
    const QJsonObject ov = overlay.toObject();
    for (auto it = ov.begin(); it != ov.end(); ++it) {
      const QString &k = it.key();
      if (kFullReplaceKeys.contains(k)) {
        // 白名单字段：整体替换（空数组 = 清空；null 已在上面拦截为"不修改"）
        result[k] = it.value();
      } else if (result.contains(k)) {
        result[k] = mergeJson(result[k], it.value(), arrayKeyField);
      } else {
        result[k] = it.value();
      }
    }
    return result;
  }

  if (overlay.isArray()) {
    if (base.isArray())
      return mergeArray(base.toArray(), overlay.toArray(), arrayKeyField);
    return overlay;
  }

  // 标量：overlay 有值 → 覆盖
  return overlay;
}

bool mergeJsonFile(const QString &sourceFile, const QString &targetFile,
                   const QString &arrayKeyField = QString()) {
  // ---- 读 source ----
  QFile sf(sourceFile);
  if (!sf.open(QIODevice::ReadOnly)) {
    qWarning() << "open source fail" << sourceFile;
    return false;
  }
  const QByteArray sBytes = sf.readAll();
  sf.close();

  QJsonParseError err1{};
  const QJsonDocument srcDoc = QJsonDocument::fromJson(sBytes, &err1);
  if (err1.error != QJsonParseError::NoError) {
    qWarning() << "source json parse error:" << err1.errorString();
    return false;
  }

  // ---- 读 target（不存在或 0 字节视作 {}） ----
  QJsonDocument tgtDoc;
  if (QFile::exists(targetFile)) {
    QFile tf(targetFile);
    if (!tf.open(QIODevice::ReadOnly)) {
      qWarning() << "open target fail" << targetFile;
      return false;
    }
    const QByteArray tBytes = tf.readAll();
    tf.close();
    if (!tBytes.trimmed().isEmpty()) {
      QJsonParseError err2{};
      tgtDoc = QJsonDocument::fromJson(tBytes, &err2);
      if (err2.error != QJsonParseError::NoError) {
        qWarning() << "target json parse error:" << err2.errorString();
        return false;
      }
    }
  }

  QJsonValue baseVal = tgtDoc.isObject()  ? QJsonValue(tgtDoc.object())
                       : tgtDoc.isArray() ? QJsonValue(tgtDoc.array())
                                          : QJsonValue(QJsonObject());
  QJsonValue srcVal = srcDoc.isObject()  ? QJsonValue(srcDoc.object())
                      : srcDoc.isArray() ? QJsonValue(srcDoc.array())
                                         : QJsonValue(QJsonObject());

  // ---- 合并 ----
  QJsonValue merged;
  if ((baseVal.isObject() && srcVal.isObject()) ||
      (baseVal.isArray() && srcVal.isArray()))
    merged = mergeJson(baseVal, srcVal, arrayKeyField);
  else
    merged = srcVal;

  // ---- 原子写回 ----
  QJsonDocument outDoc;
  if (merged.isObject())
    outDoc.setObject(merged.toObject());
  else if (merged.isArray())
    outDoc.setArray(merged.toArray());

  QSaveFile out(targetFile);
  if (!out.open(QIODevice::WriteOnly)) {
    qWarning() << "open write fail" << targetFile;
    return false;
  }
  out.write(outDoc.toJson(QJsonDocument::Indented));
  if (!out.commit()) {
    qWarning() << "commit fail" << targetFile;
    return false;
  }
  return true;
}