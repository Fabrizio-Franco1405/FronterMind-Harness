[linux]
configure:
    cmake --preset linux-debug

[linux]
desktop:
    cmake --build build && ./build/src/app/FronterMind

[linux]
configure-tui:
    cmake --preset linux-tui-debug

[linux]
tui:
    test -d build-tui || cmake --preset linux-tui-debug
    cmake --build build-tui && kitty --title 'FronterMind Harness' --hold ./build-tui/src/tui/frontermind

[linux]
configure-server:
    cmake -B build-server -G Ninja -DFM_BUILD_DESKTOP=OFF -DFM_BUILD_TUI=OFF -DFM_BUILD_SERVER=ON

[linux]
server:
    cmake --build build-server --target frontermind-server && ./build-server/src/server/frontermind-server

[linux]
server-lan:
    cmake --build build-server --target frontermind-server && ./build-server/src/server/frontermind-server --lan --port 8080

[linux]
release:
    bash scripts/linux/build-release.sh

[linux]
clean:
    rm -rf build build-tui build-server build-win build-all-release release releases web/dist web/node_modules/.vite
