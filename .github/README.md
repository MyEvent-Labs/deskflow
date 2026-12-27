# KVMspace

One keyboard and mouse for every computer on your desk. Move the pointer off the edge of one screen and it lands on the next computer, with the clipboard following along. KVMspace works between Windows 11, macOS (Apple silicon and Intel) and Linux, including Arch and Omarchy.

Made by [MyEvent Labs](https://www.myevent-labs.io). Website and downloads: [kvmspace.myevent-labs.io](https://kvmspace.myevent-labs.io).

## Download

Get the installer for each computer from the [latest release](https://github.com/MyEvent-Labs/kvmspace/releases/latest).

| Computer | File |
| --- | --- |
| Windows 11 and 10, Intel or AMD | `kvmspace-<version>-win-x64.msi` |
| Windows 11 on Arm | `kvmspace-<version>-win-arm64.msi` |
| macOS, Apple silicon (macOS 13 or later) | `kvmspace-<version>-macos-arm64.dmg` |
| macOS, Intel (macOS 12 or later) | `kvmspace-<version>-macos-x86_64.dmg` |
| Arch Linux and Omarchy | `kvmspace-<version>-arch-x86_64.pkg.tar.zst` |
| Debian, Ubuntu, Fedora | the `.deb` or `.rpm` for your distribution |

Before you install:

- **Windows** needs the [Microsoft Visual C++ Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) ([Arm version](https://aka.ms/vc14/vc_redist.arm64.exe)). The installer is not code signed yet, so SmartScreen may ask you to confirm.
- **macOS** builds are not notarised by Apple yet. If macOS says the app is damaged or cannot be opened, run `xattr -cr /Applications/KVMspace.app` in Terminal, then open it. KVMspace also needs Accessibility permission to control the pointer.
- **Arch and Omarchy**: install with `sudo pacman -U kvmspace-<version>-arch-x86_64.pkg.tar.zst`. On Wayland the desktop must provide the Input Capture and Remote Desktop portals.

## Set up

1. Install KVMspace on every computer.
2. On the computer with the keyboard and mouse, choose **Use this computer's keyboard and mouse**. This computer is the server.
3. On the server, open the screen layout and drag each computer to where it sits on your desk.
4. On each other computer, choose **Use another computer's keyboard and mouse**, enter the server's address, and confirm the server's fingerprint when asked.

## Features

- **Screen layout.** Drag each computer to where it sits on your desk.
- **Encrypted.** Connections use TLS, and each computer confirms the other's fingerprint the first time.
- **Shared clipboard.** Copy on one computer, paste on another.
- **Built-in updater.** KVMspace finds new releases, downloads the right installer, checks its SHA-256 and opens it.
- **Light and dark mode.** Follow the system, or pick one.
- **Troubleshooting report.** Help > Copy Troubleshooting Report gathers versions, settings and recent log lines to paste into a bug report or an AI assistant.

## Omarchy and Hyprland

Omarchy runs Hyprland on Wayland, where KVMspace reaches the keyboard and mouse through desktop portals. Hyprland's own portal covers part of what KVMspace needs:

- **As the server** (the Omarchy computer has the keyboard and mouse): works with `xdg-desktop-portal-hyprland`, which provides Input Capture. Clipboard sharing is not available through that portal.
- **As a client** (another computer controls the Omarchy computer): Hyprland's portal has no Remote Desktop support yet. Install [`xdg-desktop-portal-luminous`](https://github.com/waycrate/xdg-desktop-portal-luminous) and route those portals to it:

  ```ini
  # ~/.config/xdg-desktop-portal/hyprland-portals.conf
  [preferred]
  default=hyprland;gtk
  org.freedesktop.impl.portal.RemoteDesktop=luminous
  org.freedesktop.impl.portal.ScreenCast=luminous
  org.freedesktop.impl.portal.Clipboard=luminous
  ```

  Then run `systemctl --user restart xdg-desktop-portal.service`.

## Build

See [docs/dev/build.md](../docs/dev/build.md). Every push to `master` builds and tests all platforms in GitHub Actions. A `v*` tag publishes a release, which is what the updater and the website read.

The website is the static site in [`website/`](../website), hosted on Vercel.

## Licence

KVMspace is free software under the [GNU General Public License, version 2, with an OpenSSL exception](../LICENSE). It builds on earlier open source work; the copyright notices of that work are kept in the source files and in the app's About window, as the licence requires. The source code for every release is in this repository at the release's tag.

## MyEvent Labs

[Website](https://www.myevent-labs.io) · [LinkedIn](https://www.linkedin.com/company/myevent-labs) · [Instagram](https://www.instagram.com/myeventlabs) · [Facebook](https://www.facebook.com/profile.php?id=61594440112583) · [X](https://x.com/MyEventLabs) · [Threads](https://www.threads.com/@myeventlabs) · [TikTok](https://www.tiktok.com/@myeventlabs) · [YouTube](https://youtube.com/@myevent-labs)
