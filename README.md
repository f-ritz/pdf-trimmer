# PDF Trimmer

A small, offline, native Windows utility for saving a contiguous range of PDF pages into a new PDF. No Electron, browser, account, background service, or network access. Built with C++17, Win32 and qpdf.

## Usage

1. Open `PDFTrimmer.exe` and click **Browse**.
2. Enter the first and last physical page numbers (inclusive; the first PDF page is 1).
3. Click **Save PDF**, select a different filename, and save.

The original is never intentionally modified. The output is written to a temporary file, reopened to check the page count, and only then moved to its destination. Page content is copied rather than rasterized. Extraction runs on a worker thread to keep the GUI responsive.

This initial version supports ordinary PDFs, not password-protected files requiring a password. Document-level bookmarks, forms, signatures, attachments, and other interactive features may not carry over; it is not a redaction or sanitization tool. Very large PDFs still require memory for PDF objects. There is no installer and no telemetry.

## Windows build

GitHub Actions builds a 64-bit Release executable on each push. After a successful run, download **PDFTrimmer-Windows-x64** from the Actions run's Artifacts section and extract the ZIP. The intended executable is statically linked to qpdf and its dependencies, with Windows system DLLs supplied by Windows itself. Keep included third-party notices with any redistribution. The binary is unsigned.

For local builds, install Visual Studio 2022 C++ build tools, CMake and vcpkg, then run PowerShell:

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build --config Release
```

Output: `build/Release/PDFTrimmer.exe`.

## Verification status

Initial source is not yet compiled or tested on Windows. The workflow is provided for the first build. Test a one-page range, a multi-page range, invalid ranges, same-file rejection, cancellation, and a large PDF before release. Inspect the exported pages against the original.

See LICENSE for the application license. qpdf and its dependencies retain their respective licenses.
