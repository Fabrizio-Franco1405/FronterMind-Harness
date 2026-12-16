
#include "HfSearchCache.h"

namespace fm::hub {

HfSearchCache::HfSearchCache(int maxEntries, int ttlSeconds)
    : m_maxEntries(maxEntries), m_ttlSeconds(ttlSeconds) {}

std::optional<QList<HfModelSummary>> HfSearchCache::getExact(const QString &query) const {
    const QString key = query.trimmed().toLower();
    auto it = m_map.find(key);
    if (it == m_map.end()) return std::nullopt;

    if (it->timestamp.secsTo(QDateTime::currentDateTimeUtc()) > m_ttlSeconds) {
        m_map.erase(it);
        m_lru.remove(key);
        return std::nullopt;
    }

    m_lru.remove(key);
    m_lru.push_front(key);
    return it->results;
}

QList<HfModelSummary> HfSearchCache::getPrefixFiltered(const QString &query) const {
    const QString key = query.trimmed().toLower();
    if (key.isEmpty()) return {};

    // Busca el prefijo más largo ya cacheado y filtra en memoria (<1 ms)
    for (int len = key.size() - 1; len >= 2; --len) {
        const QString prefix = key.left(len);
        auto cached = getExact(prefix);
        if (!cached.has_value()) continue;

        QList<HfModelSummary> filtered;
        for (const auto &m : *cached) {
            if (m.id.contains(key, Qt::CaseInsensitive) || m.name.contains(key, Qt::CaseInsensitive)) {
                filtered.append(m);
            }
        }
        if (!filtered.isEmpty()) return filtered;
    }
    return {};
}

void HfSearchCache::put(const QString &query, const QList<HfModelSummary> &results) {
    const QString key = query.trimmed().toLower();
    m_map[key] = Entry{results, QDateTime::currentDateTimeUtc()};
    m_lru.remove(key);
    m_lru.push_front(key);

    while (static_cast<int>(m_lru.size()) > m_maxEntries) {
        const QString oldest = m_lru.back();
        m_lru.pop_back();
        m_map.remove(oldest);
    }
}

void HfSearchCache::clear() {
    m_map.clear();
    m_lru.clear();
}

} // namespace fm::hub

