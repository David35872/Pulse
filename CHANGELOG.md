## Pulse 11.0.1 for Windows x64

Bundled the official PresentMon CLI 2.6.1 x64 and its notices in Pulse. Live FPS, benchmarks and AutoTune now prepare the component on demand. Corrected the lowercase msBetweenPresents column in the legacy CSV output. Added integrity checks, cleanup and trace diagnostics. This is an unsigned test build.

## Pulse 11.0.0 for Windows x64

Test build with game library, Smart Game Boost, four additional presets, CPU topology selection, temporary background priorities, automatic preset rollback, shareable profiles and opt-in update checks. PresentMon CLI enables timed comparisons, AutoTune, slow frame events and live FPS. The native installer offers a desktop shortcut. Full Windows and in-game validation remains pending.

## Pulse 10.1.0 for Windows x64

[Windows setup wizard](https://github.com/David35872/Pulse/releases/download/v10.1.0/PulseSetup-Wizard.exe) · [Portable EXE](https://github.com/David35872/Pulse/releases/download/v10.1.0/Pulse.exe) · [Complete ZIP](https://github.com/David35872/Pulse/releases/download/v10.1.0/Pulse-10.1.0-x64.zip) · [Checksums](https://github.com/David35872/Pulse/releases/download/v10.1.0/SHA256SUMS.txt)

Exit the previous version from the tray before upgrading. These files are unsigned. The new update checker is available from version 10.1.0 onward.

Added user-confirmed GitHub release updates and optional Steam and Epic library detection for visible games, including when Pulse is in the tray. Existing saved preferences and exclusions are preserved.

## Pulse 10.0.2 for Windows x64

[Download the complete ZIP](https://github.com/David35872/Pulse/releases/download/v10.0.2/Pulse-10.0.2-x64.zip). Extract it and open **Pulse.exe**.

- With automatic optimization and detection enabled, recognized games now use **Performance Gaming** on each launch. This requests High CPU and GPU priority, Normal memory priority, Efficiency Mode off and Thread Boost on.
- Switch existing Balanced profiles to Performance in one step under **Options → Game Optimization**. Disabled games, custom profiles and manual rules are preserved.
- Check the active profile in the Actions log. Unsupported changes are reported. Power plan switching and persistent GPU preferences still require separate approval.

High priority may affect other applications. FPS depends on your workload and hardware. These executables are unsigned.

## Pulse 10.0.1 for Windows x64

[Download the complete ZIP](https://github.com/David35872/Pulse/releases/download/v10.0.1/Pulse-10.0.1-x64.zip). Extract it and open **Pulse.exe** at the top level. The optional installer and PulseCheck are in **dist**.

- Use **Options → Game Optimization → Add Custom Game from File** to set up a profile even when the game is closed.
- **Add Selected Process** now checks the current list, process identity and eligibility. A missing or restricted target no longer prompts you to select a running game with an unrelated access error.
- PulseCheck tests stale selections, executable paths and identity changes.
- The ZIP includes source, build tools, assets and Romanian testing and troubleshooting guides.

Existing rules and profiles are preserved. Windows can still deny changes to protected processes. These builds are unsigned. Check SHA256SUMS.txt before use.

## Pulse 10.0.0 for Windows x64

- **Pulse Balance** can temporarily lower a busy background process from Normal to Below Normal and restore its previous priority. Configure thresholds and cooldown in Options.
- **Exclude from Pulse Balance** saves an exception for the full executable path. Look for X in the Rules column.
- **Game Optimization** adds Balanced Gaming, Performance Gaming and Custom profiles, with local game detection and a per-game opt-out. Manual settings take precedence.
- **Actions log** reports Windows errors and verified changes. The status bar shows active games and balanced processes.
- **PulseCheck** now checks a child process, restoration, manual overrides, profile persistence and backup integrity.

Both automation engines are off until enabled. Existing Always rules are preserved. GPU preference and system power changes require separate approval.

Download **Pulse.exe** for portable use, **PulseSetup.exe** to install, or **Pulse-10.0.0-x64.zip** for all three executables and checksums. These builds are unsigned. Verify the SHA-256 digest before running. Windows, drivers and protected games can restrict changes. Performance depends on your workload.
