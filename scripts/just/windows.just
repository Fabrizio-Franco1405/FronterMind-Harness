[windows]
configure:
    pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/windows/dev.ps1 -Action configure

[windows]
desktop:
    pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/windows/dev.ps1 -Action run

[windows]
configure-tui:
    cmake -B build-tui -G Ninja -DFM_BUILD_DESKTOP=OFF -DFM_BUILD_TUI=ON -DFM_BUILD_SERVER=OFF

[windows]
tui:
    if (-not (Test-Path "build-tui/build.ninja")) { just configure-tui }; cmake --build build-tui --target frontermind; if ($?) { ./build-tui/src/tui/frontermind.exe }

[windows]
configure-server:
    cmake -B build-server -G Ninja -DFM_BUILD_DESKTOP=OFF -DFM_BUILD_TUI=OFF -DFM_BUILD_SERVER=ON

[windows]
server:
    if (-not (Test-Path "build-server/build.ninja")) { just configure-server }; cmake --build build-server --target frontermind-server; if ($?) { ./build-server/src/server/frontermind-server.exe }

[windows]
server-lan:
    if (-not (Test-Path "build-server/build.ninja")) { just configure-server }; cmake --build build-server --target frontermind-server; if ($?) { ./build-server/src/server/frontermind-server.exe --lan --port 8080 }

[windows]
release:
    pwsh -NoProfile -ExecutionPolicy Bypass -File scripts/windows/build-release.ps1

[windows]
clean:
    @('build','build-tui','build-server','build-win','build-win-release','build-all-release','dist-win','release','releases','web/dist','web/node_modules/.vite') | Where-Object { Test-Path $_ } | Remove-Item -Recurse -Force
