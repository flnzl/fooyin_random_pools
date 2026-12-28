// SPDX-License-Identifier: GPL-3.0-or-later
#include "pools.h"

#include <core/scripting/scriptparser.h>
#include <core/scripting/trackqueryfilter.h>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Fooyin::RandomPools {
QByteArray toJson(const std::vector<PoolSet>& sets)
{
    QJsonArray array;
    for(const auto& set : sets) {
        QJsonArray pools;
        for(const auto& pool : set.pools) {
            pools.append(QJsonObject{{u"name"_s, pool.name},
                                     {u"source"_s, pool.source},
                                     {u"query"_s, pool.query},
                                     {u"groupBy"_s, pool.groupBy},
                                     {u"count"_s, pool.count},
                                     {u"enabled"_s, pool.enabled}});
        }
        array.append(QJsonObject{{u"playlist"_s, set.playlist},
                                 {u"autoRefill"_s, set.autoRefill},
                                 {u"threshold"_s, set.threshold},
                                 {u"poolsPerFill"_s, set.poolsPerFill},
                                 {u"noRepeat"_s, set.noRepeat},
                                 {u"pools"_s, pools}});
    }
    return QJsonDocument{array}.toJson(QJsonDocument::Compact);
}

std::vector<PoolSet> fromJson(const QByteArray& json)
{
    std::vector<PoolSet> sets;
    const QJsonArray array = QJsonDocument::fromJson(json).array();
    for(const auto& value : array) {
        const QJsonObject object = value.toObject();
        PoolSet set;
        set.playlist     = object["playlist"_L1].toString(set.playlist);
        set.autoRefill   = object["autoRefill"_L1].toBool(set.autoRefill);
        set.threshold    = object["threshold"_L1].toInt(set.threshold);
        set.poolsPerFill = object["poolsPerFill"_L1].toInt(set.poolsPerFill);
        set.noRepeat     = object["noRepeat"_L1].toInt(set.noRepeat);
        set.pools.clear();

        const QJsonArray pools = object["pools"_L1].toArray();
        for(const auto& poolValue : pools) {
            const QJsonObject item = poolValue.toObject();
            Pool pool;
            pool.name    = item["name"_L1].toString();
            pool.source  = item["source"_L1].toString();
            pool.query   = item["query"_L1].toString();
            pool.groupBy = item["groupBy"_L1].toString();
            pool.count   = item["count"_L1].toInt(pool.count);
            pool.enabled = item["enabled"_L1].toBool(true);
            set.pools.push_back(pool);
        }
        sets.push_back(set);
    }
    return sets;
}

QString queryError(const QString& query)
{
    if(query.trimmed().isEmpty()) {
        return {};
    }
    // fooyin silently treats an unparsable query as a plain text search, so check here
    ScriptParser parser;
    const ParsedScript parsed = parser.parseQuery(query);
    if(!ScriptParser::canEvaluateAsQuery(parsed) || !ScriptParser::containsQueryExpression(parsed)) {
        return parsed.errors.empty() ? u"not a query expression"_s : parsed.errors.front().message;
    }
    return {};
}

TrackList pick(const Pool& pool, const TrackList& source, QSet<QString>& excluded, std::mt19937& rng)
{
    if(pool.count <= 0 || !queryError(pool.query).isEmpty()) {
        return {};
    }

    TrackList matches = source;
    if(!pool.query.trimmed().isEmpty()) {
        TrackQueryFilter filter;
        matches = filter.filter(pool.query, source);
    }

    ScriptParser parser;
    std::vector<TrackList> groups;
    QHash<QString, size_t> groupIndex;

    for(const Track& track : matches) {
        const QString file = track.uniqueFilepath();
        if(excluded.contains(file)) {
            continue;
        }
        const QString key = pool.groupBy.isEmpty() ? file : parser.evaluate(pool.groupBy, track);
        const auto it     = groupIndex.constFind(key);
        if(it == groupIndex.cend()) {
            groupIndex.insert(key, groups.size());
            groups.push_back({track});
        }
        else {
            groups[it.value()].push_back(track);
        }
    }

    std::ranges::shuffle(groups, rng);

    TrackList result;
    const size_t wanted = std::min(groups.size(), static_cast<size_t>(pool.count));
    for(size_t i{0}; i < wanted; ++i) {
        for(const Track& track : groups[i]) {
            // Also guards against the same file appearing twice in a source playlist
            const QString file = track.uniqueFilepath();
            if(!excluded.contains(file)) {
                excluded.insert(file);
                result.push_back(track);
            }
        }
    }
    return result;
}
} // namespace Fooyin::RandomPools
