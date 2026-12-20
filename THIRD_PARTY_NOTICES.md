# Third-party components

Visnexo source code is licensed under MIT. The Windows distribution includes separately licensed components.

| Component | License and source |
| --- | --- |
| Qt 6.8.3 | Qt Base, Qt Declarative and Qt SVG are distributed as shared libraries under LGPL-3.0. See the license texts in `licenses` and the [Qt 6.8.3 source archive](https://download.qt.io/archive/qt/6.8/6.8.3/single/). |
| OpenCV 4.10.0 | Apache-2.0. The package includes OpenCV’s license and component notices, including the LGPL notice for the FFmpeg backend. See the [OpenCV 4.10.0 source](https://github.com/opencv/opencv/tree/4.10.0) and [upstream video I/O build and source references](https://github.com/opencv/opencv_3rdparty/tree/394dca6ceb3085c979415e6385996b6570e94153/ffmpeg). |
| SQLite | Public domain. SQLite is used through Qt’s SQL driver. [SQLite copyright information](https://www.sqlite.org/copyright.html). |
| ONNX Runtime 1.22.0 | MIT. See the license and notices in the distribution. [ONNX Runtime source](https://github.com/microsoft/onnxruntime/tree/v1.22.0). |
| Microsoft DirectML 1.15.4 | Microsoft software license terms. See the accompanying DirectML license and notices. [DirectML package](https://www.nuget.org/packages/Microsoft.AI.DirectML/1.15.4). |
| YOLOX-S | Apache-2.0. See the YOLOX license in `licenses` and the [upstream release](https://github.com/Megvii-BaseDetection/YOLOX/releases/tag/0.1.1rc0). |
| Microsoft Visual C++ runtime | Distributed under the applicable Microsoft redistributable terms. [Redistribution information](https://learn.microsoft.com/cpp/windows/redistributing-visual-cpp-files). |

The Windows distribution uses unmodified Qt shared libraries. You may replace them with compatible builds. The Visnexo license places no restriction on reverse engineering for debugging modifications to those libraries.

Optional model files supplied separately remain subject to their own terms. The Visnexo license does not grant rights to those model files.
