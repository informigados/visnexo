<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/app/visnexo-dark.svg">
  <img src="images/app/visnexo-light.svg" alt="Visnexo" width="306" height="80">
</picture>

Local video monitoring, motion review, and image capture for Windows.

[![Release](https://img.shields.io/github/v/release/informigados/visnexo?logo=github)](https://github.com/informigados/visnexo/releases)
[![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4)](#-install-on-windows)
[![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)](https://www.qt.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

## 📥 Install on Windows

Open the [1.2.0 release](https://github.com/informigados/visnexo/releases/tag/v1.2.0) and download `Visnexo-1.2.0-windows-x64-setup.exe`. The installer creates shortcuts in the Start menu and on your desktop. It runs under your Windows account and lets you choose the interface language.

For portable use, extract `Visnexo-1.2.0-windows-x64-portable.zip` and run `Visnexo.exe` from the extracted folder. Keep the files together. The release includes `SHA256SUMS.txt` for download verification. The installer is unsigned and Windows may show a SmartScreen notice.

## 🖥️ What you can do

| Section | Tools |
| --- | --- |
| Monitoring | Open a Windows video device, an authorized IP camera over Ethernet or Wi-Fi, or a local video file. Arrange up to 16 channels in Mosaic and switch between grid, enlarged, and full-screen views. |
| Media | Record video in segments, capture PNG images, organize albums, and restore or permanently delete items in Trash. |
| Activity | Review movement events and session history, save observations, and export records. Event logging can be paused or limited per channel. |
| More | Open About and search the built-in Help guide. Press F1 for help with the current page. |

## 🚀 Start monitoring

1. Open **Monitoring → Monitor** and select a camera or choose **Open video**.
2. For multiple sources, open **Mosaic** and set the source on each channel.
3. Use **Media → Recordings** to choose a writable folder, or open **Captures** to save a frame.
4. Open **Activity → Events** to review motion or adjust how often events are saved.

The processed view includes motion masks, optical flow, sharpening, shadow lift, green and cyan night-vision simulations, and a JPEG recompression difference view. In full screen, use the upper bar to switch between Original, Processed, and AI. The AI view can show the processed image from the same frame as its detections. In full-screen Mosaic, enlarge a channel to access its own controls. Visual differences in the JPEG view alone cannot establish whether footage was edited.

In **Media → Recordings**, use **Record clip** for durations from 5 seconds to 10 minutes, or start a continuous recording with file segmentation. Under **Destinations**, choose a primary folder and an optional secondary folder. For cloud storage, select a folder synced by OneDrive, Google Drive, or another Windows client. Visnexo reports the local copy result. The sync client handles cloud delivery.

Use **Local network** to discover compatible ONVIF cameras on the local network. In **Mosaic → Source**, you can also enter an RTSP, HTTP, or HTTPS URL using the device's private IP. Manual URLs omit credentials, query parameters, and fragments.

Open **Controls** in the Monitor's **Original** view or in a Mosaic tile to manage the source, image settings, snapshots, and recording. Original, Processed, and AI support digital zoom, drag, fill, and reset in the window and in full screen. A compatible ONVIF profile enables the **PTZ** button in each view. **Invert left and right** is saved per channel and is off by default. A direct stream URL carries video only.

Light and dark themes are available. The application starts in Brazilian Portuguese on a fresh portable profile. Use the language selector to switch to European Portuguese, Spanish, or English.

## 🔒 Where your data stays

Application records are stored under the current Windows profile. Video recordings and exports go to folders you choose. The included YOLOX-S detector runs locally through ONNX Runtime. The categories available depend on the loaded model. Review automated suggestions before using them as observations.

## 🔧 Run from source

Use Windows x64, Visual Studio 2026 with **Desktop development with C++**, CMake 4.2 or newer, and Git. Run the following from the repository root in PowerShell.

~~~powershell
.\scripts\setup.ps1
.\scripts\build.ps1
~~~

The executable is generated at `out/build/Release/Visnexo.exe`. For the Windows installer, install Inno Setup 6 and run `.\scripts\package.ps1` after the build.

## 📚 Project resources

- [Contributing](CONTRIBUTING.md)
- [Security policy](SECURITY.md)
- [Release notes](CHANGELOG.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)

## 👥 Authors

- [Alex Brito](https://github.com/alexbritodev)
- [INformigados](https://github.com/informigados)

## 📄 License

Visnexo source code is available under the [MIT License](LICENSE). Bundled libraries and models retain their [own terms](THIRD_PARTY_NOTICES.md).
