# Local dashboard

The Node.js service has no npm dependencies. It runs the native CLI against the bundled presets and turns the Round Robin trace into a timeline. Paging and deadlock display the native trace directly.

## Windows launcher

Run **Launch Dashboard.cmd** after installing Node.js 24 and adding Zig or a C++20 version of g++ to PATH. It builds missing artifacts and opens the desktop at http://127.0.0.1:4320/. After changing the simulator source, rerun the build from the repository root.

    powershell -NoProfile -ExecutionPolicy Bypass -File dashboard/Build-Simulator.ps1

Pass -ZigPath if the Zig executable is outside PATH.

## Manual startup

Build the CLI using the [root instructions](../README.md#command-line). From the repository root, start the service using the executable path from your CMake build.

    OS_SIM_EXE="$PWD/build/os_sim" node dashboard/server.mjs

With PowerShell and Visual Studio, use the Release executable.

    $env:OS_SIM_EXE = (Resolve-Path ./build/Release/os_sim.exe).Path
    node dashboard/server.mjs

Open http://127.0.0.1:4319/ for the standalone dashboard. To use the desktop, start Vite in a separate terminal.

    npm --prefix webos-shell ci
    npm --prefix webos-shell run dev

Visit http://127.0.0.1:4320/ and open **OS Simulator**. For a production build, replace the dev command with **npm --prefix webos-shell run build** followed by **npm --prefix webos-shell run preview**.

The server expects **dashboard/build/os_sim.exe** on Windows or **dashboard/build/os_sim** elsewhere if OS_SIM_EXE is unset. OS_SIM_PORT changes the port for standalone use. The desktop integration uses port 4319.

Run the API smoke checks with **node --test tests/dashboard.test.mjs** after building the CLI into **build/**, or set OS_SIM_EXE to the binary.
