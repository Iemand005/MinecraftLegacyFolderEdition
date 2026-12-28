// Minimal shell namespace extension: a Win32 label in the folder area. No DirectUI.
#include <windows.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <new>
#include "../../IShellFolder/Common.h"

// {7B1E4C2A-9D3F-4E8B-A6C1-5F0D2B8E9A47}
static const CLSID CLSID_Hello = {0x7B1E4C2A,0x9D3F,0x4E8B,{0xA6,0xC1,0x5F,0x0D,0x2B,0x8E,0x9A,0x47}};
#define WNDCLASS_NAME L"HelloFolderView"

static HINSTANCE g_inst;
static LONG g_objects;

// The view owns the window in the folder area
class HelloView : public IShellView, public IFolderView {
    LONG m_ref = 1;
    HWND m_hwnd = nullptr;
    IShellBrowser* m_browser = nullptr;
    IShellFolder* m_folder;

    static void LaunchApp(HWND host) {
        const WCHAR* exe = L"D:\\MCLCE-MinecraftConsoles-09df892\\build\\windows64\\Minecraft.Client\\Debug\\Minecraft.Client.exe";
        const WCHAR* dir = L"D:\\MCLCE-MinecraftConsoles-09df892\\build\\windows64\\Minecraft.Client\\Debug";

        WCHAR cmd[MAX_PATH + 64];
        wsprintfW(cmd, L"\"%s\" --parent %I64u", exe, (UINT64)(UINT_PTR)host);

        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {};
        if (!CreateProcessW(exe, cmd, nullptr, nullptr, FALSE, 0, nullptr, dir, &si, &pi)) {
            CreateWindowExW(0, L"STATIC", L"Could not start Minecraft.Client.exe",
                WS_CHILD | WS_VISIBLE, 10, 10, 400, 20, host, nullptr, g_inst, nullptr);
            return;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }

    static LRESULT CALLBACK WndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE)
            SetWindowLongPtrW(h, GWLP_USERDATA,
                (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
        HelloView* self = (HelloView*)GetWindowLongPtrW(h, GWLP_USERDATA);
        switch (msg) {
        case WM_CREATE:
            LaunchApp(h);
            return 0;
        case WM_SIZE:
            if (HWND child = ::GetWindow(h, GW_CHILD))
                SetWindowPos(child, nullptr, 0, 0, LOWORD(lp), HIWORD(lp),
                    SWP_NOZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);
            return 0;
        case WM_SETFOCUS:
            if (self && self->m_browser) self->m_browser->OnViewWindowActive(self);
            if (HWND child = ::GetWindow(h, GW_CHILD)) SetFocus(child);
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }

public:
    static void RegisterClassOnce() {
        WNDCLASSW wc = {};
        wc.lpfnWndProc = WndProc;
        wc.hInstance = g_inst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = WNDCLASS_NAME;
        RegisterClassW(&wc);  // fails harmlessly if already registered
    }
    // Creates the same Win32 view window without an IShellView.
    // HelloPanel.dll calls this through HelloFolderCreateViewWindow.
    static HWND CreateStandalone(HWND parent) {
        RegisterClassOnce();
        return CreateWindowExW(0, WNDCLASS_NAME, L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            0, 0, 0, 0, parent, nullptr, g_inst, nullptr);
    }
    HelloView(IShellFolder* folder) : m_folder(folder) { m_folder->AddRef(); InterlockedIncrement(&g_objects); }
    virtual ~HelloView() { DestroyViewWindow(); m_folder->Release(); InterlockedDecrement(&g_objects); }

    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == IID_IUnknown || riid == IID_IOleWindow || riid == IID_IShellView) {
            *ppv = static_cast<IShellView*>(this);
            AddRef();
            return S_OK;
        }
        if (riid == IID_IFolderView) {
            *ppv = static_cast<IFolderView*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    // IFolderView: Explorer uses GetFolder to reach the folder's pane settings
    IFACEMETHODIMP GetFolder(REFIID riid, void** ppv) { return m_folder->QueryInterface(riid, ppv); }
    IFACEMETHODIMP GetCurrentViewMode(UINT* mode) { *mode = FVM_ICON; return S_OK; }
    IFACEMETHODIMP SetCurrentViewMode(UINT) { return E_NOTIMPL; }
    IFACEMETHODIMP Item(int, PITEMID_CHILD* p) { *p = nullptr; return E_NOTIMPL; }
    IFACEMETHODIMP ItemCount(UINT, int* n) { *n = 0; return S_OK; }
    IFACEMETHODIMP Items(UINT, REFIID, void** ppv) { *ppv = nullptr; return E_NOTIMPL; }
    IFACEMETHODIMP GetSelectionMarkedItem(int*) { return E_NOTIMPL; }
    IFACEMETHODIMP GetFocusedItem(int*) { return E_NOTIMPL; }
    IFACEMETHODIMP GetItemPosition(PCUITEMID_CHILD, POINT*) { return E_NOTIMPL; }
    IFACEMETHODIMP GetSpacing(POINT*) { return E_NOTIMPL; }
    IFACEMETHODIMP GetDefaultSpacing(POINT*) { return E_NOTIMPL; }
    IFACEMETHODIMP GetAutoArrange() { return S_FALSE; }
    IFACEMETHODIMP SelectItem(int, DWORD) { return E_NOTIMPL; }
    IFACEMETHODIMP SelectAndPositionItems(UINT, PCUITEMID_CHILD_ARRAY, POINT*, DWORD) { return E_NOTIMPL; }
    IFACEMETHODIMP_(ULONG) AddRef() { return InterlockedIncrement(&m_ref); }
    IFACEMETHODIMP_(ULONG) Release() {
        LONG r = InterlockedDecrement(&m_ref);
        if (!r) delete this;
        return r;
    }

    IFACEMETHODIMP GetWindow(HWND* h) { *h = m_hwnd; return m_hwnd ? S_OK : E_FAIL; }
    IFACEMETHODIMP ContextSensitiveHelp(BOOL) { return E_NOTIMPL; }

    IFACEMETHODIMP CreateViewWindow(IShellView*, LPCFOLDERSETTINGS,
            IShellBrowser* browser, RECT* rc, HWND* out) {
        *out = nullptr;
        HWND parent = nullptr;
        HRESULT hr = browser->GetWindow(&parent);
        if (FAILED(hr)) return hr;

        RegisterClassOnce();

        m_browser = browser;
        m_browser->AddRef();
        m_hwnd = CreateWindowExW(0, WNDCLASS_NAME, L"",
            WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
            rc->left, rc->top, rc->right - rc->left, rc->bottom - rc->top,
            parent, nullptr, g_inst, this);
        if (!m_hwnd) { DestroyViewWindow(); return E_FAIL; }
        *out = m_hwnd;
        return S_OK;
    }
    IFACEMETHODIMP DestroyViewWindow() {
        if (m_hwnd) { DestroyWindow(m_hwnd); m_hwnd = nullptr; }
        if (m_browser) { m_browser->Release(); m_browser = nullptr; }
        return S_OK;
    }

    IFACEMETHODIMP TranslateAccelerator(MSG*) { return S_FALSE; }
    IFACEMETHODIMP EnableModeless(BOOL) { return S_OK; }
    IFACEMETHODIMP UIActivate(UINT) { return S_OK; }
    IFACEMETHODIMP Refresh() { return S_OK; }
    IFACEMETHODIMP GetCurrentInfo(LPFOLDERSETTINGS fs) {
        fs->ViewMode = FVM_ICON;
        fs->fFlags = 0;
        return S_OK;
    }
    IFACEMETHODIMP AddPropertySheetPages(DWORD, LPFNSVADDPROPSHEETPAGE, LPARAM) { return E_NOTIMPL; }
    IFACEMETHODIMP SaveViewState() { return S_OK; }
    IFACEMETHODIMP SelectItem(PCUITEMID_CHILD, SVSIF) { return E_NOTIMPL; }
    IFACEMETHODIMP GetItemObject(UINT, REFIID, void** ppv) { *ppv = nullptr; return E_NOINTERFACE; }
};

// Exported other apps to host Win32 window in this folder view 
extern "C" HWND WINAPI HelloFolderCreateViewWindow(HWND parent) {
    return HelloView::CreateStandalone(parent);
}

// The folder has no items, just hands out the view
class HelloFolder : public IShellFolder, public IPersistFolder2, public IExplorerPaneVisibility {
    LONG m_ref = 1;
    PIDLIST_ABSOLUTE m_pidl = nullptr;
public:
    HelloFolder() { InterlockedIncrement(&g_objects); }
    virtual ~HelloFolder() { CoTaskMemFree(m_pidl); InterlockedDecrement(&g_objects); }

    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == IID_IUnknown || riid == IID_IShellFolder)
            *ppv = static_cast<IShellFolder*>(this);
        else if (riid == IID_IPersist || riid == IID_IPersistFolder || riid == IID_IPersistFolder2)
            *ppv = static_cast<IPersistFolder2*>(this);
        else if (riid == IID_IExplorerPaneVisibility)
            *ppv = static_cast<IExplorerPaneVisibility*>(this);
        else { *ppv = nullptr; return E_NOINTERFACE; }
        AddRef();
        return S_OK;
    }
    IFACEMETHODIMP_(ULONG) AddRef() { return InterlockedIncrement(&m_ref); }
    IFACEMETHODIMP_(ULONG) Release() {
        LONG r = InterlockedDecrement(&m_ref);
        if (!r) delete this;
        return r;
    }

