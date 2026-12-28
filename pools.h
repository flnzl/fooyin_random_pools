// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <core/track.h>

#include <QByteArray>
#include <QString>

#include <random>
#include <vector>

namespace Fooyin::RandomPools {
struct Pool
{
    QString name{QStringLiteral("Not heard for a week")};
    QString source; // playlist name; empty = whole library
    QString query{QStringLiteral("NOT lastplayed DURING LAST 1 WEEKS")};
    QString groupBy; // e.g. %albumartist% - %album%; empty = single tracks
    int count{10};   // groups (= tracks if groupBy is empty) per refill
    bool enabled{true};
};

struct PoolSet
{
    QString playlist{QStringLiteral("Random Pools")}; // target
    bool autoRefill{true};
    int threshold{5};    // refill when fewer tracks than this are left
    int poolsPerFill{0}; // 0 = all enabled pools, otherwise that many chosen at random
    int noRepeat{50};    // don't re-add anything among the last N entries (upcoming ones never are)
    std::vector<Pool> pools{Pool{}};
};

QByteArray toJson(const std::vector<PoolSet>& sets);
std::vector<PoolSet> fromJson(const QByteArray& json);

/** Empty string if usable, otherwise why not. */
QString queryError(const QString& query);

/** Picks up to pool.count random groups from @p source. Picked files are added to @p excluded. */
TrackList pick(const Pool& pool, const TrackList& source, QSet<QString>& excluded, std::mt19937& rng);
} // namespace Fooyin::RandomPools
