
#pragma once

#include "HubTypes.h"
#include <QHash>
#include <QDateTime>
#include <optional>
#include <list>

namespace fm::hub {

class HfSearchCache {
public:
    explicit HfSearchCache(int maxEntries = 64, int ttlSeconds = 300);

    std::optional<QList<HfModelSummary>> getExact(const QString &query) const;
    QList<HfModelSummary> getPrefixFiltered(const QString &query) const;
    void put(const QString &query, const QList<HfModelSummary> &results);
    void clear();

private:
    struct Entry {
        QList<HfModelSummary> results;
        QDateTime timestamp;
    };

    int m_maxEntries;
    int m_ttlSeconds;
    mutable QHash<QString, Entry> m_map;
    mutable std::list<QString> m_lru;
};

} // namespace fm::hub

