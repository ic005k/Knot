#include "EmbeddingEngine.h"

#include <QByteArray>
#include <QDebug>
#include <QElapsedTimer>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "lib/llama.cpp/include/llama.h"

EmbeddingEngine::EmbeddingEngine(const QString &ggufPath) {
  static const bool s_envInit = []() {
    qputenv("LLAMA_NO_FUSED_OPS", "1");
    return true;
  }();
  Q_UNUSED(s_envInit);

  std::string path = ggufPath.toUtf8().toStdString();

  // ========== 模型参数 ==========
  llama_model_params model_params = llama_model_default_params();
  model_params.n_gpu_layers = 99;
  model_params.check_tensors = true;

  m_model = llama_model_load_from_file(path.c_str(), model_params);
  if (!m_model) {
    qCritical() << "[EmbeddingEngine] Failed to load model:" << ggufPath;
    return;
  }

  // ========== 上下文参数 ==========
  llama_context_params ctx_params = llama_context_default_params();
  ctx_params.embeddings = true;
  ctx_params.n_threads = 4;

  const uint32_t trainCtx = llama_model_n_ctx_train(m_model);
  const uint32_t maxReasonableCtx = 8192;
  ctx_params.n_ctx = std::min(trainCtx, maxReasonableCtx);

  // ubatch 绑定训练上下文，防止 GGML_ASSERT 越界
  ctx_params.n_ubatch = trainCtx;

  ctx_params.n_seq_max = 16;

  m_ctx = llama_init_from_model(m_model, ctx_params);
  if (!m_ctx) {
    qCritical() << "[EmbeddingEngine] Failed to create context";
    llama_model_free(m_model);
    m_model = nullptr;
    return;
  }

  m_maxTokens = static_cast<int>(ctx_params.n_ctx) - 2;

  qDebug() << "[EmbeddingEngine] ✅ Initialized"
           << "| train_ctx:" << trainCtx << "| actual_ctx:" << ctx_params.n_ctx
           << "| n_ubatch:" << ctx_params.n_ubatch
           << "| n_seq_max:" << ctx_params.n_seq_max
           << "| maxTokens:" << m_maxTokens;
}

EmbeddingEngine::~EmbeddingEngine() {
  if (m_ctx)
    llama_free(m_ctx);
  if (m_model)
    llama_model_free(m_model);
}

bool EmbeddingEngine::isValid() const {
  return m_model != nullptr && m_ctx != nullptr;
}

QVector<float> EmbeddingEngine::encode(const QString &text) {
  QMutexLocker locker(&m_mutex);

  QVector<float> result;
  if (!isValid())
    return result;

  std::string input = text.toUtf8().toStdString();
  const llama_vocab *vocab = llama_model_get_vocab(m_model);

  // 1. 预查询所需 token 数量
  int needed = llama_tokenize(vocab, input.c_str(), input.size(), nullptr, 0,
                              false, true);
  if (needed == 0) {
    qWarning() << "[ENCODE] tokenize 结果为空";
    return result;
  }
  int total_tokens = (needed < 0) ? -needed : needed;

  // 2. 分配完整缓冲区，一次性完成 tokenize
  std::vector<llama_token> all_tokens(total_tokens);
  int actual = llama_tokenize(vocab, input.c_str(), input.size(),
                              all_tokens.data(), total_tokens, false, true);
  if (actual <= 0) {
    qWarning() << "[ENCODE] 正式 tokenize 失败, ret:" << actual;
    return result;
  }
  all_tokens.resize(actual);

  // 3. token 层面截断
  if (static_cast<int>(all_tokens.size()) > m_maxTokens) {
    qDebug() << "[ENCODE] ⚠ 截断 tokens:" << all_tokens.size() << "→"
             << m_maxTokens;
    all_tokens.resize(m_maxTokens);
  }

  int n_tokens = static_cast<int>(all_tokens.size());
  int dim = llama_model_n_embd(m_model);

  // ================================================================
  // 4. 新版 API：构建 llama_batch_ext
  // ================================================================
  llama_batch_ext *batch = llama_batch_ext_init(m_ctx);
  if (!batch) {
    qWarning() << "[ENCODE] llama_batch_ext_init 失败";
    return result;
  }

  for (int i = 0; i < n_tokens; i++) {
    int idx = llama_batch_ext_add_token(batch, 0, all_tokens[i]);
    if (idx < 0) {
      qWarning() << "[ENCODE] add_token 失败 at index" << i << "rc:" << idx
                 << "（-1 批次满 / -2 非法 token / -3 非法 seq_id）";
      llama_batch_ext_free(batch);
      return result;
    }

    llama_pos pos = i;
    if (!llama_batch_ext_set_pos(batch, idx, &pos)) {
      qWarning() << "[ENCODE] set_pos 失败 at index" << idx;
      llama_batch_ext_free(batch);
      return result;
    }

    // 单条 encode 中，所有 token 都标记为输出（与你原有逻辑一致）
    if (!llama_batch_ext_set_output_embd(batch, idx, true)) {
      qWarning() << "[ENCODE] set_output_embd 失败 at index" << idx;
      llama_batch_ext_free(batch);
      return result;
    }
  }

  QElapsedTimer timer;
  timer.start();

  // ================================================================
  // 5. 执行 encode
  // ================================================================
  int rc = llama_process(m_ctx, LLAMA_PROCESS_TYPE_ENCODE, batch);

  qDebug() << "[ENCODE] process rc:" << rc << ", tokens:" << n_tokens
           << ", 耗时:" << timer.elapsed() << "ms";

  if (rc != 0) {
    qWarning() << "[ENCODE] llama_process 失败! rc:" << rc;
    llama_batch_ext_free(batch);
    return result;
  }

  // 6. 提取 embedding（这部分完全不变）
  const float *emb = llama_get_embeddings_seq(m_ctx, 0);
  if (!emb) {
    qWarning() << "[ENCODE] embeddings_seq 返回空指针!";
    llama_batch_ext_free(batch);
    return result;
  }

  result.resize(dim);
  std::memcpy(result.data(), emb, dim * sizeof(float));

  float norm = 0.0f;
  for (int i = 0; i < dim; ++i)
    norm += result[i] * result[i];
  norm = std::sqrt(norm);
  if (norm > 1e-6f) {
    for (int i = 0; i < dim; ++i)
      result[i] /= norm;
  }

  llama_batch_ext_free(batch);
  return result;
}

