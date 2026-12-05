#include <windows.h>
#include <commdlg.h>
#include <qpdf/QPDF.hh>
#include <qpdf/QPDFPageDocumentHelper.hh>
#include <qpdf/QPDFWriter.hh>
#include <filesystem>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <limits>

namespace fs = std::filesystem;
namespace {
constexpr int OpenId = 100, SaveId = 101;
constexpr UINT DoneMessage = WM_APP + 1;
HWND sourceBox{}, firstBox{}, lastBox{}, openButton{}, saveButton{}, statusBox{};
std::wstring source;
bool busy = false;

std::string utf8(const std::wstring& s) {
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (!n) throw std::runtime_error("Invalid Unicode path.");
    std::string out(n, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
    return out;
}
std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (!n) return L"PDF processing failed.";
    std::wstring out(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
    return out;
}
std::wstring field(HWND h) {
    int n = GetWindowTextLengthW(h);
    std::wstring value(n + 1, L'\0');
    GetWindowTextW(h, value.data(), n + 1);
    value.resize(n);
    return value;
}
size_t pageNumber(HWND h) {
    auto s = field(h);
    if (s.empty()) throw std::runtime_error("Enter both page numbers.");
    size_t v = 0;
    for (wchar_t c : s) {
        if (c < L'0' || c > L'9') throw std::runtime_error("Page numbers must be positive integers.");
        size_t digit = c - L'0';
        if (v > (std::numeric_limits<size_t>::max() - digit) / 10) throw std::runtime_error("Page number is too large.");
        v = v * 10 + digit;
    }
    if (!v) throw std::runtime_error("Page numbering starts at 1.");
    return v;
}
std::wstring chooseFile(HWND owner, bool save, const std::wstring& suggested = {}) {
    std::vector<wchar_t> buffer(32768, L'\0');
    if (suggested.size() < buffer.size()) std::copy(suggested.begin(), suggested.end(), buffer.begin());
    OPENFILENAMEW d{};
    d.lStructSize = sizeof(d); d.hwndOwner = owner;
    d.lpstrFilter = L"PDF documents (*.pdf)\0*.pdf\0All files (*.*)\0*.*\0";
    d.lpstrFile = buffer.data(); d.nMaxFile = static_cast<DWORD>(buffer.size()); d.lpstrDefExt = L"pdf";
    d.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    BOOL ok = save ? GetSaveFileNameW(&d) : GetOpenFileNameW(&d);
    if (!ok && CommDlgExtendedError()) throw std::runtime_error("The Windows file dialog failed.");
    return ok ? std::wstring(buffer.data()) : std::wstring();
}
bool sameFile(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    if (fs::equivalent(a, b, ec)) return true;
    auto aa = fs::absolute(a).lexically_normal().wstring();
    auto bb = fs::absolute(b).lexically_normal().wstring();
    return CompareStringOrdinal(aa.c_str(), -1, bb.c_str(), -1, TRUE) == CSTR_EQUAL;
}
struct TempFile {
    fs::path path;
    explicit TempFile(const fs::path& directory) {
        wchar_t name[MAX_PATH]{};
        if (!GetTempFileNameW(directory.c_str(), L"pdt", 0, name))
            throw std::runtime_error("Could not create a temporary file in the destination folder.");
        path = name;
    }
    ~TempFile() { std::error_code ec; fs::remove(path, ec); }
};
void extract(const std::wstring& input, const std::wstring& output, size_t first, size_t last) {
    if (sameFile(input, output)) throw std::runtime_error("Choose a different filename. The original PDF must not be overwritten.");
    QPDF original;
    auto in = utf8(input);
    original.processFile(in.c_str());
    auto pages = QPDFPageDocumentHelper(original).getAllPages();
    if (first > last || last > pages.size())
        throw std::runtime_error("Invalid page range. This PDF contains " + std::to_string(pages.size()) + " pages.");
    QPDF result;
    result.emptyPDF();
    QPDFPageDocumentHelper destination(result);
    for (size_t i = first - 1; i < last; ++i) destination.addPage(pages.at(i), false);
    TempFile temp(fs::absolute(output).parent_path());
    {
        auto name = utf8(temp.path.wstring());
        QPDFWriter writer(result, name.c_str());
        writer.write();
    }
    {
        QPDF verification;
        auto name = utf8(temp.path.wstring());
        verification.processFile(name.c_str());
        if (QPDFPageDocumentHelper(verification).getAllPages().size() != last - first + 1)
            throw std::runtime_error("Output verification failed. No PDF was saved.");
    }
    if (sameFile(input, output)) throw std::runtime_error("The destination refers to the original PDF.");
    if (!MoveFileExW(temp.path.c_str(), output.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Could not save the output PDF. Check permissions and whether it is open in another program.");
}
struct Result { bool success; std::wstring message; };
void setBusy(bool value) {
    busy = value;
    EnableWindow(openButton, !value); EnableWindow(firstBox, !value); EnableWindow(lastBox, !value);
    EnableWindow(saveButton, !value && !source.empty());
}
HWND control(HWND parent, const wchar_t* type, const wchar_t* caption, DWORD style, int x, int y, int w, int h, int id = 0, DWORD ex = 0) {
    HWND c = CreateWindowExW(ex, type, caption, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return c;
}
LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        control(hwnd, L"STATIC", L"Source PDF", 0, 16, 15, 350, 20);
        sourceBox = control(hwnd, L"EDIT", L"", ES_READONLY | ES_AUTOHSCROLL, 16, 37, 354, 25, 0, WS_EX_CLIENTEDGE);
        openButton = control(hwnd, L"BUTTON", L"Browse...", WS_TABSTOP, 380, 36, 90, 27, OpenId);
        control(hwnd, L"STATIC", L"First page", 0, 16, 81, 100, 20);
        control(hwnd, L"STATIC", L"Last page", 0, 150, 81, 100, 20);
        firstBox = control(hwnd, L"EDIT", L"1", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, 16, 103, 115, 26, 0, WS_EX_CLIENTEDGE);
        lastBox = control(hwnd, L"EDIT", L"1", ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, 150, 103, 115, 26, 0, WS_EX_CLIENTEDGE);
        control(hwnd, L"STATIC", L"Inclusive range; page 1 is the first physical page.", 0, 16, 142, 454, 20);
        saveButton = control(hwnd, L"BUTTON", L"Save PDF...", WS_TABSTOP | BS_DEFPUSHBUTTON, 350, 171, 120, 32, SaveId);
        statusBox = control(hwnd, L"STATIC", L"Select a PDF to begin.", 0, 16, 211, 454, 45);
        setBusy(false);
        return 0;
    case WM_COMMAND:
        if (busy || HIWORD(wp) != BN_CLICKED) return 0;
        try {
            if (LOWORD(wp) == OpenId) {
                auto selected = chooseFile(hwnd, false);
                if (!selected.empty()) {
                    source = selected;
                    SetWindowTextW(sourceBox, source.c_str());
                    SetWindowTextW(firstBox, L"1"); SetWindowTextW(lastBox, L"1");
                    SetWindowTextW(statusBox, L"Enter the pages to extract.");
                    setBusy(false);
                }
            } else if (LOWORD(wp) == SaveId && !source.empty()) {
                size_t first = pageNumber(firstBox), last = pageNumber(lastBox);
                if (last < first) throw std::runtime_error("Last page cannot be before first page.");
                auto p = fs::path(source);
                auto suggested = p.parent_path() / (p.stem().wstring() + L"_pages_" + std::to_wstring(first) + L"-" + std::to_wstring(last) + L".pdf");
                auto output = chooseFile(hwnd, true, suggested.wstring());
                if (output.empty()) return 0;
                auto input = source;
                setBusy(true);
                SetWindowTextW(statusBox, L"Extracting pages... Please keep this window open.");
                std::thread([hwnd, input, output, first, last] {
                    auto r = std::make_unique<Result>();
                    try { extract(input, output, first, last); r->success = true; r->message = L"Saved " + std::to_wstring(last - first + 1) + L" page(s). Original unchanged."; }
                    catch (const std::exception& e) { r->success = false; r->message = wide(e.what()); }
                    catch (...) { r->success = false; r->message = L"Unexpected PDF processing error."; }
                    if (PostMessageW(hwnd, DoneMessage, 0, reinterpret_cast<LPARAM>(r.get()))) r.release();
                }).detach();
            }
        } catch (const std::exception& e) {
            setBusy(false); SetWindowTextW(statusBox, L"Ready.");
            MessageBoxW(hwnd, wide(e.what()).c_str(), L"PDF Trimmer", MB_OK | MB_ICONERROR);
        }
        return 0;
    case DoneMessage: {
        std::unique_ptr<Result> r(reinterpret_cast<Result*>(lp));
        setBusy(false);
        SetWindowTextW(statusBox, r->success ? r->message.c_str() : L"Extraction failed. Original unchanged.");
        if (!r->success) MessageBoxW(hwnd, r->message.c_str(), L"PDF Trimmer", MB_OK | MB_ICONERROR);
        return 0;
    }
    case WM_CLOSE:
        if (!busy) DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    default: return DefWindowProcW(hwnd, msg, wp, lp);
    }
}
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    WNDCLASSW cls{};
    cls.lpfnWndProc = windowProc; cls.hInstance = instance; cls.lpszClassName = L"PDFTrimmerWindow";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW); cls.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    if (!RegisterClassW(&cls)) return 1;
    constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r{0, 0, 486, 266}; AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowW(cls.lpszClassName, L"PDF Trimmer", style, CW_USEDEFAULT, CW_USEDEFAULT,
        r.right - r.left, r.bottom - r.top, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show); UpdateWindow(hwnd);
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    return static_cast<int>(msg.wParam);
}