    // Pane visibility comes from this folder's desktop.ini
    IFACEMETHODIMP GetPaneState(REFEXPLORERPANE pane, EXPLORERPANESTATE* state) {
        *state = EPS_DONTCARE;
        WCHAR ini[MAX_PATH], mode[16];
        if (!IniPath(ini)) return S_OK;
        GetPrivateProfileStringW(INI_SECTION, L"Mode", L"Full", mode, 16, ini);
        if (!lstrcmpiW(mode, L"Full")) {
            *state = EPS_DEFAULT_OFF | EPS_FORCE;
        } else if (!lstrcmpiW(mode, L"Custom")) {
            for (const PaneInfo& info : PANES)
                if (pane == *info.id)
                    *state = (GetPrivateProfileIntW(INI_SECTION, info.key, 1, ini)
                        ? EPS_DEFAULT_ON : EPS_DEFAULT_OFF) | EPS_FORCE;
        }
        return S_OK;
    }
    bool IniPath(WCHAR (&out)[MAX_PATH]) {
        if (!m_pidl || !SHGetPathFromIDListW(m_pidl, out)) return false;
        return PathAppendW(out, L"desktop.ini") != FALSE;
    }

    // IPersistFolder2
    IFACEMETHODIMP GetClassID(CLSID* id) { *id = CLSID_Hello; return S_OK; }
    IFACEMETHODIMP Initialize(PCIDLIST_ABSOLUTE pidl) {
        CoTaskMemFree(m_pidl);
        m_pidl = ILCloneFull(pidl);
        return m_pidl ? S_OK : E_OUTOFMEMORY;
    }
    IFACEMETHODIMP GetCurFolder(PIDLIST_ABSOLUTE* out) {
        *out = m_pidl ? ILCloneFull(m_pidl) : nullptr;
        return *out ? S_OK : E_FAIL;
    }

