<img src="assets/pulse.svg" width="64" alt="Pulse logo">

# Pulse

**A free, open-source alternative to Process Lasso for Windows 10 and 11 x64.** Pulse has no paid tier, subscription screens, or reminders to buy Process Lasso Pro. It works independently and leaves other installed software unchanged.

Developed by **`david_k_`** · MIT License · Native C17 and Win32

[**Download Pulse for Windows x64 (ZIP)**](https://github.com/David35872/Pulse/archive/refs/heads/main.zip) · [Verify the executable](SHA256SUMS.txt) · [Build from source](#build-and-test)

<a href="https://ko-fi.com/david3587"><img src="https://ko-fi.com/img/githubbutton_sm.svg" alt="Support Pulse on Ko-fi"></a>

![Pulse showing the performance graph, process list, CPU affinity and action log](docs/screenshots/overview.png)

## What you can do

- Switch between all running processes and apps with visible windows.
- Hover over the performance graph to see which visible process was using the most CPU at that moment.
- Right-click an app to change CPU priority, affinity, CPU Sets, thread boost, or supported I/O, memory and GPU settings.
- Choose **Current** for a single instance or **Always** to apply a rule when the same executable starts again.
- Review Windows errors and verified changes in the resizable action log.

For example, to give a background application less CPU priority until it closes, right-click it and select **CPU Priority → Current → Below Normal**.

## Compact system monitor

Double-click the graph to open a separate monitor. Click its bottom strip to keep it on top while you work.

![Pulse System Monitor with CPU, GPU and memory readings](docs/screenshots/monitor.png)

Both screenshots were captured directly from the [portable executable](Pulse.exe) on a [Windows Server 2022 GitHub Actions runner](https://github.com/David35872/Pulse/actions/runs/52312800547). The process names and resource usage belong to that temporary machine.

## Download

[Download the ZIP](https://github.com/David35872/Pulse/archive/refs/heads/main.zip) or choose **Code → Download ZIP**. The archive includes the portable Windows executable and its source code. No installer is required.

## Run

1. Extract the entire ZIP into a permanent folder. Exit any earlier copy from the notification area.
2. Open **Pulse.exe** in the top folder. This preview is unsigned. Verify its origin before granting privileges.
3. For an administrator account running with a filtered token, Pulse requests elevation through Windows UAC at launch, including sign-in. Declining keeps standard permissions. Standard accounts keep their own profile and permissions. An existing instance keeps its original privileges.
4. Choose **Main → Create desktop shortcut** to add Pulse.lnk. It points to the current executable. Keep the executable in place.
5. Sign-in startup defaults to on for new users. Toggle **Main → Start at sign-in** to change it. Closing hides the window. Choose **Exit** in the tray to quit.

Right-click a process. Current applies to the selected instance. Always saves a rule for its executable path. Some Windows policies and protected processes restrict changes even as administrator. Check the action log. Settings live in %LOCALAPPDATA%\Pulse. Disable startup and exit before removing the portable folder and shortcut.

## Build and test

Use Visual Studio 2022 Build Tools with Desktop development with C++ and Windows SDK. In an x64 Native Tools Command Prompt, run these commands from a clean checkout.

~~~cmd
build.cmd
dist\PulseCheck.exe
~~~

The build replaces the root Pulse.exe and writes additional binaries to dist. PulseCheck exercises a temporary child process. The optional signed build uses build.cmd signed with PULSE_CERT_SHA1 set to the thumbprint of a code signing certificate in CurrentUser\My.

The included portable binary was cross-compiled on Linux with Python 3, x86-64 GCC and GNU binutils supporting i386pep. To reproduce it in a fresh copy run

~~~sh
sh tests/local.sh
python3 tools/cross.py
python3 tools/verify.py
sha256sum -c SHA256SUMS.txt
~~~

The packaged executable passed a startup and window capture check on Windows Server 2022. Full Windows 10 and 11 testing is pending, including UAC approval and cancellation, standard accounts, desktop shortcuts, sign-in startup and tray exit.

## License

MIT. See LICENSE.

## Taking screenshots

With Pulse open, run `powershell -NoProfile -File tools\Capture-Pulse.ps1 overview` from the extracted directory, then switch to Pulse within six seconds. Repeat with `active` after switching to Active Process. Use the same permission level for both programs. The script asks Windows to capture only the foreground Pulse window and stores PNGs locally in the ignored captures folder. Check the images for blank content and private information before sharing. Nothing is uploaded automatically.
