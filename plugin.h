// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "pools.h"

#include <core/plugins/coreplugin.h>
#include <core/plugins/plugin.h>
#include <gui/plugins/guiplugin.h>

#include <QObject>

namespace Fooyin {
class MusicLibrary;
class Playlist;
class PlayerController;
class PlaylistHandler;
class SettingsManager;

namespace RandomPools {
class RandomPoolsPlugin : public QObject,
                          public Plugin,
                          public CorePlugin,
                          public GuiPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "randompools.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::CorePlugin Fooyin::GuiPlugin)

public:
    void initialise(const CorePluginContext& context) override;
    void initialise(const GuiPluginContext& context) override;

private:
    void scheduleCheck();
    void checkAll();
    void fill(const PoolSet& set);
    [[nodiscard]] int tracksLeft(const Playlist* playlist) const;
    void configure();

    MusicLibrary* m_library{nullptr};
    PlaylistHandler* m_playlists{nullptr};
    PlayerController* m_player{nullptr};
    SettingsManager* m_settings{nullptr};

    std::vector<PoolSet> m_sets;
    std::mt19937 m_rng{std::random_device{}()};
    bool m_libraryReady{false};
    bool m_playlistsReady{false};
    bool m_checkPending{false};
};
} // namespace RandomPools
} // namespace Fooyin
