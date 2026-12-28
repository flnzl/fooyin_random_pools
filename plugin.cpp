// SPDX-License-Identifier: GPL-3.0-or-later
#include "plugin.h"

#include "dialog.h"

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <core/playlist/playlist.h>
#include <core/playlist/playlisthandler.h>
#include <gui/guiconstants.h>
#include <utils/actions/actioncontainer.h>
#include <utils/actions/actionmanager.h>
#include <utils/actions/command.h>
#include <utils/settings/settingsmanager.h>

#include <QAction>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Fooyin::RandomPools {
namespace {
constexpr auto ConfigKey = "RandomPools/Sets";
}

void RandomPoolsPlugin::initialise(const CorePluginContext& context)
{
    m_library   = context.library;
    m_playlists = context.playlistHandler;
    m_player    = context.playerController;
    m_settings  = context.settingsManager;

    m_sets = fromJson(m_settings->fileValue(ConfigKey).toByteArray());
    if(m_sets.empty()) {
        m_sets = {PoolSet{}};
        // Nothing gets added until the user has looked at the settings once
        m_sets.front().autoRefill = false;
    }

    QObject::connect(m_library, &MusicLibrary::tracksLoaded, this, [this] {
        m_libraryReady = true;
        scheduleCheck();
    });
    QObject::connect(m_playlists, &PlaylistHandler::playlistsPopulated, this, [this] {
        m_playlistsReady = true;
        scheduleCheck();
    });
    QObject::connect(m_player, &PlayerController::playlistTrackChanged, this, &RandomPoolsPlugin::scheduleCheck);
    QObject::connect(m_playlists, &PlaylistHandler::tracksRemoved, this, &RandomPoolsPlugin::scheduleCheck);
    QObject::connect(m_playlists, &PlaylistHandler::tracksPatched, this, &RandomPoolsPlugin::scheduleCheck);
}

void RandomPoolsPlugin::initialise(const GuiPluginContext& context)
{
    auto* menu = context.actionManager->actionContainer(Constants::Menus::Playback);

    auto* fillAction = new QAction(tr("Random Pools: add now"), this);
    menu->addAction(context.actionManager->registerAction(fillAction, "RandomPools.Fill"));
    QObject::connect(fillAction, &QAction::triggered, this, [this] {
        for(const auto& set : m_sets) {
            fill(set);
        }
    });

    auto* configAction = new QAction(tr("Random Pools: settings…"), this);
    menu->addAction(context.actionManager->registerAction(configAction, "RandomPools.Configure"));
    QObject::connect(configAction, &QAction::triggered, this, &RandomPoolsPlugin::configure);
}

// Deferred and coalesced: never modify a playlist from inside its own change signal
void RandomPoolsPlugin::scheduleCheck()
{
    if(m_checkPending) {
        return;
    }
    m_checkPending = true;
    QTimer::singleShot(0, this, [this] {
        checkAll();
        m_checkPending = false;
    });
}

void RandomPoolsPlugin::checkAll()
{
    if(!m_libraryReady || !m_playlistsReady) {
        return;
    }
    for(const auto& set : m_sets) {
        if(!set.autoRefill) {
            continue;
        }
        const Playlist* target = m_playlists->playlistByName(set.playlist);
        if(!target || tracksLeft(target) < set.threshold) {
            fill(set);
        }
    }
}

int RandomPoolsPlugin::tracksLeft(const Playlist* playlist) const
{
    const PlaylistTrack playing = m_player->currentPlaylistTrack();
    const int current           = playing.playlistId == playlist->id() && playing.indexInPlaylist >= 0
                                    ? playing.indexInPlaylist
                                    : playlist->currentTrackIndex();
    return playlist->trackCount() - std::max(current, -1) - 1;
}

void RandomPoolsPlugin::fill(const PoolSet& set)
{
    if(set.playlist.isEmpty()) {
        return;
    }
    Playlist* target = m_playlists->playlistByName(set.playlist);
    if(!target) {
        target = m_playlists->createPlaylist(set.playlist);
    }
    if(!target || target->isAutoPlaylist() || target->isLocked()) {
        return;
    }

    // Exclude everything upcoming, plus the last noRepeat entries
    QSet<QString> excluded;
    const TrackList existing = target->tracks();
    const int size           = static_cast<int>(existing.size());
    const int firstExcluded  = std::max(0, std::min(size - set.noRepeat, size - tracksLeft(target) - 1));
    for(int i{firstExcluded}; i < size; ++i) {
        excluded.insert(existing[i].uniqueFilepath());
    }

    std::vector<const Pool*> pools;
    for(const Pool& pool : set.pools) {
        if(pool.enabled) {
            pools.push_back(&pool);
        }
    }
    if(set.poolsPerFill > 0 && std::cmp_less(set.poolsPerFill, pools.size())) {
        std::ranges::shuffle(pools, m_rng);
        pools.resize(set.poolsPerFill);
    }

    TrackList added;
    for(const Pool* pool : pools) {
        TrackList source;
        if(pool->source.isEmpty()) {
            source = m_library->libraryTracks();
        }
        else if(const Playlist* playlist = m_playlists->playlistByName(pool->source)) {
            source = playlist->tracks();
        }
        const TrackList picked = pick(*pool, source, excluded, m_rng);
        added.insert(added.end(), picked.cbegin(), picked.cend());
    }

    if(!added.empty()) {
        m_playlists->appendToPlaylist(target->id(), added);
    }
}

void RandomPoolsPlugin::configure()
{
    ConfigDialog dialog{m_sets};
    if(dialog.exec() == QDialog::Accepted) {
        m_sets = dialog.sets();
        m_settings->fileSet(ConfigKey, toJson(m_sets));
        scheduleCheck();
    }
}
} // namespace Fooyin::RandomPools

#include "moc_plugin.cpp"
