#include <windows.h>
#include <wrl.h>
#include <shellapi.h>
#include <wincrypt.h>
#include <commdlg.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>
#include <deque>
#include "PluginInterface.h"
#include "Docking.h"
#include "WebView2.h"

namespace fs = std::filesystem;
using namespace Microsoft::WRL;
using std::wstring;
namespace {
constexpr auto title = L"Merkdown";
constexpr auto page = L"https://preview.invalid/index.html";
constexpr UINT dispatch = WM_APP + 77;
HINSTANCE dll;
NppData host;
HWND panel;
ComPtr<ICoreWebView2Controller> controller;
ComPtr<ICoreWebView2_3> view;
ComPtr<ICoreWebView2Environment6> printEnvironment;
bool printing;
fs::path base, config, current;
std::deque<wstring> queue;
bool hostReady, automatic, ready, stopping, initialized;
void show();
void toggle();
FuncItem commands[] = {{L"Preview active document", show}, {L"Automatically preview Markdown and Mermaid", toggle}};

LRESULT npp(UINT msg, WPARAM w = 0, LPARAM l = 0) {
    return SendMessage(host._nppHandle, msg, w, l);
}
HWND editor() {
    int index = 0;
    npp(NPPM_GETCURRENTSCINTILLA, 0, (LPARAM)&index);
    return index ? host._scintillaSecondHandle : host._scintillaMainHandle;
}
fs::path activePath() {
    wchar_t path[32768]{};
    npp(NPPM_GETFULLCURRENTPATH, std::size(path), (LPARAM)path);
    return path;
}
bool matches(const fs::path& path, std::initializer_list<const wchar_t*> extensions) {
    for (auto ext : extensions) if (!_wcsicmp(path.extension().c_str(), ext)) return true;
    return false;
}
bool supported(const fs::path& path) {
    return matches(path, {L".md", L".markdown", L".mdown", L".mkd", L".mkdn", L".mmd", L".mermaid"});
}
void hidePreview() {
    if (!panel) return;
    KillTimer(panel, 1);
    if (controller) controller->put_IsVisible(FALSE);
    npp(NPPM_DMMHIDE, 0, (LPARAM)panel);
}
bool detached() {
    return GetAncestor(panel, GA_ROOT) != host._nppHandle;
}
void reportDocking() {
    if (ready && view) view->PostWebMessageAsString(detached() ? L"dock\nfloating" : L"dock\nattached");
}
void toggleDocking() {
    if (!panel || !IsWindowVisible(panel) || !supported(activePath())) return;
    // Notepad++ handles a tab double-click by moving only the active widget.
    // A caption double-click would also move other plugins in this container.
    HWND container = GetParent(GetParent(panel));
    HWND tab = container ? FindWindowEx(container, nullptr, L"SysTabControl32", nullptr) : nullptr;
    if (tab) SendMessage(tab, WM_LBUTTONDBLCLK, MK_LBUTTON, 0);
    reportDocking();
}
void resize() {
    if (!controller) return;
    RECT r{};
    GetClientRect(panel, &r);
    controller->put_Bounds(r);
    controller->put_IsVisible(IsWindowVisible(panel));
}
void refresh() {
    if (stopping || !panel || !IsWindowVisible(panel)) return;
    const auto path = activePath();
    if (!supported(path)) { hidePreview(); return; }
    if (!ready || !view) return;
    if (printing) { SetTimer(panel,1,250,nullptr); return; }
    HWND sci = editor();
    auto size = SendMessage(sci, SCI_GETLENGTH, 0, 0);
    std::vector<char> bytes(size + 1);
    SendMessage(sci, SCI_GETTEXT, bytes.size(), (LPARAM)bytes.data());
    UINT cp = (UINT)SendMessage(sci, SCI_GETCODEPAGE, 0, 0);
    reportDocking();
    if (current != path) {
        view->ClearVirtualHostNameToFolderMapping(L"images.invalid");
        if (path.is_absolute() && !path.native().starts_with(L"\\\\"))
            view->SetVirtualHostNameToFolderMapping(L"images.invalid", path.parent_path().c_str(),
                COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY_CORS);
        current = path;
    }
    wstring packet = npp(NPPM_ISDARKMODEENABLED) ? L"source\ndark:" : L"source\nlight:";
    packet += matches(path, {L".mmd", L".mermaid"}) ? L"mermaid:" : L"markdown:";
    if (path.is_absolute()) packet += std::to_wstring(npp(NPPM_GETCURRENTBUFFERID));
    packet += L'\n';
    const auto start = packet.size();
    packet.resize(start + size);
    int written = MultiByteToWideChar(cp, 0, bytes.data(), (int)size, packet.data()+start, (int)size);
    packet.resize(start + written);
    std::replace(packet.begin()+start, packet.end(), L'\0', L'\ufffd');
    view->PostWebMessageAsString(packet.c_str());
}
bool copyCode(const wstring& text) {
    size_t bytes = (text.size()+1)*sizeof(wchar_t);
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!mem) return false;
    void* data = GlobalLock(mem);
    if (!data) { GlobalFree(mem); return false; }
    memcpy(data, text.c_str(), bytes);
    GlobalUnlock(mem);
    bool ok = false;
    if (OpenClipboard(panel)) {
        ok = EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, mem);
        CloseClipboard();
    }
    if (!ok) GlobalFree(mem);
    return ok;
}
wstring savePng(const wstring& data) {
    DWORD length = 0;
    if (!CryptStringToBinary(data.c_str(), 0, CRYPT_STRING_BASE64, nullptr, &length, nullptr, nullptr) || length < 8) return L"error";
    std::vector<BYTE> bytes(length);
    if (!CryptStringToBinary(data.c_str(), 0, CRYPT_STRING_BASE64, bytes.data(), &length, nullptr, nullptr)
        || memcmp(bytes.data(), "\x89PNG\r\n\x1a\n", 8)) return L"error";
    wchar_t path[32768] = L"diagram.png";
    OPENFILENAME dlg{sizeof(dlg)};
    dlg.hwndOwner = panel;
    dlg.lpstrFile = path;
    dlg.nMaxFile = std::size(path);
    dlg.lpstrFilter = L"PNG image\0*.png\0";
    dlg.lpstrDefExt = L"png";
    dlg.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    if (!GetSaveFileName(&dlg)) return CommDlgExtendedError() ? L"error" : L"cancel";
    if (!matches(path,{L".png"})) return L"error";
    std::ofstream file(fs::path(path), std::ios::binary);
    file.write((char*)bytes.data(), length);
    file.close();
    return file ? L"ok" : L"error";
}
void finishPdf(const wchar_t* result) {
    printing = false;
    if (view && !stopping) view->PostWebMessageAsString((wstring(L"pdf\n") + result).c_str());
}
void exportPdf() {
    if (printing || !view) return;
    printing = true;
    ComPtr<ICoreWebView2_7> printer;
    ComPtr<ICoreWebView2PrintSettings> settings;
    if (!printEnvironment || FAILED(view.As(&printer)) ||
        FAILED(printEnvironment->CreatePrintSettings(&settings))) {
        finishPdf(L"unsupported");
        return;
    }
    // WebView2 print dimensions are in inches.
    if (FAILED(settings->put_Orientation(COREWEBVIEW2_PRINT_ORIENTATION_PORTRAIT)) ||
        FAILED(settings->put_PageWidth(210.0 / 25.4)) ||
        FAILED(settings->put_PageHeight(297.0 / 25.4))) {
        finishPdf(L"error");
        return;
    }
    settings->put_ShouldPrintBackgrounds(TRUE);
    settings->put_ShouldPrintHeaderAndFooter(FALSE);
    wchar_t path[32768]{};
    auto name = current.stem().wstring();
    wcscpy_s(path, ((name.empty() ? L"Merkdown" : name) + L".pdf").c_str());
    OPENFILENAME dlg{sizeof(dlg)};
    dlg.hwndOwner = panel;
    dlg.lpstrTitle = L"Export to PDF";
    dlg.lpstrFile = path;
    dlg.nMaxFile = std::size(path);
    dlg.lpstrFilter = L"PDF document (*.pdf)\0*.pdf\0";
    dlg.lpstrDefExt = L"pdf";
    dlg.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
    if (!GetSaveFileName(&dlg)) {
        finishPdf(CommDlgExtendedError() ? L"error" : L"cancel");
        return;
    }
    if (!matches(path,{L".pdf"}) || FAILED(printer->PrintToPdf(path, settings.Get(),
        Callback<ICoreWebView2PrintToPdfCompletedHandler>([](HRESULT hr, BOOL ok) -> HRESULT {
            finishPdf(SUCCEEDED(hr) && ok ? L"ok" : L"error");
            return S_OK;
        }).Get()))) finishPdf(L"error");
}
void handle(const wstring& msg) {
    if (msg == L"ready" || msg == L"reload") { ready = true; refresh(); }
    else if (msg == L"toggleDocking") toggleDocking();
    else if (msg == L"exportPdf") exportPdf();
    else if (msg.starts_with(L"url\nhttps://") || msg.starts_with(L"url\nhttp://"))
        ShellExecute(panel, L"open", msg.c_str()+4, nullptr, nullptr, SW_SHOWNORMAL);
    else if (msg.starts_with(L"file\n") && current == activePath() && current.is_absolute()) {
        auto relative = msg.substr(5);
        if (relative.empty() || relative.front() == '/' || relative.find_first_of(L":\\\r\n") != wstring::npos) return;
        auto path = (current.parent_path()/relative).lexically_normal();
        std::error_code ec;
        if (!fs::is_regular_file(path, ec) || !npp(NPPM_DOOPEN, 0, (LPARAM)path.c_str()))
            MessageBox(panel,L"Unable to open the linked file.",title,MB_OK);
    } else if (msg.starts_with(L"copy\n") || msg.starts_with(L"download\n")) {
        auto start = msg.find('\n') + 1;
        auto end = msg.find('\n',start);
        if (end == wstring::npos) return;
        auto id = msg.substr(start,end-start), data = msg.substr(end+1);
        wstring result = msg.starts_with(L"copy") ? L"copied\n"+id+(copyCode(data)?L"\nok":L"\nerror")
                                                : L"downloaded\n"+id+L"\n"+savePng(data);
        if (view) view->PostWebMessageAsString(result.c_str());
    }
}
void failed() {
    if (panel) SetDlgItemText(panel,100,L"Preview unavailable. Check the Microsoft Edge WebView2 Runtime and plugin web files.");
}
HRESULT attach(HRESULT hr, ICoreWebView2Controller* ctrl) {
    if (stopping) return S_OK;
    ComPtr<ICoreWebView2> web;
    if (FAILED(hr) || !ctrl || FAILED(ctrl->get_CoreWebView2(&web)) || FAILED(web.As(&view))) { failed(); return S_OK; }
    controller = ctrl;
    resize();
    EventRegistrationToken token{};
    view->add_NavigationStarting(Callback<ICoreWebView2NavigationStartingEventHandler>(
        [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
            LPWSTR uri{};
            args->get_Uri(&uri);
            args->put_Cancel(!uri || wcscmp(uri,page));
            CoTaskMemFree(uri);
            return S_OK;
        }).Get(), &token);
    view->add_NewWindowRequested(Callback<ICoreWebView2NewWindowRequestedEventHandler>(
        [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT {
            return args->put_Handled(TRUE);
        }).Get(), &token);
    view->add_WebMessageReceived(Callback<ICoreWebView2WebMessageReceivedEventHandler>(
        [](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
            LPWSTR uri{}, value{};
            args->get_Source(&uri);
            if (!stopping && uri && !wcscmp(uri,page) && SUCCEEDED(args->TryGetWebMessageAsString(&value)) && value) {
                // Run modal dialogs outside WebView2's callback stack.
                queue.emplace_back(value);
                PostMessage(panel,dispatch,0,0);
            }
            CoTaskMemFree(uri);
            CoTaskMemFree(value);
            return S_OK;
        }).Get(), &token);
    if (FAILED(view->SetVirtualHostNameToFolderMapping(L"preview.invalid",(base/L"web").c_str(),
            COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_DENY)) || FAILED(view->Navigate(page))) failed();
    else ShowWindow(GetDlgItem(panel,100),SW_HIDE);
    return S_OK;
}
INT_PTR CALLBACK dialog(HWND window, UINT msg, WPARAM w, LPARAM) {
    switch (msg) {
    case WM_SIZE: case WM_SHOWWINDOW:
        if (w || msg == WM_SIZE) SetTimer(window,1,100,nullptr);
        if (msg == WM_SHOWWINDOW && controller) controller->put_IsVisible(!!w);
        if (msg == WM_SIZE) resize();
        return TRUE;
    case WM_TIMER:
        if (w != 1) return FALSE;
        KillTimer(window,1);
        refresh();
        return TRUE;
    case dispatch:
        if (!queue.empty() && !stopping) {
            auto data = std::move(queue.front());
            queue.pop_front();
            handle(data);
        }
        return TRUE;
    }
    return FALSE;
}
void show() {
    if (stopping || !supported(activePath())) return;
    if (!panel) {
        panel = CreateDialog(dll,MAKEINTRESOURCE(101),host._nppHandle,dialog);
        if (!panel) return;
        DockedWidgetData dock{};
        dock.hClient = panel;
        dock.pszName = title;
        dock.pszModuleName = L"Merkdown.dll";
        dock.uMask = DWS_DF_CONT_RIGHT;
        npp(NPPM_DMMREGASDCKDLG,0,(LPARAM)&dock);
        initialized = SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED));
        if (!initialized || FAILED(CreateCoreWebView2EnvironmentWithOptions(nullptr,(config/L"Merkdown.WebView2").c_str(),nullptr,
            Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                [](HRESULT hr, ICoreWebView2Environment* env) -> HRESULT {
                    if (!stopping && SUCCEEDED(hr) && env) env->QueryInterface(IID_PPV_ARGS(&printEnvironment));
                    if (!stopping && (FAILED(hr) || !env || FAILED(env->CreateCoreWebView2Controller(panel,
                        Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(attach).Get())))) failed();
                    return S_OK;
                }).Get()))) failed();
    }
    npp(NPPM_DMMSHOW,0,(LPARAM)panel);
    resize();
    refresh();
}
void toggle() {
    if (!WritePrivateProfileString(L"Preview",L"Automatic",automatic ? L"0":L"1",(config/L"Merkdown.ini").c_str())) {
        MessageBox(panel,L"Unable to save the automatic preview preference.",title,MB_OK);
        return;
    }
    automatic = !automatic;
    npp(NPPM_SETMENUITEMCHECK,commands[1]._cmdID,automatic);
}
}
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) dll = instance;
    return TRUE;
}
void setInfo(NppData data) {
    host = data;
    wchar_t path[32768]{};
    GetModuleFileName(dll,path,std::size(path));
    base = fs::path(path).parent_path();
    npp(NPPM_GETPLUGINSCONFIGDIR,std::size(path),(LPARAM)path);
    config = path;
    auto previous = GetPrivateProfileInt(L"Preview",L"Automatic",0,(config/L"MermaidViewer.ini").c_str());
    automatic = GetPrivateProfileInt(L"Preview",L"Automatic",previous,(config/L"Merkdown.ini").c_str()) != 0;
    commands[1]._init2Check = automatic;
}
const wchar_t* getName() { return title; }
FuncItem* getFuncsArray(int* count) { *count = std::size(commands); return commands; }
BOOL isUnicode() { return TRUE; }
LRESULT messageProc(UINT,WPARAM,LPARAM) { return TRUE; }
void beNotified(SCNotification* event) {
    auto code = event->nmhdr.code;
    if (code == NPPN_READY) hostReady = true;
    if (code == NPPN_SHUTDOWN) {
        stopping = true;
        if (controller) controller->Close();
        view.Reset();
        controller.Reset();
        printEnvironment.Reset();
        if (panel) DestroyWindow(panel);
        panel = nullptr;
        if (initialized) CoUninitialize();
    } else if (hostReady && !stopping && (code == NPPN_READY || code == NPPN_BUFFERACTIVATED || code == NPPN_FILESAVED || code == NPPN_FILERENAMED)) {
        if (!supported(activePath())) hidePreview();
        else if (automatic) show();
        else if (panel) SetTimer(panel,1,100,nullptr);
    } else if (panel && (code == NPPN_DARKMODECHANGED || (code == SCN_MODIFIED &&
               (event->modificationType & (SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT))))) SetTimer(panel,1,150,nullptr);
}

