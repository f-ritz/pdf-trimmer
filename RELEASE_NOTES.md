## Initial release — v0.1.0

A lightweight, offline Windows utility for extracting a continuous range of pages from a PDF into a separate PDF file.

### Features

- Native Windows interface built with C++ and Win32; no Electron or browser runtime.
- Select a source PDF and enter inclusive first and last physical page numbers.
- Save the selected pages to a new file without intentionally modifying the source.
- Copies PDF page content without rasterizing it.
- Validates the page range and checks the output page count before moving the new file into place.
- Background extraction keeps the interface responsive.
- No installation, account, telemetry, or internet connection required for normal use.

### Downloads

- **PDFTrimmer-Windows-x64.zip** — recommended portable package with executable and license notices.
- **PDFTrimmer.exe** — standalone Windows x64 executable.
- **SHA256SUMS.txt** — SHA-256 checksum for the executable.

Extract the ZIP and run PDFTrimmer.exe. Select a PDF, enter the first and last page numbers (starting at 1), then click Save PDF.

### Known limitations

- Windows x64 only; executable is unsigned, so Windows SmartScreen may display a warning.
- Password-protected PDFs that require a password are not supported in this version.
- Document-level bookmarks, signatures, attachments, forms and other interactive features may not transfer. Not intended for redaction or sanitization.
- Memory usage depends on source PDF complexity.
- Initial build release; interactive Windows runtime testing is not yet verified.

Application source is MIT-licensed; third-party dependencies retain their own licenses. Refer to the ZIP for license notices.