std::vector<llama_token>
EmbeddingEngine::tokenizeText(const QString &text) const {
  std::vector<llama_token> result;
  if (!isValid())
    return result;

  std::string input = text.toUtf8().toStdString();
  const llama_vocab *vocab = llama_model_get_vocab(m_model);

  int needed = llama_tokenize(vocab, input.c_str(), input.size(), nullptr, 0,
                              false, true);
  if (needed == 0)
    return result;

  int total_tokens = (needed < 0) ? -needed : needed;
  result.resize(total_tokens);

  int actual = llama_tokenize(vocab, input.c_str(), input.size(), result.data(),
                              total_tokens, false, true);
  if (actual <= 0) {
    qWarning() << "[TOKENIZE] 失败, ret:" << actual;
    return {};
  }
  result.resize(actual);
  return result;
}

QVector<float>
EmbeddingEngine::encodeTokens(const std::vector<llama_token> &tokens) {
  QMutexLocker locker(&m_mutex);

  QVector<float> result;
  if (!isValid() || tokens.empty())
    return result;

  int n_tokens = static_cast<int>(tokens.size());
  int dim = llama_model_n_embd(m_model);

  // ================================================================
  // 新版 API：构建 llama_batch_ext
  // ================================================================
  llama_batch_ext *batch = llama_batch_ext_init(m_ctx);
  if (!batch) {
    qWarning() << "[ENCODE_TOKENS] llama_batch_ext_init 失败";
    return result;
  }

  for (int i = 0; i < n_tokens; i++) {
    int idx = llama_batch_ext_add_token(batch, 0, tokens[i]);
    if (idx < 0) {
      qWarning() << "[ENCODE_TOKENS] add_token 失败 at index" << i
                 << "rc:" << idx;
      llama_batch_ext_free(batch);
      return result;
    }

    llama_pos pos = i;
    if (!llama_batch_ext_set_pos(batch, idx, &pos)) {
      qWarning() << "[ENCODE_TOKENS] set_pos 失败 at index" << idx;
      llama_batch_ext_free(batch);
      return result;
    }

    if (!llama_batch_ext_set_output_embd(batch, idx, true)) {
      qWarning() << "[ENCODE_TOKENS] set_output_embd 失败 at index" << idx;
      llama_batch_ext_free(batch);
      return result;
    }
  }

  // ================================================================
  // 执行 encode
  // ================================================================
  int rc = llama_process(m_ctx, LLAMA_PROCESS_TYPE_ENCODE, batch);

  if (rc != 0) {
    qWarning() << "[ENCODE_TOKENS] llama_process 失败! rc:" << rc;
    llama_batch_ext_free(batch);
    return result;
  }

  // 提取 embedding（与 encode 完全一致）
  const float *emb = llama_get_embeddings_seq(m_ctx, 0);
  if (!emb) {
    qWarning() << "[ENCODE_TOKENS] embeddings_seq 返回空指针!";
    llama_batch_ext_free(batch);
    return result;
  }

  result.resize(dim);
  std::memcpy(result.data(), emb, dim * sizeof(float));

  float norm = 0.0f;
  for (int i = 0; i < dim; ++i)
    norm += result[i] * result[i];
  norm = std::sqrt(norm);
  if (norm > 1e-6f) {
    for (int i = 0; i < dim; ++i)
      result[i] /= norm;
  }

  llama_batch_ext_free(batch);
  return result;
}

