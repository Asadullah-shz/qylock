# Qylock for Windows 11

A native .NET 8 WPF companion that packages the upstream theme metadata and original preview images, then displays the full theme catalogue, remembers the selected library theme, opens the selected theme's bundled preview folder and Windows Lock Screen Settings, and invokes the native Windows workstation-lock API.

## Security and platform boundary

This app does not replace the Windows sign-in UI, install a credential provider, intercept credentials, or store passwords/PINs. Windows remains responsible for the secure desktop and authentication through Windows Hello, PIN, password, or configured security keys. A normal desktop app cannot supportably replace the full Windows sign-in desktop with arbitrary QML.

Theme selection currently means selecting and previewing a Qylock library entry. It does not deploy a system lock-screen theme. The Settings shortcut opens Personalization > Lock screen for supported user-managed settings.

## Build

Requirements: Windows 10/11 x64 and .NET 8 SDK. From the repository root run:

    ./scripts/build-windows.ps1 -SkipInstaller

The script creates a self-contained publish directory and portable ZIP under artifacts/. Install Inno Setup 6 and run the script without -SkipInstaller to also build the per-user installer.

## Compatibility

All original Linux QML, SDDM, Quickshell and NixOS files remain unchanged. Windows currently renders the upstream preview artwork, not the live QML scene. QML animations, video backgrounds, interactive widgets and per-theme effects are not yet ported to WPF.
