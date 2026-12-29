# Release notes

## 2.0.0

- Configure up to 128 camera channels and jump directly to a Mosaic page. Preview tiles load for the visible page, while background channels continue capturing and recording.
- Recognize recordings with three-digit channel numbers, load recording controls for the selected channel, and group activity list refreshes when several channels update together.
- Reduce preview image size automatically in dense Mosaic layouts. Single-camera views and digital zoom restore the available detail in automatic mode.
- Write motion events in bounded background batches, keeping thumbnail processing and database writes away from the capture loop.
- Document minimum and recommended hardware and record separate preview and recording workloads.

The 128-channel limit is for configuration. Short synthetic workloads exercised all 128 channels, with reduced frame cadence and interface delays during combined recording. Sustained 128-camera recording remains under qualification. See the [system requirements](README.md#system-requirements) for sizing guidance.

## 1.9.0

- Open private RTSP, HTTP, and HTTPS outputs from external camera gateways through the **Video gateway** option. HLS playlists get longer connection and read timeouts and appear as HLS in source details.
- Save and reopen gateway sources from the Camera Hub. Live source details show connection status, time to first frame, time since the last frame, reconnection attempts, explicit port, and bitrate when reported.

## 1.8.0

- Start and pause Mosaic patrols in the regular grid or in full screen. Set a duration of 5 to 120 seconds per page for each camera set and for All channels.
- Browse finalized recordings by channel and local date in the new timeline. See gaps and unavailable files, and open a segment at the selected time when it covers that moment.

## 1.7.0

- Filter events by registered camera, date range, or classification and open finalized recordings at the matching event frame.
- Show secondary copy status per recording and retry failed copies using the original destination.
- Keep the recording destination and status visible in the channel controls.

## 1.6.0

- Make motion events easier to review with camera names, channel filtering, per-channel preview settings, and a 30-second default interval for new profiles.
- Clarify continuous recording and segment duration and show available local volume space for primary and secondary destinations.
- Explain Monitor metrics and show the stream bitrate reported by the capture backend when available.

## 1.5.0

- Create or import site plans in Monitoring → Maps and group them by property, building, floor, or sector. Set real dimensions, draw areas, walls, doors, and gates, and place cameras by dragging or entering measurements in meters. Zoom and pan large plans. Camera markers distinguish live video, inactivity, reconnection, stalled video, and source or recording errors.
- Connect to a private ONVIF service by address using the camera or recorder's local account.
- Use documented RTSP presets for supported Tapo, Hikvision/HiLook, Intelbras/Dahua and EZVIZ devices. Enter local credentials separately and select the recorder channel or substream where supported.
- Find ONVIF endpoints even when they require a local account, open them by private IP and ONVIF port, and view reported device identity and stream details before or after connecting.
- Use custom RTSP stream parameters and the Tapo telephoto preset for supported dual-lens models. Channel aliases take precedence over saved source names in Monitor and Mosaic.

## 1.4.0

- Save named Mosaic sets with channels in a custom order. Open, edit, or remove sets while sources and recordings continue, and restore the last selected set after restarting Visnexo.
- See video, recording, and stalled-source counts across the current Mosaic set. Filter stalled sources across pages to find an interrupted feed quickly.
- Start optional page rotation in full-screen Mosaic to cycle through the grid every 15 seconds. Rotation pauses while you enlarge a channel or filter stalled sources.

## 1.3.0

- Added 32-channel Mosaic with up to 16 channels per page, active-channel filtering, and optional camera controls on the full-screen grid.
- Mosaic remembers its layout, starting channels, active-channel filter, and full-screen control preference.
- Added a Windows Qt platform fallback for launches from environments that request another platform. Packaging checks that the Windows plugin is present.
- Added Linux and macOS source builds with ONNX Runtime CPU, platform camera access, protected camera catalogs, and native CI.
- Added a Microsoft Store MSIX packaging script and the application privacy notice.

## 1.2.0

- Unified digital zoom, drag, fill, reset, and physical PTZ controls across Original, Processed, and AI, including full screen.
- Added a processed background for AI. The displayed effect and detection boxes use the same captured frame.
- Corrected the default left and right PTZ directions for the tested camera and added a per-channel horizontal inversion setting.

## 1.1.0

- Added the Original/Processed toggle and effect selection in full screen, including for an isolated Mosaic channel.
- Added green and cyan phosphor simulations and a color-preserving shadow filter.

- Made the PTZ panel draggable and accessible in full screen. Improved ONVIF compatibility with bounded continuous movement followed by Stop.

- Added motion masks, motion foreground, optical flow, sharpening, and a JPEG recompression difference view.
- Added configurable clips from 5 seconds to 10 minutes alongside segmented recording.
- Added saved primary and secondary destinations. Finalized segments can be copied to a locally synced folder.

## 1.0.0

First public release for Windows x64.

- Monitor USB, authorized local network, and file sources across up to 16 channels.
- Review motion events, adjust logging intervals, and browse session history.
- Record segmented video, organize image captures, and restore media from Trash.
- Run local object detection with the included YOLOX-S model.
- Use the four-section interface in Brazilian Portuguese, European Portuguese, Spanish, or English.

The Windows installer adds desktop and Start menu shortcuts. A portable ZIP and SHA-256 checksums are also available. See the [installation instructions](README.md#-install-on-windows) and [third-party notices](THIRD_PARTY_NOTICES.md).
