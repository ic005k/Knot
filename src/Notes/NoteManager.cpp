#include "NoteManager.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "defines.h"

NoteManager::NoteManager(QObject *parent) : QObject(parent) {}

bool NoteManager::loadIndex(const QString &indexPath) {
  QFile file(indexPath);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    return false;
  }

  QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (doc.isNull()) {
    return false;
  }

  QJsonObject root = doc.object();
  // 检查版本（可选，用于后续兼容）
  if (root["version"].toDouble() != 1.0) {
    return false;
  }

  QJsonObject data = root["data"].toObject();
  m_metadataMap.clear();

  // 从JSON恢复元数据
  for (auto it = data.begin(); it != data.end(); ++it) {
    QString filePath = it.key();
    NoteMetadata metadata = NoteMetadata::fromJson(it.value().toObject());
    m_metadataMap.insert(normalizePath(filePath), metadata);
  }

  m_currentIndexPath = indexPath;

  emit indexReloaded(); // ✅ 通知外部全量刷新

  return true;
}

bool NoteManager::saveIndex() {
  QString indexPath; // = privateDir + "MyNoteNameIndex";

  QJsonObject root;
  root["version"] = 1.0;

  QJsonObject data;
  // 将元数据写入JSON
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    data.insert(it.key(), it.value().toJson());
  }
  root["data"] = data;

  QFile file(indexPath);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    return false;
  }

  file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  m_currentIndexPath = indexPath;
  return true;
}

QString NoteManager::getJsonData() {
  QJsonObject root;
  root["version"] = 1.0;
  QJsonObject data;
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    data.insert(it.key(), it.value().toJson());
  }
  root["data"] = data;
  QJsonDocument doc(root);
  // 返回格式化JSON字符串，供JNI传给Android Java层
  return doc.toJson(QJsonDocument::Indented);
}

QString NoteManager::getNoteTitle(const QString &filePath) const {
  QString normalized = normalizePath(filePath);
  if (m_metadataMap.contains(normalized)) {
    return m_metadataMap[normalized].title;
  }
  // 未找到时返回文件名作为默认标题
  return QFileInfo(filePath).baseName();
}

void NoteManager::setNoteTitle(const QString &filePath, const QString &title) {
  QString normalized = normalizePath(filePath);
  NoteMetadata metadata = m_metadataMap.value(normalized); // 不存在则返回默认值

  // ✅ 仅在标题实际发生变化时才更新并发送信号
  if (metadata.title != title) {
    metadata.title = title;
    m_metadataMap[normalized] = metadata;

    emit noteMetaChanged(normalized, metadata);
  }
}

NoteMetadata NoteManager::getNoteMetadata(const QString &filePath) const {
  return m_metadataMap.value(normalizePath(filePath));
}

// 获取所有笔记的标题（用于补全弹窗列表）
QStringList NoteManager::getAllNoteTitles() const {
  QStringList titles;
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    titles.append(it.value().title);
  }
  return titles;
}

// 根据标题 → 返回对应的笔记路径
QString NoteManager::getFilePathByTitle(const QString &title) const {
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    if (it.value().title == title) {
      return it.key(); // 返回完整路径
    }
  }
  return "";
}

/**
 * 输入关键词 → 返回所有匹配的标题列表（自动补全用）
 * @brief 搜索标题（自动补全 / 完整列表复用）
 * @note keyword 为空时返回全部标题，调用方按需自行守卫
 */
QStringList NoteManager::searchTitles(const QString &keyword) const {
  QStringList result;
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    if (it.value().title.contains(keyword, Qt::CaseInsensitive)) {
      result.append(it.value().title);
    }
  }
  return result;
}

void NoteManager::removeNote(const QString &filePath) {
  QString normalized = normalizePath(filePath);
  if (m_metadataMap.remove(normalized)) {
    emit noteRemoved(normalized);
  }
}

QList<QPair<QString, QString>>
NoteManager::searchTitleWithPath(const QString &keyword) const {
  QList<QPair<QString, QString>> result;
  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end(); ++it) {
    const QString &title = it.value().title;
    if (title.contains(keyword, Qt::CaseInsensitive)) {
      result.append({title, it.key()});
    }
  }
  return result;
}

// ✅ 线程安全快照：在主线程生成深拷贝，子线程只读遍历
QHash<QString, NoteMetadata> NoteManager::getMetadataSnapshot() const {
  return m_metadataMap; // QHash 值类型拷贝，天然深拷贝
}

// ✅ 纯内存反序列化，剥离文件 I/O
void NoteManager::loadMetadataFromJson(const QJsonObject &dataObj) {
  m_metadataMap.clear();

  QDir baseDir(iniDir); // ✅ 确保此处能访问到 iniDir

  for (auto it = dataObj.constBegin(); it != dataObj.constEnd(); ++it) {
    // ✅ 将相对路径还原为绝对路径
    // 例如: "memo/xxx.md" -> "/storage/emulated/0/KnotData/memo/xxx.md"
    QString absoluteKey = baseDir.filePath(it.key());

    NoteMetadata meta = NoteMetadata::fromJson(it.value().toObject());
    m_metadataMap.insert(absoluteKey, meta);
  }

  emit indexReloaded();
}

bool NoteManager::hasMetadata(const QString &filePath) const {
  // ✅ 与其他函数保持一致，统一转为绝对路径/标准路径后查询
  QString normalized = normalizePath(filePath);

  // qInfo() << "Checking:" << normalized << "Keys:" << m_metadataMap.keys(); //
  // 调试用
  return m_metadataMap.contains(normalized);
}

// 以实际文件列表（全局唯一）为准同步 metadataMap：
// 1) 剔除 map 中不在 files 里的残留 key
// 2) 为 files 中缺失的文件补默认 metadata
// 3) 不动 title（title 允许重复）
void NoteManager::pruneToFiles(const QStringList &files) {
  QSet<QString> valid;
  valid.reserve(files.size());
  for (const QString &f : files) {
    valid.insert(normalizePath(f)); // 直接归一，不 replace
  }

  for (auto it = m_metadataMap.begin(); it != m_metadataMap.end();) {
    if (!valid.contains(it.key()))
      it = m_metadataMap.erase(it);
    else
      ++it;
  }

  for (const QString &f : files) {
    QString key = normalizePath(f);
    if (!m_metadataMap.contains(key)) {
      NoteMetadata meta;
      meta.title = QFileInfo(f).baseName();
      m_metadataMap.insert(key, meta);
    }
  }

  emit indexReloaded();
}