    // IShellFolder
    IFACEMETHODIMP CreateViewObject(HWND, REFIID riid, void** ppv) {
        *ppv = nullptr;
        if (riid != IID_IShellView) return E_NOINTERFACE;
        HelloView* view = new (std::nothrow) HelloView(this);
        if (!view) return E_OUTOFMEMORY;
        HRESULT hr = view->QueryInterface(riid, ppv);
        view->Release();
        return hr;
    }
    IFACEMETHODIMP EnumObjects(HWND, SHCONTF, IEnumIDList** out) { *out = nullptr; return S_FALSE; }
    IFACEMETHODIMP ParseDisplayName(HWND, IBindCtx*, LPWSTR, ULONG*, PIDLIST_RELATIVE* p, ULONG*) {
        *p = nullptr; return E_NOTIMPL;
    }
    IFACEMETHODIMP BindToObject(PCUIDLIST_RELATIVE, IBindCtx*, REFIID, void** ppv) { *ppv = nullptr; return E_NOTIMPL; }
    IFACEMETHODIMP BindToStorage(PCUIDLIST_RELATIVE, IBindCtx*, REFIID, void** ppv) { *ppv = nullptr; return E_NOTIMPL; }
    IFACEMETHODIMP CompareIDs(LPARAM, PCUIDLIST_RELATIVE, PCUIDLIST_RELATIVE) { return E_NOTIMPL; }
    IFACEMETHODIMP GetAttributesOf(UINT, PCUITEMID_CHILD_ARRAY, SFGAOF* attrs) { *attrs = 0; return S_OK; }
    IFACEMETHODIMP GetUIObjectOf(HWND, UINT, PCUITEMID_CHILD_ARRAY, REFIID, UINT*, void** ppv) {
        *ppv = nullptr; return E_NOINTERFACE;
    }
    IFACEMETHODIMP GetDisplayNameOf(PCUITEMID_CHILD, SHGDNF, STRRET*) { return E_NOTIMPL; }
    IFACEMETHODIMP SetNameOf(HWND, PCUITEMID_CHILD, LPCWSTR, SHGDNF, PITEMID_CHILD*) { return E_NOTIMPL; }
};

