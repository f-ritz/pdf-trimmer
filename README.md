# PDF Trimmer

**Extract the pages you need. Keep the original intact.**

PDF Trimmer is a lightweight, portable Windows application for extracting a range of pages from a PDF document and saving them as a separate PDF. It works entirely on your computer, without uploading documents or requiring an internet connection.

![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D4)
![License](https://img.shields.io/badge/license-MIT-blue)
[![Build](https://github.com/f-ritz/pdf-trimmer/actions/workflows/build.yml/badge.svg)](https://github.com/f-ritz/pdf-trimmer/actions/workflows/build.yml)

## Download

**[Download from GitHub Releases](https://github.com/f-ritz/pdf-trimmer/releases)**

Choose the Windows x64 portable ZIP package, extract it to a folder of your choice, and launch `PDFTrimmer.exe`. No installation or separate runtime is required by design.

## Features

- Extract any contiguous range of pages, including a single page.
- Preserve the original PDF page content without rasterization.
- Save to a separate file without overwriting the source document.
- Native Windows interface with background processing.
- Validate page ranges and verify the output page count before saving.
- Fully local processing — no accounts, uploads, or telemetry.

## Usage

1. Launch **PDF Trimmer** and click **Browse** to select a PDF.
2. Enter the **First page** and **Last page** of the desired range.
3. Click **Save PDF**, choose an output filename, and save.

Page numbers are inclusive and refer to the physical position of each page in the PDF, starting at 1. Printed page numbers may differ.

For example, entering pages **25–40** creates a new 16-page PDF. The source document remains unchanged.

## System requirements

| Component | Requirement |
| --- | --- |
| Operating system | Windows 10 or 11 (64-bit) |
| Architecture | x64 |
| Internet connection | Not required for document processing |
| Installation | Portable executable |

The executable is unsigned; Windows SmartScreen may display a warning.

## PDF compatibility

PDF Trimmer copies page content using [qpdf](https://github.com/qpdf/qpdf). Text, graphics, and images are preserved without converting pages to images. Documents requiring a password are not supported. Document-level bookmarks, digital signatures, attachments, and interactive form features may not transfer. PDF Trimmer is not a redaction or document sanitization tool. Memory requirements depend on the size and complexity of the source PDF.

## Build from source

The application is written in C++17 using the native Win32 API. To compile it, install Visual Studio 2022 C++ Build Tools, CMake, and vcpkg. Set `VCPKG_ROOT` to your vcpkg installation directory and run the following in PowerShell:

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
```

The resulting executable is located at `build/Release/PDFTrimmer.exe`.

## License

PDF Trimmer is distributed under the [MIT License](LICENSE). qpdf and other dependencies are distributed under their respective licenses. Retain the accompanying license notices when redistributing the application.

For bug reports and suggestions, please use the [GitHub issue tracker](https://github.com/f-ritz/pdf-trimmer/issues).
