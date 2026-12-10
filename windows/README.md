# Qylock for Windows 11

The Windows edition is a native Windows companion with a searchable theme library and a **live Qt Quick preview host**. The host loads each theme's upstream `Main.qml`, theme configuration, local images, fonts, and supported video assets. Original QML animation and layout code is used directly rather than redrawn in WPF.

## Security boundary

The live renderer is a read-only desktop preview, not the protected Windows sign-in desktop. It displays a persistent preview-only banner and disables the QML root item so the theme cannot receive keyboard or pointer input. Its SDDM compatibility facade ignores login requests and provides no PAM, credential storage, or authentication service. Windows remains responsible for sign-in through Windows Hello, PIN, password, or configured security keys. The separate **Lock Windows** action calls the native workstation lock API.

The preview facade also makes reboot, suspend and power-off requests no-ops. It never executes Linux shell commands, SDDM, Quickshell, or PAM.

## Build

Requirements: Windows 11, .NET 8 SDK, Visual Studio 2022 C++ tools, CMake, Inno Setup 6, and a Qt 6.8 MSVC kit with Qt Quick, Qt Quick Widgets, Qt Quick Controls 2, Qt Shader Tools, Qt Multimedia, and Qt5Compat.GraphicalEffects.

From a Developer PowerShell at the repository root:

```powershell
./scripts/build-windows.ps1
```

The build compiles the Qt host, deploys its Qt/QML runtime, compiles the WPF companion, validates the QML source/imports for all themes, and creates portable ZIP and per-user installer packages. The complete theme tree is included, including source QML, images, fonts and videos; expect a large download.

## Download a repository-hosted installer

The installer is a large binary and is intentionally published as a GitHub Release asset rather than committed into Git history (GitHub blocks regular repository files over 100 MB, and Git LFS has separate storage/bandwidth limits).

To publish a Windows installer and portable ZIP from this branch:
1. Push a version tag matching `qylock-windows-v*` (for example, `qylock-windows-v0.2.0`).
2. The **Windows installer release** workflow builds the packages on a Windows runner.
3. The workflow attaches `Qylock-Windows-Setup.exe` and `Qylock-Windows-win-x64-portable.zip` to that tag's GitHub Release.

The release asset will be downloadable from the repository's **Releases** page. This tag-triggered workflow has been added on `windows11-port`; it does not publish a release until a matching tag is pushed.

## Compatibility

The host supplies Windows-safe user/session models and an SDDM compatibility facade. QML that relies on unsupported Linux-only APIs, custom Quickshell imports, or unavailable optional fonts may require per-theme changes. CI QML validation reports compile/import failures, but a successful compile is not a substitute for visual runtime testing of every theme on Windows.