class Factory : public IClassFactory {
public:
    IFACEMETHODIMP QueryInterface(REFIID riid, void** ppv) {
        if (riid == IID_IUnknown || riid == IID_IClassFactory) {
            *ppv = static_cast<IClassFactory*>(this);
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    IFACEMETHODIMP_(ULONG) AddRef() { return 2; }   // static object
    IFACEMETHODIMP_(ULONG) Release() { return 1; }
    IFACEMETHODIMP CreateInstance(IUnknown* outer, REFIID riid, void** ppv) {
        *ppv = nullptr;
        if (outer) return CLASS_E_NOAGGREGATION;
        HelloFolder* f = new (std::nothrow) HelloFolder();
        if (!f) return E_OUTOFMEMORY;
        HRESULT hr = f->QueryInterface(riid, ppv);
        f->Release();
        return hr;
    }
    IFACEMETHODIMP LockServer(BOOL lock) {
        if (lock) InterlockedIncrement(&g_objects); else InterlockedDecrement(&g_objects);
        return S_OK;
    }
} g_factory;

STDAPI DllGetClassObject(REFCLSID clsid, REFIID riid, LPVOID* ppv) {
    *ppv = nullptr;
    if (clsid != CLSID_Hello) return CLASS_E_CLASSNOTAVAILABLE;
    return g_factory.QueryInterface(riid, ppv);
}
STDAPI DllCanUnloadNow() { return g_objects ? S_FALSE : S_OK; }

static LSTATUS SetValue(PCWSTR key, PCWSTR name, DWORD type, const void* data, DWORD size) {
    return RegSetKeyValueW(HKEY_LOCAL_MACHINE, key, name, type, data, size);
}
static LSTATUS SetString(PCWSTR key, PCWSTR name, PCWSTR value) {
    return SetValue(key, name, REG_SZ, value, (DWORD)((lstrlenW(value) + 1) * sizeof(WCHAR)));
}

// Machine-wide registration: needs admin
STDAPI DllRegisterServer() {
    WCHAR path[MAX_PATH];
    DWORD n = GetModuleFileNameW(g_inst, path, MAX_PATH);
    if (!n || n == MAX_PATH) return E_FAIL;
    DWORD attrs = SFGAO_FOLDER;
    LSTATUS s = SetString(CLSID_KEY, nullptr, L"Hello Folder");
    if (!s) s = SetString(CLSID_KEY L"\\InprocServer32", nullptr, path);
    if (!s) s = SetString(CLSID_KEY L"\\InprocServer32", L"ThreadingModel", L"Apartment");
    if (!s) s = SetValue(CLSID_KEY L"\\ShellFolder", L"Attributes", REG_DWORD, &attrs, sizeof(attrs));
    return HRESULT_FROM_WIN32(s);
}
STDAPI DllUnregisterServer() {
    LSTATUS s = RegDeleteTreeW(HKEY_LOCAL_MACHINE, CLSID_KEY);
    return s == ERROR_FILE_NOT_FOUND ? S_OK : HRESULT_FROM_WIN32(s);
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_inst = inst; DisableThreadLibraryCalls(inst); }
    else if (reason == DLL_PROCESS_DETACH) UnregisterClassW(WNDCLASS_NAME, inst);
    return TRUE;
}
