<picture>
  <source media="(prefers-color-scheme: dark)" srcset="images/app/visnexo-dark.svg">
  <img src="images/app/visnexo-light.svg" alt="Visnexo" width="306" height="80">
</picture>

Local video monitoring, motion review, and image capture. Windows downloads and Linux/macOS source builds.

[![Release](https://img.shields.io/github/v/release/informigados/visnexo?logo=github)](https://github.com/informigados/visnexo/releases)
[![Windows x64](https://img.shields.io/badge/Windows-x64-0078D4)](#-install-on-windows)
[![Qt](https://img.shields.io/badge/Qt-6-41CD52?logo=qt)](https://www.qt.io/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow)](LICENSE)

## Monitor in action

![Visnexo Monitor in English playing a bird video, with the original feed, grayscale processing, and an AI detection side by side](images/screenshots/monitor-en.png)

Visnexo 1.9.0 running in English with a local demo video and bird detection using the included YOLOX-S model. The screenshot adapts footage by Natuur Digitaal (Marc Plomp) and Stichting Natuurbeelden. [Original video](https://commons.wikimedia.org/wiki/File:Huismus_op_verschillende_feeders-4961733.webm) · [Screenshot and footage license: CC BY-SA 3.0 NL](https://creativecommons.org/licenses/by-sa/3.0/nl/).

## 📥 Install on Windows

Open the [2.0.0 release](https://github.com/informigados/visnexo/releases/tag/v2.0.0) and download `Visnexo-2.0.0-windows-x64-setup.exe`. The installer creates shortcuts in the Start menu and on your desktop. It runs under your Windows account and lets you choose the interface language.

For portable use, extract `Visnexo-2.0.0-windows-x64-portable.zip` and run `Visnexo.exe` from the extracted folder. Keep the files together. The release includes `SHA256SUMS.txt` for download verification. The installer is unsigned and Windows may show a SmartScreen notice.

## System requirements

These are starting points for a Windows workstation. Select hardware based on the resolution, codec, frame rate, number of simultaneously open feeds, recording settings, and AI workload.

| Component | Minimum for basic use | Recommended starting point |
| --- | --- | --- |
| Operating system | Windows 10 or 11, 64-bit | Windows 11, 64-bit, with current graphics drivers |
| CPU | 64-bit processor with 4 physical cores | Modern processor with 6 to 8 physical cores |
| RAM | 8 GB | 16 GB for general use, 32 GB to plan a larger deployment |
| GPU | Integrated or discrete GPU with a supported Windows driver | DirectX 12 GPU for optional DirectML inference. A discrete GPU with 6 GB of VRAM is a starting point for testing AI across several feeds. |
| Storage | SSD with 2 GB free for the app and local data, plus space for recordings | SSD for the app and database, with a dedicated recording volume sized for the measured output and retention period |
| Network for IP cameras | Private network reachable from the computer | Wired Gigabit Ethernet or faster, sized from the sum of concurrently received stream bitrates |

Start with one or a few cameras when using minimum hardware. Recording and motion detection can run without a discrete GPU. DirectML accelerates supported AI inference, while video decoding and AVI encoding have their own CPU and disk costs. Size retention from measured recording output. For example, 1 Mbps recorded continuously uses approximately 10.8 GB per day before adding storage headroom or copies.

Visnexo 2.0.0 has 128 configurable slots. A short Windows benchmark on a Core i5-10400F with 16 GB of RAM exercised 128 local 640 × 360 feeds at 10 FPS without AI. Preview passed the initial benchmark. Combined recording wrote video on all 128 channels, with reduced capture cadence and interface delays. Sustained operation at this scale remains under qualification. Large deployments should measure preview, recording, storage, and AI separately before choosing a camera count per computer.

## 🖥️ What you can do

| Section | Tools |
| --- | --- |
| Monitoring | Open a local camera, an authorized IP stream, or a video file. Mosaic provides 128 configurable channel slots with up to 16 per page, named sets, direct page selection, a stalled-feed filter, and configurable patrols. |
| Media | Record video in segments, capture PNG images, organize albums, and restore or permanently delete items in Trash. |
| Activity | Review movement events and session history, save observations, and export records. Event logging can be paused or limited per channel. |
| More | Open About and search the built-in Help guide. Press F1 for help with the current page. |

## 🚀 Start monitoring

1. Open **Monitoring → Monitor** and select a camera or choose **Open video**.
2. For multiple sources, open **Mosaic** and set the source on each channel.
3. Use **Media → Recordings** to choose a writable folder, or open **Captures** to save a frame.
4. Open **Activity → Events** to review motion or adjust how often events are saved.

In **Events**, filter by registered camera, date range, or classification. **Open recording** finds a finalized segment from the same capture session and opens it at the event frame. Links are available for new events and recordings made with 1.7.0. To play from the indexed frame, free channel C1 first.

In **Recordings → Timeline**, choose a channel and local date to see indexed video coverage and unavailable files. Move the time cursor and open a segment. When it covers the selected time, the viewer opens there. The timeline covers finalized recordings with capture timestamps from 1.8.0 onward. Older files remain in the Recordings list.

The processed view includes motion masks, optical flow, sharpening, shadow lift, green and cyan night-vision simulations, and a JPEG recompression difference view. In full screen, use the upper bar to switch between Original, Processed, and AI. The AI view can show the processed image from the same frame as its detections. In full-screen Mosaic, enlarge a channel to access its own controls. Visual differences in the JPEG view alone cannot establish whether footage was edited.

In **Mosaic**, open **Sets** to save and switch between named groups of channels in a custom order. Use **Configure patrol** to save a duration of 5 to 120 seconds per page for the current set or for **All channels**. With two or more pages, select **Start patrol**. The patrol pauses while you enlarge a channel, configure the patrol, or filter stalled feeds. It stops when you switch sets, leave Mosaic, or exit full screen.

Enter the page number to jump directly to it. Mosaic creates previews only for visible tiles and reduces preview cadence and image size in dense grids. Capture, recording, and enabled AI continue across pages. For lower input bandwidth and decoding load, select a camera substream where the device provides one.

In **Media → Recordings**, use **Record clip** for durations from 5 seconds to 10 minutes, or start a continuous recording with file segmentation. Under **Destinations**, choose a primary folder and an optional secondary folder. For cloud storage, select a folder synced by OneDrive, Google Drive, or another Windows client. Visnexo reports the local copy result. The sync client handles cloud delivery.

New recordings show their secondary copy status in the recordings list. **Retry copy** uses the destination saved with the original segment when both the source file and destination are available.

### Camera connections

| Connection | Supported by Visnexo |
| --- | --- |
| ONVIF | Discover compatible cameras on the local network or connect by private IPv4 address and port. ONVIF supplies device information and stream profiles when the device reports them. Video uses RTSP. PTZ is available when the selected profile exposes it. |
| RTSP | Open a video URL on a private IPv4 address. Custom RTSP URLs can include stream parameters. Enter local credentials in the separate fields. Presets are available for compatible Intelbras/Dahua, Hikvision/HiLook, TP-Link Tapo, and EZVIZ devices. Channel and stream options depend on the device. |
| HTTP or HTTPS | Open a direct video URL on a private IPv4 address, without credentials or query parameters. The endpoint must deliver a video stream that the app can decode. |
| USB | Open webcams and capture devices that the operating system exposes as cameras. |

Use **Local network** for discovery or **Source → Connect by address** for manual setup. **Source identification** shows manufacturer, model, firmware, and stream details when available. Wi-Fi, Ethernet, and PoE can carry compatible IP camera connections. For coaxial cameras connected to a DVR, use the video channel exposed by the recorder over RTSP or ONVIF.

A remote camera may be reachable through a private routed network, such as a VPN, if it exposes a supported stream. Use its private address for manual setup. JT/T 808 and JT/T 1078 cellular devices require a compatible gateway to make their video available through a supported private stream. Visnexo 1.8.0 has no native receiver for these protocols.

Use **Source → Connect by address → Video gateway** for private gateway outputs, including HLS playlists over HTTP or HTTPS. Paste the media URL after the gateway starts the stream. For HTTP and HTTPS, use an authorized output that works without a dashboard login, API headers, or URL tokens. Enter RTSP credentials separately if required.

After video appears, save the source to reopen it from the Camera Hub. Open **Source identification** from the source controls to check live connection status, time to first frame, time since the last frame, reconnection attempts, and bitrate when reported.

In **Monitoring → Maps**, draw areas, walls, doors, and gates or import a floor plan image. Group plans by property or building and label each floor or sector. Enter the overall width and height in meters to place and size elements precisely. Zoom into large plans and open live channels directly from their markers. The legend distinguishes inactive cameras, live video, reconnection, and errors.

Open **Controls** in the Monitor's **Original** view or in a Mosaic tile to manage the source, image settings, snapshots, and recording. Original, Processed, and AI support digital zoom, drag, fill, and reset in the window and in full screen. A compatible ONVIF profile enables the **PTZ** button in each view. **Invert left and right** is saved per channel and is off by default. A direct stream URL carries video only.

Light and dark themes are available. The application starts in Brazilian Portuguese on a fresh portable profile. Use the language selector to switch to European Portuguese, Spanish, or English.

## 🔒 Where your data stays

Application records are stored under the current operating-system profile. Video recordings and exports go to folders you choose. The included YOLOX-S detector runs locally through ONNX Runtime. The categories available depend on the loaded model. Review automated suggestions before using them as observations.

## 🔧 Run from source

### Windows x64

Use Windows x64, Visual Studio 2026 with **Desktop development with C++**, CMake 4.2 or newer, and Git. Run the following from the repository root in PowerShell.

~~~powershell
.\scripts\setup.ps1
.\scripts\build.ps1
~~~

The executable is generated at `out/build/Release/Visnexo.exe`. For the Windows installer, install Inno Setup 6 and run `.\scripts\package.ps1` after the build.

### Linux and macOS

Install a C++20 compiler, CMake 3.25 or newer, Ninja, Qt (Base, Declarative and SVG), GoogleTest, and OpenSSL 3. On Ubuntu 24.04, install `libopencv-dev libgtest-dev libssl-dev` alongside Qt 6.8 or newer. On macOS, use Xcode 26 and Qt 6.10 or newer, and install `ffmpeg@7`, `pkgconf`, `googletest`, and `openssl@3` with Homebrew. The setup script builds OpenCV 4.10 against that FFmpeg version on macOS. Configure there with `-DOpenCV_ROOT="$PWD/.deps/opencv-native"` and `-DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"`.

```sh
bash scripts/setup-native.sh
cmake -S . -B out/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build out/native
ctest --test-dir out/native --output-on-failure
```

If CMake cannot find Qt or OpenSSL, pass their installation directories with `-DCMAKE_PREFIX_PATH` and `-DOPENSSL_ROOT_DIR`. The setup script supplies the verified ONNX Runtime CPU SDK and YOLOX-S model for Linux x64, Apple Silicon, and Intel Macs. For another architecture, supply its compatible ONNX Runtime 1.22 SDK with `-DONNXRUNTIME_ROOT` and put the model at `models/yolox_s.onnx` before configuring.

Run `out/native/Visnexo` on Linux or `open out/native/Visnexo.app` on macOS. These are source builds that use the system's installed dependencies. macOS requests camera access when you open the camera. On Linux, persistent USB presets require a stable device entry under `/dev/v4l/by-id`.

### Microsoft Store packaging

After building the Windows distribution, use the package identity and publisher provided in Microsoft Partner Center. Install the Windows SDK with MakeAppx, then run the following:

```powershell
.\scripts\package-store.ps1 -IdentityName '<Package identity name>' -Publisher '<Publisher distinguished name>'
```

The script produces a validated, unsigned MSIX for the desktop app. It uses the `runFullTrust` capability to keep existing desktop camera, local network, and user-selected recording folder workflows. Submit the package and the public privacy notice through Partner Center using the reserved identity. The Store handles signing for approved MSIX submissions. For local installation of an MSIX outside the Store, sign it with a trusted certificate that matches the package publisher.

## 📚 Project resources

- [Contributing](CONTRIBUTING.md)
- [Security policy](SECURITY.md)
- [Release notes](CHANGELOG.md)
- [Privacy notice](PRIVACY.md)
- [Third-party notices](THIRD_PARTY_NOTICES.md)

## 👥 Authors

- [Alex Brito](https://github.com/alexbritodev)
- [INformigados](https://github.com/informigados)

## 📄 License

Visnexo source code is available under the [MIT License](LICENSE). Bundled libraries and models retain their [own terms](THIRD_PARTY_NOTICES.md).