QString
EmbeddingEngine::detokenize(const std::vector<llama_token> &tokens) const {
  if (!isValid() || tokens.empty())
    return {};

  const llama_vocab *vocab = llama_model_get_vocab(m_model);
  std::string result;
  result.reserve(tokens.size() * 4);

  for (llama_token tok : tokens) {
    char buf[256];
    int len = llama_token_to_piece(vocab, tok, buf, sizeof(buf), 0, true);
    if (len > 0) {
      result.append(buf, len);
    }
  }
  return QString::fromUtf8(result.c_str(), static_cast<int>(result.size()));
}

int EmbeddingEngine::embeddingDimension() const {
  if (!m_model)
    return 0;
  return llama_model_n_embd(m_model);
}

int EmbeddingEngine::maxTokens() const { return m_maxTokens; }

std::vector<QVector<float>>
EmbeddingEngine::encodeBatch(const QStringList &texts, int maxBatchSize) {
  QMutexLocker locker(&m_mutex);
  std::vector<QVector<float>> results(texts.size());
  if (!isValid() || texts.isEmpty())
    return results;

  const int dim = llama_model_n_embd(m_model);

  const llama_vocab *vocab = llama_model_get_vocab(m_model);
  const uint32_t n_ubatch = llama_n_ubatch(m_ctx);

  // ========================================================================
  // 1. 预 tokenize + 截断（不变）
  // ========================================================================
  struct TextInfo {
    int originalIdx;
    std::vector<llama_token> tokens;
  };

  std::vector<TextInfo> allInfos;
  allInfos.reserve(texts.size());

  for (int i = 0; i < texts.size(); ++i) {
    std::string input = texts[i].toUtf8().toStdString();

    TextInfo info{i, {}};
    int needed = llama_tokenize(vocab, input.c_str(), input.size(), nullptr, 0,
                                false, true);
    int tokCount = (needed < 0) ? -needed : needed;

    if (tokCount > 0) {
      info.tokens.resize(tokCount);
      int actual = llama_tokenize(vocab, input.c_str(), input.size(),
                                  info.tokens.data(), tokCount, false, true);
      if (actual > 0) {
        info.tokens.resize(actual);
        if (static_cast<uint32_t>(info.tokens.size()) > n_ubatch) {
          qDebug() << "[BATCH_ENCODE] ⚠ 文本" << i << "tokens("
                   << info.tokens.size() << ") > n_ubatch(" << n_ubatch
                   << "), 截断";
          info.tokens.resize(n_ubatch);
        }
      }
    }
    allInfos.push_back(std::move(info));
  }

  // ========================================================================
  // 2. 按 token 数降序排序（不变）
  // ========================================================================
  std::sort(allInfos.begin(), allInfos.end(),
            [](const TextInfo &a, const TextInfo &b) {
              return a.tokens.size() > b.tokens.size();
            });

  // ========================================================================
  // 3. 双指针装箱 + Encode 循环
  // ========================================================================
  std::vector<bool> visited(allInfos.size(), false);
  int processed = 0;
  const int total = static_cast<int>(allInfos.size());

  while (processed < total) {
    std::vector<int> batchIndices;
    batchIndices.reserve(maxBatchSize);

    int left = -1;
    int right = total - 1;

    for (int k = 0; k < total; ++k) {
      if (!visited[k]) {
        left = k;
        break;
      }
    }
    if (left < 0)
      break;

    while (right >= left && visited[right])
      --right;

    uint32_t batchTokens = 0;

    while (left <= right &&
           static_cast<int>(batchIndices.size()) < maxBatchSize) {
      uint32_t longTokens = static_cast<uint32_t>(allInfos[left].tokens.size());

      if (batchTokens + longTokens <= n_ubatch) {
        batchTokens += longTokens;
        batchIndices.push_back(left);
        visited[left] = true;
        ++processed;
        ++left;

        while (left <= right && visited[left])
          ++left;

        while (right >= left &&
               static_cast<int>(batchIndices.size()) < maxBatchSize &&
               !visited[right]) {
          uint32_t shortTokens =
              static_cast<uint32_t>(allInfos[right].tokens.size());
          if (batchTokens + shortTokens <= n_ubatch) {
            batchTokens += shortTokens;
            batchIndices.push_back(right);
            visited[right] = true;
            ++processed;
            --right;
            while (right >= left && visited[right])
              --right;
          } else {
            break;
          }
        }
      } else {
        break;
      }
    }

    if (batchIndices.empty()) {
      for (int k = 0; k < total; ++k) {
        if (!visited[k]) {
          batchIndices.push_back(k);
          visited[k] = true;
          ++processed;
          break;
        }
      }
      if (batchIndices.empty())
        break;
    }

    int curBatch = static_cast<int>(batchIndices.size());

    // ================================================================
    // 4. 新版 API：构建 llama_batch_ext（多序列）
    // ================================================================
    llama_batch_ext *batch = llama_batch_ext_init(m_ctx);
    if (!batch) {
      qWarning() << "[BATCH_ENCODE] llama_batch_ext_init 失败，跳过本批";
      continue;
    }

    bool batchBuildOk = true;
    int seqIdx = 0;

    for (int infoIdx : batchIndices) {
      const auto &toks = allInfos[infoIdx].tokens;
      for (int t = 0; t < static_cast<int>(toks.size()); ++t) {
        int idx = llama_batch_ext_add_token(batch, seqIdx, toks[t]);
        if (idx < 0) {
          qWarning() << "[BATCH_ENCODE] add_token 失败 seq:" << seqIdx
                     << "token_idx:" << t << "rc:" << idx;
          batchBuildOk = false;
          break;
        }

        llama_pos pos = t;
        if (!llama_batch_ext_set_pos(batch, idx, &pos)) {
          qWarning() << "[BATCH_ENCODE] set_pos 失败 seq:" << seqIdx
                     << "token_idx:" << t;
          batchBuildOk = false;
          break;
        }

        // Encoder 模式下每个 token 都标记为输出，消除
        // "embeddings required but some input tokens were not marked as
        // outputs"
        if (!llama_batch_ext_set_output_embd(batch, idx, true)) {
          qWarning() << "[BATCH_ENCODE] set_output_embd 失败 seq:" << seqIdx
                     << "token_idx:" << t;
          batchBuildOk = false;
          break;
        }
      }
      if (!batchBuildOk)
        break;
      seqIdx++;
    }

    if (!batchBuildOk) {
      llama_batch_ext_free(batch);
      continue;
    }

    // ================================================================
    // 5. 清理 memory + Encode
    // ================================================================
    auto *mem = llama_get_memory(m_ctx);
    if (mem)
      llama_memory_clear(mem, true);

    QElapsedTimer timer;
    timer.start();
    int rc = llama_process(m_ctx, LLAMA_PROCESS_TYPE_ENCODE, batch);
    qint64 elapsed = timer.elapsed();

    if (rc == 0) {
      // ============================================================
      // 6. 提取结果并映射回原始索引（不变）
      // ============================================================
      int outSeqIdx = 0;
      for (int infoIdx : batchIndices) {
        const float *emb = llama_get_embeddings_seq(m_ctx, outSeqIdx);
        if (emb) {
          QVector<float> vec(dim);
          std::memcpy(vec.data(), emb, dim * sizeof(float));

          float norm = 0.0f;
          for (int d = 0; d < dim; ++d)
            norm += vec[d] * vec[d];
          norm = std::sqrt(norm);
          if (norm > 1e-6f)
            for (int d = 0; d < dim; ++d)
              vec[d] /= norm;

          results[allInfos[infoIdx].originalIdx] = std::move(vec);
        }
        outSeqIdx++;
      }
    } else {
      qWarning() << "[BATCH_ENCODE] ❌ llama_process 失败 rc:" << rc
                 << "| seqs:" << curBatch << "| tokens:" << batchTokens;
    }

    qDebug() << "[BATCH_ENCODE] seqs:" << curBatch << "| tokens:" << batchTokens
             << "| 耗时:" << elapsed << "ms";

    llama_batch_ext_free(batch);
  }

  return results;
}