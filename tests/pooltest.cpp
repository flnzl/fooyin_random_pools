// SPDX-License-Identifier: GPL-3.0-or-later
#include "pools.h"

#include <core/scripting/scriptregistry.h>

#include <QCoreApplication>
#include <QDateTime>

#include <cstdio>

using namespace Qt::StringLiterals;
using namespace Fooyin;
using namespace Fooyin::RandomPools;

namespace {
int failures{0};
void check(bool ok, const char* what)
{
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failures += ok ? 0 : 1;
}

Track make(const QString& name, const QString& tag, const QString& value, int daysAgo, const QString& album = {})
{
    Track track{u"/music/%1.flac"_s.arg(name)};
    track.setTitle(name);
    track.setAlbum(album);
    if(!tag.isEmpty()) {
        track.addExtraTag(tag, value);
    }
    if(daysAgo >= 0) {
        track.setLastPlayed(QDateTime::currentDateTime().addDays(-daysAgo).toMSecsSinceEpoch());
    }
    return track;
}

QStringList titles(const Pool& pool, const TrackList& source, QSet<QString> excluded = {})
{
    std::mt19937 rng{1};
    QStringList result;
    for(const Track& track : pick(pool, source, excluded, rng)) {
        result.push_back(track.title());
    }
    result.sort();
    return result;
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app{argc, argv};
    ScriptRegistry::instance().finalise(); // fooyin itself does this at startup

    const TrackList tracks{make(u"star_old"_s, u"STAR"_s, u"5"_s, 30, u"A"_s),
                           make(u"star_recent"_s, u"STAR"_s, u"5"_s, 2, u"A"_s),
                           make(u"bomb_never"_s, u"BOMB"_s, u"2"_s, -1, u"B"_s),
                           make(u"unrated"_s, {}, {}, -1, u"B"_s)};

    Pool pool;
    check(queryError(pool.query).isEmpty(), "default query parses");
    check(titles(pool, tracks) == QStringList({u"bomb_never"_s, u"star_old"_s, u"unrated"_s}),
          "default: not played this week, never-played included");

    pool.query = u"(star PRESENT OR bomb PRESENT) AND NOT lastplayed DURING LAST 1 WEEKS"_s;
    check(titles(pool, tracks) == QStringList({u"bomb_never"_s, u"star_old"_s}), "custom tags combined with lastplayed");

    pool.query = u"star>=3 OR bomb>=3"_s;
    check(titles(pool, tracks) == QStringList({u"star_old"_s, u"star_recent"_s}), "rating thresholds on custom tags");

    pool.query.clear();
    pool.count = 2;
    check(titles(pool, tracks).size() == 2, "count limits picks");
    pool.count = 10;
    check(titles(pool, tracks, {tracks[0].uniqueFilepath()}).size() == 3, "excluded files are skipped");

    pool.groupBy = u"%album%"_s;
    pool.count   = 1;
    check(titles(pool, tracks).size() == 2, "group by album adds the whole album");

    check(!queryError(u"star PRESENT AND ("_s).isEmpty(), "broken query is rejected");
    check(!queryError(u"just words"_s).isEmpty(), "plain text is rejected");

    PoolSet set;
    set.playlist = u"X"_s;
    set.noRepeat = 7;
    const auto back = fromJson(toJson({set}));
    check(back.size() == 1 && back[0].playlist == u"X"_s && back[0].noRepeat == 7
              && back[0].pools.at(0).query == set.pools.at(0).query,
          "settings survive a save/load round trip");

    return failures == 0 ? 0 : 1;
}
