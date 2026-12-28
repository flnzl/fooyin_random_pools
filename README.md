# Random Pools for fooyin

Keeps a playlist filled with random tracks that match your filters, e.g. "rated 3 or more and
not heard for a month". When fewer than a set number of tracks are left, it adds more.

Modelled on foobar2000's foo_random_pools, with fewer features. Built and tested against
fooyin 0.16.2 (flatpak, Linux x64).

## Install

For the fooyin 0.16.2 flatpak on x86_64, download the `.fyplugin` file from
[Releases](https://github.com/flnzl/fooyin_random_pools/releases) into `~/Downloads`. Add it on
fooyin's plugin settings page and restart fooyin. The file may not load in other installs,
such as distribution packages. Build it yourself for those.

## Build

Build against the fooyin version you run, or an older one with the same plugin interface.
A fooyin update only needs a rebuild if fooyin then refuses to load the plugin.
You need CMake, Ninja, a C++23 compiler and the Qt 6 base development packages.
For the fooyin flatpak, [build in the KDE SDK](#build-for-the-flatpak) instead.

If your fooyin install ships development files (`FooyinConfig.cmake`):

    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build --target package_plugin

Otherwise download the SDK archive from the matching fooyin GitHub release (or build fooyin
with `-DINSTALL_HEADERS=ON` and install it to a prefix) and add
`-DCMAKE_PREFIX_PATH=/path/to/sdk` to the first command.

This writes `build/fooyin-randompools-linux-x64.fyplugin`. Install it from fooyin's
plugin settings page, then restart fooyin.

### Build for the flatpak

The KDE SDK has the compiler and the same libraries as the flatpak. Its version must match
the runtime shown by `flatpak info org.fooyin.fooyin` (6.11 for fooyin 0.16.2).

1. Install it: `flatpak install --user flathub org.kde.Sdk//6.11`
2. Get the source: `git clone https://github.com/flnzl/fooyin_random_pools ~/fooyin-build/fooyin_random_pools`
3. Download the Linux x64 SDK archive from the matching
   [fooyin release](https://github.com/fooyin/fooyin/releases) and unpack it into
   `~/fooyin-build/sdk`.
4. Find the SDK path: `find ~/fooyin-build/sdk -name FooyinConfig.cmake`. It is the part
   before `/lib/cmake/`.
5. Open a shell in the KDE SDK:

       flatpak run --command=bash --filesystem=~/fooyin-build org.kde.Sdk//6.11

6. Build in that shell, with your SDK path:

       cd ~/fooyin-build
       cmake -S fooyin_random_pools -B build -G Ninja \
         -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=SDK_PATH
       cmake --build build --target package_plugin
       exit

7. Copy `~/fooyin-build/build/*.fyplugin` to `~/Downloads`, which the flatpak can read, and
   install it from there. The same file works on other x86_64 machines with this flatpak.

## Use

Playback menu -> "Random Pools: settings…" and "Random Pools: add now".
Automatic refill is off until you tick it.

- **Query**: fooyin search syntax, e.g. `NOT lastplayed DURING LAST 4 WEEKS`, which includes
  never-played tracks. Custom tags work by name: if your files have a `star` tag, use
  `star PRESENT` or `star>=3`. Empty means everything.
- **Source playlist**: empty means the whole library.
- **Group by**: e.g. `%albumartist% - %album%` adds whole groups; "Add" then counts groups.
  Only tracks matching the query are in a group.
- **Random pools per refill**: pick that many pools at random each time.
- **No repeat within last N entries**: upcoming tracks are never added twice anyway.

## Limits

- Refill counts the tracks after the current one, so use the default (in-order) playback mode.
- "lastplayed" is fooyin's own statistic. foobar2000 play history is not there unless you bring it over.
- No SQL filters, no per-pool weights, no settings page inside fooyin's preferences dialog.

## Tests

    cmake -S . -B build -DBUILD_POOL_TESTS=ON && cmake --build build && ctest --test-dir build

In the KDE SDK the test program does not link: it lacks the TagLib, FFmpeg and ICU versions
that fooyin's SDK expects. In the shell from step 5, build it like this:

    cd ~/fooyin-build
    cmake -S fooyin_random_pools -B build-tests -G Ninja \
      -DBUILD_POOL_TESTS=ON -DCMAKE_PREFIX_PATH=SDK_PATH \
      -DCMAKE_EXE_LINKER_FLAGS=-Wl,--unresolved-symbols=ignore-in-shared-libs
    cmake --build build-tests
    exit

Then run it inside the fooyin flatpak, which has those libraries:

    flatpak run --command=bash --filesystem=~/fooyin-build:ro org.fooyin.fooyin \
      -c 'LD_LIBRARY_PATH=/app/lib/fooyin:/app/lib ~/fooyin-build/build-tests/pooltest'

Licence: GPL-3.0-or-later, see [LICENSE](LICENSE).
