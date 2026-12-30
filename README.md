<img src="assets/pulse.svg" width="64" alt="Pulse logo">

# Pulse 11.0.1

A free, open-source process manager for Windows 10 and 11 x64. Inspect CPU activity, adjust how Windows schedules your apps and set up automatic profiles for games. No subscriptions, upgrade prompts or telemetry.

Developed by **`david_k_`** · Native C17 and Win32 · [MIT license](https://github.com/David35872/Pulse/blob/v10.0.2/LICENSE)

[Published releases](https://github.com/David35872/Pulse/releases) · Screenshots from 10.0.2

![Pulse main window with the graph, process table, action log and automation status](https://raw.githubusercontent.com/David35872/Pulse/v10.0.2/docs/screenshots/overview.png)

## Pulse 11 gaming tools

This is an unsigned Windows x64 test build. Close older copies from the tray and back up %LOCALAPPDATA%\Pulse before trying it. Version 11 reads version 10.1 automation settings. Older versions can reject files containing new flags or presets. Restore your backup before downgrading.

### Use a game profile

1. Open **Tools → Game Library**. Select Steam, Epic Games, Xbox, EA or Ubisoft. Choose an installation folder and confirm the actual game executable in the Windows picker. You can also right-click an accessible running game and choose **Game Optimization**. The library never starts the game.
2. Select a profile and enable **Options → Game Optimization → Enable Automatic Game Optimization**. Keep the existing default or opt in to **Use Smart Game Boost by default**. You can separately enable automatic detection in Xbox, EA and Ubisoft folders.
3. Check **Actions log**. To undo temporary automation, use **Stop automation and restore**. Manual settings, Always rules and persistent GPU preferences are separate.

The library checks typical local folders on fixed disks, Steam libraryfolders.vdf and Epic .item installation locations. It shows candidate folders with their shell icons and saved profiles with executable icons when available. It lists at most 1,024 folders per store. A folder may contain tools or a launcher. Protected Microsoft Store packages, links, nonstandard paths, escaped manifest strings or inaccessible files may be absent. Use the other-location picker or the verified process instead.

| Profile | Temporary requests |
| --- | --- |
| Smart Game Boost | OBS or Streamlabs OBS running selects Streaming. Otherwise up to four logical CPUs selects Low-End. Selected competitive executable names use Competitive. Other games use AAA. |
| Competitive Gaming | High CPU and GPU, dynamic thread boosts on, Efficiency Mode off |
| AAA Gaming | Above Normal CPU and GPU, dynamic thread boosts on, Efficiency Mode off |
| Gaming + Streaming | Normal CPU, dynamic thread boosts on, Efficiency Mode off. OBS is protected from Balance reductions. |
| Low-End PC | Above Normal CPU and dynamic thread boosts on |
| Custom | Explicit per-game choices. Check the actual Windows result in Actions log. |

Smart selection uses rules. It does not predict the fastest configuration. If Windows rejects part of a new preset, Pulse attempts to restore its verified changes. A different profile or new process clears the failure latch. External changes are left untouched. Crashes, lost permissions or forced exit may prevent rollback. Automatic power plan changes still require separate permission.

**Smart CPU Affinity** offers one logical thread per physical core and, when there are multiple efficiency classes, one per fastest-class core. It previews the IDs before saving Custom. Multiple processor groups use CPU Sets. The OS may expose no distinction between core types. Test this choice separately because removing threads can hurt performance.

**Background Optimizer during games** uses the configured sustained-load delay and temporarily reduces normal-priority Chrome, Brave, Firefox, Edge, Discord and Slack processes when they use at least 2% CPU in the background. It uses the preceding game sample and checks identity, foreground and manual exceptions. Pulse Balance remains an independent option.

**Export profile** saves a new .pulse file with no game path or account name. **Import profile** applies a validated preset to the exact executable you choose after confirmation. Masked profiles require a compatible CPU layout. The checksum detects accidental corruption only. Exclusions, Always rules and GPU preferences are separate.

### Measure before you decide

Pulse includes the unmodified [PresentMon CLI 2.6.1 x64](https://github.com/GameTechDev/PresentMon/releases/tag/v2.6.1) from Intel. No separate installation, download or file picker is required. Select the running game, then use **Tools → Live FPS + stutter detection**, **Benchmark selected game - Before** or **Optimize My Game - AutoTune**.

After you confirm a capture, Pulse checks the bundled SHA-256, extracts the component into a new temporary directory under %LOCALAPPDATA%\Pulse, compares the file with the embedded bytes and keeps the file locked for this session. The helper runs as a separate process with Pulse's permissions. No game injection, additional service or driver installation is needed. Pulse attempts to remove the extracted files on exit. A crash or a still-running helper may leave a temporary folder. **Tools → PresentMon 2.6.1 and licenses** also prepares the component and opens its directory. The [license](assets/PresentMon-LICENSE.txt) and [third-party notices](assets/PresentMon-THIRD_PARTY.txt) are included in both the executable and the source package.

The SHA-256 of PresentMon-2.6.1-x64.exe is `809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a`. This check does not authenticate Pulse itself. This build of Pulse is unsigned.

- Select the running game row. **Tools → Live FPS + stutter detection** starts a ten-minute session and pins a separate window. **Cancel capture** requests an early stop. **Performance Overlay** toggles the monitor's topmost setting. Use windowed or borderless mode. The monitor shows system CPU, GPU peak, RAM and the hottest usable Windows thermal zone, which may be unavailable and does not identify a CPU or GPU sensor. FPS appears only when frames arrive.
- **Benchmark selected game - Before** gives five seconds to return to the game, then measures for 30 seconds. Change one setting, replay the same scene in the same process, then choose **Capture After** and **Results**. Starting a new baseline or live session replaces the previous in-memory comparison.
- **Optimize My Game - AutoTune** measures the current CPU priority, then offers two different trial priorities from Normal, Above Normal and High. Use **Run next AutoTune trial** twice from the same starting point. Each trial requires consent and attempts to restore priority after it ends. The recommendation is advisory. Repeat under the same conditions before saving a profile.
- The parser uses MsBetweenPresents for the first valid swap chain of the selected PID. It rejects benchmarks with fewer than 100 frames, outside 25–35 seconds of data, more than 120,000 intervals or too much traffic from other swap chains. These are application presentation intervals. They can differ from displayed FPS and CS2 VProf P1.
- Average FPS is frames divided by duration. The 1% low is the reciprocal of the average duration of the slowest 1% of intervals, rounded up to whole frames. P99 uses the nearest rank. Spikes are intervals of at least 33.334 ms and more than twice the running mean after the first 30 intervals. The busiest other process is sampled when the data arrives. Correlation does not establish a cause.
- A trial must gain over 3% in average FPS or 1% low, lose at most 1% in either metric, increase P99 time by at most 3% and add at most one spike. This heuristic does not establish statistical significance. Keep the original setup when there is no clear winner.

**Updates → Automatic update checks** is off by default. When enabled it checks GitHub after one minute and then every 24 hours while Pulse runs. A newer stable release requires approval before download and installation. Check the log if the network is unavailable.

## Updating Pulse

Choose **Updates → Check for updates...** to contact GitHub for the latest stable David35872/Pulse release. Pulse sends no game list. Windows PowerShell 5.1, network access and a writable local folder supporting file replacement are required. If a newer version is available, confirm the download to replace the running executable and restart. A Pulse-<id>.bak file next to the executable retains the previous version. To revert, exit Pulse and rename the backup to Pulse.exe after moving the newer file aside. This does not update the installer registration or source files.

Maintainers should publish a stable vMAJOR.MINOR.PATCH tag with a standalone x64 Pulse.exe asset and matching four-part file version ending in .0. Pulse checks size, version, product name and the GitHub asset digest. Signed installs require a valid signature with the same publisher subject. An unsigned build trusts the GitHub release account. A digest alone cannot authenticate its author.

## Recognizing new games

In **Options → Game Optimization**, enable **Enable Automatic Game Optimization**, **Automatically Detect Games** and **Include Steam and Epic Games libraries**. The last option is opt-in for existing profiles. Unknown executables need a visible titled application window at least once. Pulse checks the running path under steamapps/common, Epic Games or EpicGames with a game subfolder on any local drive. It also checks parent folders for .egstore on fixed drives. It does not recursively index your disk. Utilities in game folders can match and some games may be skipped. Use **Disable for This Game** or **Add Custom Game from File** for exceptions. Check Actions log to see which changes Windows allowed.

## Portable and original ZIP options

1. Use the **complete ZIP** for this version and extract all files to a new folder. The GitHub Code menu provides a different source snapshot. Exit older copies from the tray. Open **Pulse.exe** in the top folder. The portable app needs no installation. For an installed copy, open **dist\\PulseSetup.exe** instead. It installs for your account and adds a Start menu shortcut. Run Setup again to remove it.
2. These files are unsigned. Compare the output of `Get-FileHash .\Pulse.exe -Algorithm SHA256` with the matching entry in dist/SHA256SUMS.txt. Only grant Windows UAC consent if you trust the source. Pulse requests elevation for an administrator with a filtered token. Declining keeps standard permissions. Standard users stay in their own account.
3. **Main → Create desktop shortcut** links to the current copy. Keep that file in place. Sign-in startup defaults to on for new users. Change it in **Main → Start at sign-in**. Windows Startup Apps can disable it separately.
4. Choose **Active Process** for apps with visible windows or **All Process** for the full list. Right-click a row to change priority, affinity, CPU Sets, thread boost and supported memory, GPU or I/O options. **Current** applies to this process instance. **Always** saves a rule for the same executable path. Check **Actions log** for results.
5. Closing the main window hides Pulse in the system tray. Use **Exit** to stop monitoring and request restoration of temporary changes.

Hover over a graph sample to see its highest-CPU visible process. Double-click the graph to open the compact monitor.

![Pulse compact monitor on Windows](https://raw.githubusercontent.com/David35872/Pulse/v10.0.2/docs/screenshots/monitor.png)

Both images are direct window captures from the [Windows Server 2022 verification run](https://github.com/David35872/Pulse/actions/runs/52477939294). The measurements and process names belong to the temporary runner.

## Pulse Balance

Enable **Options → Enable Pulse Balance** to let Pulse temporarily reduce the priority of a busy background process. By default, the combined CPU load must reach 85% and the candidate must use at least 15% of system capacity for five seconds. Adjust those thresholds, delay and cooldown under **Configure Pulse Balance**.

Pulse lowers eligible Normal processes to Below Normal. It waits for pressure to subside before restoring, then allows a 30-second cooldown by default. A switch to the foreground, an explicit exclusion or turning Balance off requests restoration at the next evaluation. A verified change by another program takes precedence. Pulse skips its own process, critical targets, other users or sessions, known launchers, anti-cheat binaries and targets it cannot verify.

Right-click a process and choose **Exclude from Pulse Balance** just below **Power Profile**. The check mark represents a saved exclusion. **X** in Rules also covers automatic game protection. All instances sharing the exact path are covered. Use **Options → Manage Exclusions** to remove a saved exception. It does not remove Always rules.

## Game Optimization

Both automation engines are disabled by default. To try gaming profiles, open **Options → Game Optimization → Enable Automatic Game Optimization**. Automatic detection is selected by default within this feature. Enabling it can affect games already running. A manually selected Current or Always value wins over an automatic value for that field.

| Right-click → Game Optimization | Behavior |
| --- | --- |
| Automatic | Apply Performance Gaming or the optional Smart selection when the local catalog recognizes the game and detection is on. |
| Balanced Gaming | Manual option. Above Normal CPU priority and Normal memory priority. Leaves power, affinity and CPU Sets unchanged. |
| Performance Gaming | High CPU and GPU priority where supported, Normal memory priority, Efficiency Mode off and Thread Boost on. Leaves affinity and CPU Sets unchanged. |
| Custom Profile | Edit individual settings for this exact path. Choose Unchanged to remove an override. |
| Disable for This Game | Skip automatic gaming settings for this path. Use a separate explicit Balance exclusion if desired. |

To add a game, open **Options → Game Optimization** and choose one of the following.

- **Add Custom Game from File** opens the Windows file picker. Choose the actual local .exe, even with the game closed. Confirm its path and choose **Performance Gaming** or another explicit profile. Picking a file never launches it.
- **Add Selected Process** uses a verified row from the current process list. If the selection is stale, inaccessible or excluded, this command is unavailable. Pulse checks the process again when you click it.

File selection saves a profile without changing process permissions. Protected targets may still reject changes. See [ERORI.md](ERORI.md) and [TESTARE.md](TESTARE.md) for troubleshooting and testing in Romanian.

 **Manage Game Profiles** also works after the game closes. **Reset Game Profiles** keeps explicit exclusions and Always rules. **Restore Default Settings** resets automation controls and disables both engines.

**Power and GPU consent.** The system-wide High Performance plan is optional. Enable it separately for Performance Gaming or approve it in a custom profile. By default Pulse restores the previous plan after the last requesting game closes, provided the active plan still matches. Turning off restoration can leave that plan in effect. Per-process settings expire when a process exits. A forced termination of Pulse can prevent cleanup.

**Approve High Performance GPU** changes a persistent Windows graphics preference for that executable after confirmation. Restart the game for Windows to consider it. To remove the preference use **GPU Preference → None**. Drivers and Windows choose the actual GPU.

**Gaming** identifies the selected profile in use. `Gaming *` indicates partial results. Review **Actions log** for Windows errors and read-back verification. A profile cannot guarantee higher FPS. The presets never request Real Time priority or disable CPU 0 or SMT.

## Local game catalog

Pulse checks running executables against file names and installation path patterns in [src/catalog.h](src/catalog.h). The same approach covers Steam, Epic Games, Riot Games, Ubisoft Connect, EA App, Battle.net, Xbox and Microsoft Store where the path is accessible. The runtime catalog checks process paths. The optional library reads limited locations on demand. The catalog is a set of recognition rules. Individual releases and store layouts can differ, and protected games may reject changes.

- **Competitive games** — Counter-Strike 2, Fortnite, VALORANT, Apex Legends, League of Legends, Dota 2, PUBG, Rainbow Six Siege, Rocket League, Overwatch 2, Marvel Rivals and THE FINALS.
- **Action and survival** — Call of Duty Warzone and Black Ops, Battlefield V, 2042 and 6, Rust, Escape from Tarkov, Dead by Daylight, DayZ, ARK Survival Ascended and Warframe.
- **Open worlds and sandbox games** — Roblox, Minecraft Java Edition and Bedrock Edition, Grand Theft Auto V and Enhanced, FiveM, Red Dead Redemption 2, Cyberpunk 2077, Genshin Impact, Terraria and World of Warcraft.
- **Sports and racing** — Forza Horizon 5, Assetto Corsa and EA SPORTS FC 24–26.

For Minecraft Java, a generic javaw.exe outside the recognized Minecraft runtime directory is skipped. Avoid adding a shared Java installation as a custom game. A path-based rule applies to every process launched from that path.

## Storage and upgrades

Exit Pulse before replacing the executable. Version 11 retains the existing `%LOCALAPPDATA%\Pulse\rules.dat` format. Profiles, thresholds and exclusions use a separate `automation.dat` file with validation, temporary writes and a recovery copy. Rule export covers Always rules only. Back up the folder locally with Pulse closed if you want to migrate both. Up to 256 combined profile and exclusion paths can be saved.

## What's new in 10.0.2

Automatic detection now uses Performance Gaming. To switch existing explicit Balanced profiles in one step, open **Options → Game Optimization → Switch all Balanced profiles to Performance**. This command appears only if you have saved Balanced profiles. Custom profiles, disabled games and manual rules are preserved. See the [changelog](https://github.com/David35872/Pulse/blob/v10.0.2/CHANGELOG.md) for details.

## Build and test

Use Visual Studio 2022 Build Tools with Desktop development with C++ and Windows SDK. In an x64 Native Tools Command Prompt, run these commands from a clean checkout.

~~~cmd
build.cmd
dist\PulseCheck.exe --ci
~~~

The build replaces the root Pulse.exe and writes additional binaries to dist. PulseCheck tests a temporary child process and settings in a disposable folder. Omit --ci for the result dialog. The test process exits after four seconds. A nonzero exit code identifies the failed step in tests/integration.c. The optional signed build uses build.cmd signed with PULSE_CERT_SHA1 set to the thumbprint of a code signing certificate in CurrentUser\My.

The included portable binary was cross-compiled on Linux with Python 3, x86-64 GCC and GNU binutils supporting i386pep. The Linux test harness also requires libcrypto from the OpenSSL development package. Windows uses the system BCrypt API. To reproduce it in a fresh copy run

~~~sh
sh tests/local.sh
python3 tools/cross.py
python3 tools/verify.py
sha256sum -c SHA256SUMS.txt
~~~

Use `python3 tools/release.py` in a clean release checkout to package the checked-in binaries and validate the ZIP. Release artifacts are separate from local Visual Studio builds.

The project includes CI scripts for both the portable executable and a fresh MSVC build. Tests for simultaneous power plan requests use simulated API responses. Physical Windows 10 and 11 systems, individual game builds, real GPU drivers, UAC, startup after reboot and installer removal still require manual validation.

## License

MIT. See LICENSE in the repository or dist/LICENSE in the complete ZIP.

## Taking screenshots

With Pulse open, run `powershell -NoProfile -File tools\Capture-Pulse.ps1 overview` from the extracted directory, then switch to Pulse within six seconds. Repeat with `active` after switching to Active Process. Use the same permission level for both programs. The script asks Windows to capture only the foreground Pulse window and stores PNGs locally in the ignored captures folder. Check the images for blank content and private information before sharing. Nothing is uploaded automatically.
