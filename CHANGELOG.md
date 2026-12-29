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
