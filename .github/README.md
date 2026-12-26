# Deskflow, MyEvent Labs Edition

Share one keyboard and mouse between the computers on your desk. Move the pointer off the edge of one screen and it lands on the next computer. Works between Windows 11, macOS (Apple silicon and Intel) and Linux, including Arch and Omarchy.

This is the [MyEvent Labs](https://www.myevent-labs.io) edition of [Deskflow](https://github.com/deskflow/deskflow), the open source keyboard and mouse sharing app by the Deskflow developers. It is built from Deskflow v1.27.0 and keeps its licence, the GNU GPL version 2.

## Download

Get the installer for each computer from the [latest release](https://github.com/MyEvent-Labs/deskflow/releases/latest).

| Computer | File |
| --- | --- |
| Windows 11 and 10, Intel or AMD | `deskflow-<version>-win-x64.msi` |
| Windows 11 on Arm | `deskflow-<version>-win-arm64.msi` |
| macOS, Apple silicon (macOS 14 or later) | `deskflow-<version>-macos-arm64.dmg` |
| macOS, Intel (macOS 12 or later) | `deskflow-<version>-macos-x86_64.dmg` |
| Arch Linux and Omarchy | `deskflow-<version>-arch-x86_64.pkg.tar.zst` |
| Debian, Ubuntu, Fedora | the `.deb` or `.rpm` for your distribution |

Before you install:

- **Windows** needs the [Microsoft Visual C++ Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) ([Arm version](https://aka.ms/vc14/vc_redist.arm64.exe)). The installer is not code signed yet, so SmartScreen may ask you to confirm.
- **macOS** builds are not notarised by Apple yet. If macOS says the app is damaged or cannot be opened, run `xattr -cr /Applications/Deskflow.app` in Terminal, then open it. Deskflow also needs Accessibility permission to control the pointer.
- **Arch and Omarchy**: install with `sudo pacman -U deskflow-<version>-arch-x86_64.pkg.tar.zst`. On Wayland the desktop must provide the Input Capture and Remote Desktop portals.

## Set up

1. Install Deskflow on every computer.
2. On the computer with the keyboard and mouse, choose **Use this computer's keyboard and mouse**. This computer is the server.
3. On the server, open the screen layout and drag each computer to where it sits on your desk.
4. On each other computer, choose **Use another computer's keyboard and mouse**, enter the server's address, and confirm the server's fingerprint when asked.

## Omarchy and Hyprland

Omarchy runs Hyprland on Wayland, where Deskflow reaches the keyboard and mouse through desktop portals. Hyprland's own portal covers part of what Deskflow needs:

- **As the server** (the Omarchy computer has the keyboard and mouse): works with `xdg-desktop-portal-hyprland`, which provides Input Capture. Clipboard sharing is not available through that portal.
- **As a client** (another computer controls the Omarchy computer): Hyprland's portal has no Remote Desktop support yet. The workaround the Deskflow community uses is to install [`xdg-desktop-portal-luminous`](https://github.com/waycrate/xdg-desktop-portal-luminous) and route those portals to it:

  ```ini
  # ~/.config/xdg-desktop-portal/hyprland-portals.conf
  [preferred]
  default=hyprland;gtk
  org.freedesktop.impl.portal.RemoteDesktop=luminous
  org.freedesktop.impl.portal.ScreenCast=luminous
  org.freedesktop.impl.portal.Clipboard=luminous
  ```

  Then run `systemctl --user restart xdg-desktop-portal.service`.

This is upstream Deskflow behaviour, not something this edition changes. The details and current status are in Deskflow's [Wayland known issues](https://github.com/deskflow/deskflow/discussions/7499).

## What this edition changes

- **Built-in updater.** Help > Check for Updates, or the check on startup, finds a new release in this repository. The app downloads the installer for the computer, checks its SHA-256 against the one published with the release, and only then opens it. On Arch and Omarchy it downloads the package and gives you the `pacman` command.
- **Light and dark mode.** Preferences > Appearance: follow the system, light, or dark.
- **MyEvent Labs links.** The About window links to MyEvent Labs and its social channels.
- Update checks and bug report links point to this repository, not to the upstream project.

Everything else is Deskflow: TLS encryption with fingerprint checks is on by default, screens are arranged on a grid, clipboard sharing works, and one computer is the server.

## Build

Build steps are the same as upstream Deskflow, see the [Deskflow wiki](https://github.com/deskflow/deskflow/wiki). Every push to `master` builds and tests all platforms in GitHub Actions. A `v*` tag publishes a release, which is what the updater and the download site read.

The download site is the static site in [`website/`](../website), hosted on Vercel.

## Licence and credit

Deskflow is Copyright (C) the Deskflow developers, Symless Ltd, Nick Bolton and Chris Schoeneman, and is licensed under [GPL-2.0-only with an OpenSSL exception](../LICENSE). The MyEvent Labs changes are released under the same licence. The source code for every release is in this repository at the release's tag.

MyEvent Labs is not affiliated with the Deskflow project. For help with Deskflow itself, the [Deskflow wiki](https://github.com/deskflow/deskflow/wiki) is the best place to start.

## MyEvent Labs

[Website](https://www.myevent-labs.io) · [LinkedIn](https://www.linkedin.com/company/myevent-labs) · [Instagram](https://www.instagram.com/myeventlabs) · [Facebook](https://www.facebook.com/profile.php?id=61594440112583) · [X](https://x.com/MyEventLabs) · [Threads](https://www.threads.com/@myeventlabs) · [TikTok](https://www.tiktok.com/@myeventlabs) · [YouTube](https://youtube.com/@myevent-labs)
