
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <objbase.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cwctype>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "advapi32.lib")

#ifndef WINHTTP_OPTION_REDIRECT_POLICY
#define WINHTTP_OPTION_REDIRECT_POLICY 88
#endif

#ifndef WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS
#define WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS 2
#endif

// ============================================================
// CONFIGURAZIONE BUILD
// installer_build_config.h è generato dalla pipeline release.
// ============================================================

#include "installer_build_config.h"

static const wchar_t* ENGINE_URL = DAVIDESCRIPT_ENGINE_URL;
static const wchar_t* ICON_URL =
    L"https://raw.githubusercontent.com/tabletdavsam-star/DavideScript/V3.0.0/davidescript.ico";
static const char* EXPECTED_SHA256 = DAVIDESCRIPT_EXPECTED_SHA256;

// ============================================================
// ID CONTROLLI
// ============================================================

enum {
    ID_BACK = 100,
    ID_NEXT,
    ID_CANCEL,
    ID_BROWSE,
    ID_ASSOCIATION,
    ID_SHORTCUT,
    ID_PROGRESS,
    ID_FOLDER,
    ID_PATH
};

// ============================================================
// STATO
// ============================================================

static HWND g_window = nullptr;
static HWND g_title = nullptr;
static HWND g_description = nullptr;
static HWND g_back = nullptr;
static HWND g_next = nullptr;
static HWND g_cancel = nullptr;

static HWND g_folderLabel = nullptr;
static HWND g_folderInput = nullptr;
static HWND g_browse = nullptr;

static HWND g_association = nullptr;
static HWND g_shortcut = nullptr;
static HWND g_path = nullptr;

static HWND g_summary = nullptr;
static HWND g_progress = nullptr;
static HWND g_status = nullptr;

static int g_page = 0;
static bool g_installing = false;
static bool g_cancelRequested = false;

static std::wstring g_installDir;
static std::wstring g_error;

static bool g_doAssociation = true;
static bool g_doShortcut = true;
static bool g_doPath = true;

// ============================================================
// UTILITÀ
// ============================================================

static std::wstring Join(
    const std::wstring& a,
    const std::wstring& b
) {
    return a + L"\\" + b;
}

static void ShowError(const std::wstring& message) {
    MessageBoxW(
        g_window,
        message.c_str(),
        L"DavideScript Setup",
        MB_ICONERROR | MB_OK
    );
}

static bool EnsureDir(const std::wstring& path) {
    int result = SHCreateDirectoryExW(
        nullptr,
        path.c_str(),
        nullptr
    );

    return result == ERROR_SUCCESS ||
           result == ERROR_ALREADY_EXISTS ||
           result == ERROR_FILE_EXISTS;
}

static void PumpMessages() {
    MSG msg;

    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            g_cancelRequested = true;
            continue;
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

static void UpdateProgress(int value) {
    SendMessageW(
        g_progress,
        PBM_SETPOS,
        (WPARAM)value,
        0
    );

    PumpMessages();
}

static bool IsCancelled() {
    PumpMessages();
    return g_cancelRequested;
}

// ============================================================
// SHA-256
// ============================================================

static std::string Sha256(const std::wstring& file) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;

    DWORD objectSize = 0;
    DWORD hashSize = 0;
    DWORD cb = 0;

    if (BCryptOpenAlgorithmProvider(
        &alg,
        BCRYPT_SHA256_ALGORITHM,
        nullptr,
        0
    ) < 0) {
        return {};
    }

    if (BCryptGetProperty(
        alg,
        BCRYPT_OBJECT_LENGTH,
        (PUCHAR)&objectSize,
        sizeof(objectSize),
        &cb,
        0
    ) < 0) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return {};
    }

    if (BCryptGetProperty(
        alg,
        BCRYPT_HASH_LENGTH,
        (PUCHAR)&hashSize,
        sizeof(hashSize),
        &cb,
        0
    ) < 0) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return {};
    }

    std::vector<UCHAR> object(objectSize);
    std::vector<UCHAR> digest(hashSize);
    std::vector<UCHAR> buffer(65536);

    if (BCryptCreateHash(
        alg,
        &hash,
        object.data(),
        objectSize,
        nullptr,
        0,
        0
    ) < 0) {
        BCryptCloseAlgorithmProvider(alg, 0);
        return {};
    }

    std::ifstream in(file, std::ios::binary);
    bool ok = (bool)in;

    while (ok && in) {
        in.read(
            (char*)buffer.data(),
            (std::streamsize)buffer.size()
        );

        std::streamsize n = in.gcount();

        if (n > 0) {
            if (BCryptHashData(
                hash,
                buffer.data(),
                (ULONG)n,
                0
            ) < 0) {
                ok = false;
            }
        }
    }

    if (ok && BCryptFinishHash(
        hash,
        digest.data(),
        hashSize,
        0
    ) < 0) {
        ok = false;
    }

    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);

    if (!ok) return {};

    std::ostringstream result;
    result << std::hex << std::setfill('0');

    for (UCHAR c : digest) {
        result << std::setw(2) << (unsigned)c;
    }

    return result.str();
}

// ============================================================
// DOWNLOAD HTTPS CON REDIRECT
// ============================================================

static bool DownloadHttps(
    const wchar_t* url,
    const std::wstring& destination,
    int progressStart,
    int progressEnd
) {
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);

    parts.dwSchemeLength = (DWORD)-1;
    parts.dwHostNameLength = (DWORD)-1;
    parts.dwUrlPathLength = (DWORD)-1;
    parts.dwExtraInfoLength = (DWORD)-1;

    if (!WinHttpCrackUrl(url, 0, 0, &parts)) {
        g_error = L"URL non valida.";
        return false;
    }

    if (parts.nScheme != INTERNET_SCHEME_HTTPS) {
        g_error = L"È consentito soltanto HTTPS.";
        return false;
    }

    std::wstring host(
        parts.lpszHostName,
        parts.dwHostNameLength
    );

    std::wstring path(
        parts.lpszUrlPath,
        parts.dwUrlPathLength
    );

    if (parts.dwExtraInfoLength) {
        path.append(
            parts.lpszExtraInfo,
            parts.dwExtraInfoLength
        );
    }

    HINTERNET session = WinHttpOpen(
        L"DavideScript-Setup/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!session) {
        g_error = L"Impossibile inizializzare la connessione.";
        return false;
    }

    WinHttpSetTimeouts(
        session,
        15000,
        15000,
        30000,
        30000
    );

    HINTERNET connection = WinHttpConnect(
        session,
        host.c_str(),
        parts.nPort,
        0
    );

    HINTERNET request = nullptr;

    if (connection) {
        request = WinHttpOpenRequest(
            connection,
            L"GET",
            path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        );
    }

    bool ok = false;

    if (request) {
        DWORD redirectPolicy =
            WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;

        WinHttpSetOption(
            request,
            WINHTTP_OPTION_REDIRECT_POLICY,
            &redirectPolicy,
            sizeof(redirectPolicy)
        );

        if (WinHttpSendRequest(
            request,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0
        ) && WinHttpReceiveResponse(request, nullptr)) {

            DWORD status = 0;
            DWORD size = sizeof(status);

            if (WinHttpQueryHeaders(
                request,
                WINHTTP_QUERY_STATUS_CODE |
                WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX,
                &status,
                &size,
                WINHTTP_NO_HEADER_INDEX
            ) && status == 200) {

                DWORD totalSize = 0;
                DWORD totalSizeLength = sizeof(totalSize);

                WinHttpQueryHeaders(
                    request,
                    WINHTTP_QUERY_CONTENT_LENGTH |
                    WINHTTP_QUERY_FLAG_NUMBER,
                    WINHTTP_HEADER_NAME_BY_INDEX,
                    &totalSize,
                    &totalSizeLength,
                    WINHTTP_NO_HEADER_INDEX
                );

                std::ofstream out(
                    destination,
                    std::ios::binary | std::ios::trunc
                );

                if (out) {
                    DWORD downloaded = 0;
                    ok = true;

                    while (true) {
                        if (IsCancelled()) {
                            ok = false;
                            g_error = L"Installazione annullata.";
                            break;
                        }

                        DWORD available = 0;

                        if (!WinHttpQueryDataAvailable(
                            request,
                            &available
                        )) {
                            ok = false;
                            g_error = L"Errore durante il download.";
                            break;
                        }

                        if (available == 0) break;

                        std::vector<char> buffer(available);
                        DWORD read = 0;

                        if (!WinHttpReadData(
                            request,
                            buffer.data(),
                            available,
                            &read
                        )) {
                            ok = false;
                            g_error = L"Errore durante la lettura del download.";
                            break;
                        }

                        if (read == 0) break;

                        out.write(buffer.data(), read);

                        if (!out) {
                            ok = false;
                            g_error = L"Errore durante il salvataggio del file.";
                            break;
                        }

                        downloaded += read;

                        if (totalSize > 0) {
                            int percent = (int)(
                                (double)downloaded /
                                totalSize * 100.0
                            );

                            int range =
                                progressEnd - progressStart;

                            UpdateProgress(
                                progressStart +
                                (range * percent / 100)
                            );
                        }
                    }

                    out.close();

                    if (!out) {
                        ok = false;
                    }
                }
            }
            else {
                g_error =
                    L"Il server ha restituito una risposta HTTP non valida.";
            }
        }
        else {
            g_error = L"Connessione o download non riuscito.";
        }
    }
    else {
        g_error = L"Impossibile aprire la richiesta HTTPS.";
    }

    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);

    WinHttpCloseHandle(session);

    return ok;
}

// ============================================================
// REGISTRO WINDOWS
// ============================================================

static bool SetRegString(
    HKEY root,
    const std::wstring& key,
    const wchar_t* name,
    const std::wstring& value
) {
    HKEY h = nullptr;

    if (RegCreateKeyExW(
        root,
        key.c_str(),
        0,
        nullptr,
        0,
        KEY_SET_VALUE,
        nullptr,
        &h,
        nullptr
    ) != ERROR_SUCCESS) {
        return false;
    }

    LONG result = RegSetValueExW(
        h,
        name,
        0,
        REG_SZ,
        (const BYTE*)value.c_str(),
        (DWORD)((value.size() + 1) * sizeof(wchar_t))
    );

    RegCloseKey(h);

    return result == ERROR_SUCCESS;
}

// ============================================================
// PATH UTENTE
// ============================================================

static bool AddInstallDirToUserPath(const std::wstring& directory) {
    HKEY key = nullptr;
    LONG opened = RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0,
        KEY_QUERY_VALUE | KEY_SET_VALUE, &key);
    if (opened == ERROR_FILE_NOT_FOUND) {
        if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Environment", 0, nullptr, 0,
            KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
            return false;
    } else if (opened != ERROR_SUCCESS) return false;

    DWORD type = REG_SZ, bytes = 0;
    LONG query = RegQueryValueExW(key, L"Path", nullptr, &type, nullptr, &bytes);
    std::wstring current;
    if (query == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && bytes) {
        std::vector<wchar_t> buffer(bytes / sizeof(wchar_t) + 1, L'\\0');
        if (RegQueryValueExW(key, L"Path", nullptr, &type,
            reinterpret_cast<BYTE*>(buffer.data()), &bytes) == ERROR_SUCCESS)
            current.assign(buffer.data());
    } else if (query != ERROR_SUCCESS && query != ERROR_FILE_NOT_FOUND) {
        RegCloseKey(key); return false;
    }

    auto normalize = [](std::wstring value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](wchar_t ch) { return (wchar_t)towlower(ch); });
        while (!value.empty() && (value.front() == L' ' || value.front() == L'\\"'))
            value.erase(value.begin());
        while (!value.empty() && (value.back() == L' ' || value.back() == L'\\"'))
            value.pop_back();
        return value;
    };

    const std::wstring wanted = normalize(directory);
    std::wstringstream entries(current);
    std::wstring entry;
    bool exists = false;
    while (std::getline(entries, entry, L';')) {
        if (normalize(entry) == wanted) { exists = true; break; }
    }
    if (!exists) {
        if (!current.empty() && current.back() != L';') current += L';';
        current += directory;
    }

    LONG saved = RegSetValueExW(key, L"Path", 0,
        type == REG_EXPAND_SZ ? REG_EXPAND_SZ : REG_SZ,
        reinterpret_cast<const BYTE*>(current.c_str()),
        (DWORD)((current.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(key);
    if (saved != ERROR_SUCCESS) return false;

    DWORD_PTR ignored = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
        (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 5000, &ignored);
    return true;
}

// ============================================================
// COLLEGAMENTO WINDOWS
// ============================================================

static bool CreateShortcut(
    const std::wstring& link,
    const std::wstring& target,
    const std::wstring& icon
) {
    IShellLinkW* shellLink = nullptr;

    HRESULT hr = CoCreateInstance(
        CLSID_ShellLink,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_IShellLinkW,
        (void**)&shellLink
    );

    if (FAILED(hr)) return false;

    shellLink->SetPath(target.c_str());

    size_t pos = target.find_last_of(L"\\/");

    if (pos != std::wstring::npos) {
        shellLink->SetWorkingDirectory(
            target.substr(0, pos).c_str()
        );
    }

    shellLink->SetIconLocation(icon.c_str(), 0);

    IPersistFile* persist = nullptr;

    hr = shellLink->QueryInterface(
        IID_IPersistFile,
        (void**)&persist
    );

    if (SUCCEEDED(hr)) {
        hr = persist->Save(link.c_str(), TRUE);
        persist->Release();
    }

    shellLink->Release();

    return SUCCEEDED(hr);
}

// ============================================================
// INTERFACCIA
// ============================================================

static HWND CreateControl(
    const wchar_t* type,
    const wchar_t* text,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
) {
    return CreateWindowExW(
        0,
        type,
        text,
        WS_CHILD | style,
        x,
        y,
        width,
        height,
        g_window,
        (HMENU)(INT_PTR)id,
        GetModuleHandleW(nullptr),
        nullptr
    );
}

static void SetControlFont(HWND control) {
    SendMessageW(
        control,
        WM_SETFONT,
        (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
        TRUE
    );
}

static void ShowControl(HWND control, bool visible) {
    if (control) {
        ShowWindow(
            control,
            visible ? SW_SHOW : SW_HIDE
        );
    }
}

static void UpdatePage() {
    ShowControl(g_folderLabel, g_page == 1);
    ShowControl(g_folderInput, g_page == 1);
    ShowControl(g_browse, g_page == 1);

    ShowControl(g_association, g_page == 2);
    ShowControl(g_shortcut, g_page == 2);
    ShowControl(g_path, g_page == 2);

    ShowControl(g_summary, g_page == 3);

    ShowControl(g_progress, g_page == 4);
    ShowControl(g_status, g_page == 4);

    ShowControl(g_back, g_page > 0 && g_page < 4);
    ShowControl(g_next, g_page < 5);
    ShowControl(g_cancel, g_page < 5);

    if (g_page == 0) {
        SetWindowTextW(
            g_title,
            L"Benvenuto in DavideScript Setup"
        );

        SetWindowTextW(
            g_description,
            L"Questa procedura installerà DavideScript 3.0.0 sul computer.\n\n"
            L"Fare clic su Avanti per continuare."
        );

        SetWindowTextW(g_next, L"Avanti >");
    }

    else if (g_page == 1) {
        SetWindowTextW(
            g_title,
            L"Cartella di destinazione"
        );

        SetWindowTextW(
            g_description,
            L"Scegli la cartella nella quale installare DavideScript."
        );

        SetWindowTextW(g_next, L"Avanti >");
    }

    else if (g_page == 2) {
        SetWindowTextW(
            g_title,
            L"Componenti"
        );

        SetWindowTextW(
            g_description,
            L"Seleziona le funzionalità da configurare."
        );

        SetWindowTextW(g_next, L"Avanti >");
    }

    else if (g_page == 3) {
        SetWindowTextW(
            g_title,
            L"Pronto per l'installazione"
        );

        SetWindowTextW(
            g_description,
            L"Controlla le impostazioni prima di procedere."
        );

        std::wstring summary =
            L"Versione: DavideScript 3.0.0\n\n"
            L"Cartella:\n" + g_installDir +
            L"\n\nAssociazione .ScriptD: " +
            (g_doAssociation ? L"Sì" : L"No") +
            L"\nCollegamento nel menu Start: " +
            (g_doShortcut ? L"Sì" : L"No") +
            L"\\nAggiunta al PATH utente: " +
            (g_doPath ? L"Sì" : L"No");

        SetWindowTextW(
            g_summary,
            summary.c_str()
        );

        SetWindowTextW(g_next, L"Installa");
    }

    else if (g_page == 4) {
        SetWindowTextW(
            g_title,
            L"Installazione in corso"
        );

        SetWindowTextW(
            g_description,
            L"Attendere mentre DavideScript viene installato."
        );

        SetWindowTextW(g_next, L"Attendere...");
        EnableWindow(g_next, FALSE);
        EnableWindow(g_back, FALSE);
    }

    else if (g_page == 5) {
        SetWindowTextW(
            g_title,
            L"Installazione completata"
        );

        SetWindowTextW(
            g_description,
            L"DavideScript 3.0.0 è stato installato correttamente.\n\n"
            L"Fare clic su Fine per chiudere il programma."
        );

        ShowControl(g_next, TRUE);
        ShowControl(g_cancel, FALSE);

        SetWindowTextW(g_next, L"Fine");
        EnableWindow(g_next, TRUE);
    }

    if (g_page != 4) {
        EnableWindow(g_next, TRUE);
    }

    EnableWindow(
        g_back,
        g_page > 0 && g_page < 4
    );
}

// ============================================================
// SELEZIONE CARTELLA
// ============================================================

static void BrowseFolder() {
    BROWSEINFOW info{};
    info.hwndOwner = g_window;
    info.lpszTitle =
        L"Seleziona la cartella di installazione";
    info.ulFlags =
        BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&info);

    if (!pidl) return;

    wchar_t path[MAX_PATH];

    if (SHGetPathFromIDListW(pidl, path)) {
        SetWindowTextW(g_folderInput, path);
    }

    CoTaskMemFree(pidl);
}

// ============================================================
// INSTALLAZIONE
// ============================================================

static bool PerformInstallation() {
    wchar_t tempPath[MAX_PATH];
    wchar_t tempFile[MAX_PATH];

    if (!GetTempPathW(MAX_PATH, tempPath) ||
        !GetTempFileNameW(
            tempPath,
            L"DSI",
            0,
            tempFile
        )) {
        g_error = L"Impossibile creare il file temporaneo.";
        return false;
    }

    std::wstring engineTemp = tempFile;
    std::wstring iconTemp = engineTemp + L".ico";

    std::wstring enginePath =
        Join(g_installDir, L"DavideScript.exe");

    std::wstring iconPath =
        Join(g_installDir, L"davidescript.ico");

    auto cleanup = [&]() {
        DeleteFileW(engineTemp.c_str());
        DeleteFileW(iconTemp.c_str());
    };

    SetWindowTextW(
        g_status,
        L"Download del motore DavideScript..."
    );

    UpdateProgress(0);

    if (!DownloadHttps(
        ENGINE_URL,
        engineTemp,
        0,
        75
    )) {
        cleanup();
        return false;
    }

    if (IsCancelled()) {
        cleanup();
        return false;
    }

    SetWindowTextW(
        g_status,
        L"Verifica dell'integrità SHA-256..."
    );

    UpdateProgress(78);

    std::string actual = Sha256(engineTemp);

    if (!EXPECTED_SHA256[0] || actual.empty() ||
        actual != EXPECTED_SHA256) {
        g_error =
            L"Verifica SHA-256 non superata.\n\n"
            L"Il motore scaricato non corrisponde "
            L"al file previsto. Installazione annullata.";

        cleanup();
        return false;
    }

    if (g_doAssociation) {
        SetWindowTextW(
            g_status,
            L"Download dell'icona..."
        );

        if (!DownloadHttps(
            ICON_URL,
            iconTemp,
            78,
            85
        )) {
            cleanup();
            return false;
        }
    }

    if (IsCancelled()) {
        cleanup();
        return false;
    }

    SetWindowTextW(
        g_status,
        L"Preparazione della cartella..."
    );

    if (!EnsureDir(g_installDir)) {
        g_error =
            L"Impossibile creare la cartella di installazione.";

        cleanup();
        return false;
    }

    UpdateProgress(88);

    SetWindowTextW(
        g_status,
        L"Installazione del motore..."
    );

    if (!CopyFileW(
        engineTemp.c_str(),
        enginePath.c_str(),
        FALSE
    )) {
        g_error =
            L"Impossibile copiare il motore nella cartella scelta.";

        cleanup();
        return false;
    }

    if (g_doAssociation) {
        if (!CopyFileW(
            iconTemp.c_str(),
            iconPath.c_str(),
            FALSE
        )) {
            g_error =
                L"Impossibile installare l'icona.";

            cleanup();
            return false;
        }
    }

    cleanup();

    UpdateProgress(92);

    // Associazione .ScriptD
    if (g_doAssociation) {
        SetWindowTextW(
            g_status,
            L"Configurazione dei file .ScriptD..."
        );

        const std::wstring progId =
            L"DavideScript.Source";

        bool registryOk =
            SetRegString(
                HKEY_CURRENT_USER,
                L"Software\\Classes\\.ScriptD",
                nullptr,
                progId
            ) &&
            SetRegString(
                HKEY_CURRENT_USER,
                L"Software\\Classes\\" + progId,
                nullptr,
                L"File sorgente DavideScript"
            ) &&
            SetRegString(
                HKEY_CURRENT_USER,
                L"Software\\Classes\\" + progId +
                L"\\DefaultIcon",
                nullptr,
                L"\"" + iconPath + L"\",0"
            ) &&
            SetRegString(
                HKEY_CURRENT_USER,
                L"Software\\Classes\\" + progId +
                L"\\shell\\open\\command",
                nullptr,
                L"\"" + enginePath + L"\" \"%1\""
            );

        if (!registryOk) {
            g_error =
                L"Impossibile configurare l'associazione .ScriptD.";

            return false;
        }
    }

    UpdateProgress(94);

    if (g_doPath) {
        SetWindowTextW(g_status, L"Aggiornamento del PATH utente...");
        if (!AddInstallDirToUserPath(g_installDir)) {
            g_error = L"Impossibile aggiornare il PATH utente.";
            return false;
        }
    }

    UpdateProgress(94);

    if (g_doPath) {
        SetWindowTextW(g_status, L"Aggiornamento del PATH utente...");
        if (!AddInstallDirToUserPath(g_installDir)) {
            g_error = L"Impossibile aggiornare il PATH utente.";
            return false;
        }
    }

    UpdateProgress(96);

    // Collegamento menu Start
    if (g_doShortcut) {
        SetWindowTextW(
            g_status,
            L"Creazione del collegamento..."
        );

        PWSTR startMenu = nullptr;

        if (SUCCEEDED(SHGetKnownFolderPath(
            FOLDERID_Programs,
            KF_FLAG_CREATE,
            nullptr,
            &startMenu
        ))) {
            std::wstring folder =
                Join(startMenu, L"DavideScript");

            if (EnsureDir(folder)) {
                HRESULT comResult = CoInitializeEx(
                    nullptr,
                    COINIT_APARTMENTTHREADED
                );

                bool initialized =
                    SUCCEEDED(comResult);

                bool shortcutOk = CreateShortcut(
                    Join(folder, L"DavideScript.lnk"),
                    enginePath,
                    g_doAssociation
                        ? iconPath
                        : enginePath
                );

                if (initialized) {
                    CoUninitialize();
                }

                CoTaskMemFree(startMenu);

                if (!shortcutOk) {
                    g_error =
                        L"Non è stato possibile creare "
                        L"il collegamento nel menu Start.";

                    return false;
                }
            }
            else {
                CoTaskMemFree(startMenu);

                g_error =
                    L"Impossibile creare la cartella nel menu Start.";

                return false;
            }
        }
        else {
            g_error =
                L"Impossibile individuare il menu Start.";

            return false;
        }
    }

    SHChangeNotify(
        SHCNE_ASSOCCHANGED,
        SHCNF_IDLIST,
        nullptr,
        nullptr
    );

    UpdateProgress(100);

    return true;
}

// ============================================================
// NAVIGAZIONE
// ============================================================

static void StartInstallation() {
    wchar_t folder[MAX_PATH];

    GetWindowTextW(
        g_folderInput,
        folder,
        MAX_PATH
    );

    g_installDir = folder;

    g_doAssociation =
        SendMessageW(
            g_association,
            BM_GETCHECK,
            0,
            0
        ) == BST_CHECKED;

    g_doShortcut =
        SendMessageW(
            g_shortcut,
            BM_GETCHECK,
            0,
            0
        ) == BST_CHECKED;

    g_doPath =
        SendMessageW(g_path, BM_GETCHECK, 0, 0) == BST_CHECKED;

    g_error.clear();
    g_cancelRequested = false;

    g_page = 4;
    g_installing = true;

    UpdatePage();

    SetWindowTextW(
        g_status,
        L"Preparazione dell'installazione..."
    );

    bool success = PerformInstallation();

    g_installing = false;

    if (!success) {
        if (g_error.empty()) {
            g_error = L"Installazione non riuscita.";
        }

        ShowError(g_error);

        if (g_cancelRequested) {
            DestroyWindow(g_window);
            return;
        }

        g_page = 3;
        UpdatePage();
        return;
    }

    g_page = 5;
    UpdatePage();
}

static void NextPage() {
    if (g_page == 0) {
        g_page = 1;
    }
    else if (g_page == 1) {
        wchar_t folder[MAX_PATH];

        GetWindowTextW(
            g_folderInput,
            folder,
            MAX_PATH
        );

        if (wcslen(folder) == 0) {
            ShowError(
                L"Seleziona una cartella di installazione."
            );
            return;
        }

        g_installDir = folder;
        g_page = 2;
    }
    else if (g_page == 2) {
        g_doAssociation =
            SendMessageW(
                g_association,
                BM_GETCHECK,
                0,
                0
            ) == BST_CHECKED;

        g_doShortcut =
            SendMessageW(
                g_shortcut,
                BM_GETCHECK,
                0,
                0
            ) == BST_CHECKED;

        g_page = 3;
    }
    else if (g_page == 3) {
        StartInstallation();
        return;
    }
    else if (g_page == 5) {
        DestroyWindow(g_window);
        return;
    }

    UpdatePage();
}

static void PreviousPage() {
    if (g_page > 0 && g_page < 4) {
        g_page--;
        UpdatePage();
    }
}

// ============================================================
// EVENTI FINESTRA
// ============================================================

static LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_NEXT:
            NextPage();
            return 0;

        case ID_BACK:
            PreviousPage();
            return 0;

        case ID_CANCEL:
            if (g_installing) {
                if (MessageBoxW(
                    hwnd,
                    L"Vuoi annullare l'installazione?",
                    L"DavideScript Setup",
                    MB_YESNO | MB_ICONQUESTION
                ) == IDYES) {
                    g_cancelRequested = true;
                }
            }
            else {
                if (MessageBoxW(
                    hwnd,
                    L"Vuoi uscire dall'installazione?",
                    L"DavideScript Setup",
                    MB_YESNO | MB_ICONQUESTION
                ) == IDYES) {
                    DestroyWindow(hwnd);
                }
            }
            return 0;

        case ID_BROWSE:
            BrowseFolder();
            return 0;
        }
        break;

    case WM_CLOSE:
        if (g_installing) {
            g_cancelRequested = true;
            return 0;
        }

        if (MessageBoxW(
            hwnd,
            L"Vuoi uscire dall'installazione?",
            L"DavideScript Setup",
            MB_YESNO | MB_ICONQUESTION
        ) == IDYES) {
            DestroyWindow(hwnd);
        }

        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}

// ============================================================
// CREAZIONE INTERFACCIA
// ============================================================

static bool CreateWizard(HINSTANCE instance) {
    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_PROGRESS_CLASS;

    InitCommonControlsEx(&controls);

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"DavideScriptWizard";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassW(&wc)) {
        return false;
    }

    g_window = CreateWindowExW(
        WS_EX_DLGMODALFRAME,
        wc.lpszClassName,
        L"DavideScript Setup",
        WS_OVERLAPPED |
        WS_CAPTION |
        WS_SYSMENU |
        WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        650,
        440,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!g_window) return false;

    // Intestazione
    HWND header = CreateControl(
        L"STATIC",
        L"DavideScript 3.0.0",
        SS_LEFT,
        20, 15, 590, 30, 0
    );

    SetControlFont(header);

    g_title = CreateControl(
        L"STATIC",
        L"",
        SS_LEFT,
        20, 65, 590, 28, 0
    );

    g_description = CreateControl(
        L"STATIC",
        L"",
        SS_LEFT,
        20, 105, 590, 65, 0
    );

    // Cartella
    g_folderLabel = CreateControl(
        L"STATIC",
        L"Cartella di installazione:",
        SS_LEFT,
        25, 200, 550, 22, 0
    );

    g_folderInput = CreateControl(
        L"EDIT",
        L"",
        WS_BORDER | ES_AUTOHSCROLL,
        25, 228, 440, 26, ID_FOLDER
    );

    g_browse = CreateControl(
        L"BUTTON",
        L"Sfoglia...",
        BS_PUSHBUTTON,
        475, 228, 100, 26, ID_BROWSE
    );

    // Componenti
    g_association = CreateControl(
        L"BUTTON",
        L"Associa i file .ScriptD a DavideScript",
        BS_AUTOCHECKBOX,
        25, 205, 550, 25, ID_ASSOCIATION
    );

    g_shortcut = CreateControl(
        L"BUTTON",
        L"Crea collegamento nel menu Start",
        BS_AUTOCHECKBOX,
        25, 240, 550, 25, ID_SHORTCUT
    );

    SendMessageW(
        g_association,
        BM_SETCHECK,
        BST_CHECKED,
        0
    );

    SendMessageW(
        g_shortcut,
        BM_SETCHECK,
        BST_CHECKED,
        0
    );

    g_path = CreateControl(
        L"BUTTON",
        L"Aggiungi DavideScript al PATH utente",
        BS_AUTOCHECKBOX,
        25, 275, 550, 25, ID_PATH
    );
    SendMessageW(g_path, BM_SETCHECK, BST_CHECKED, 0);

    // Riepilogo
    g_summary = CreateControl(
        L"STATIC",
        L"",
        SS_LEFT,
        25, 190, 560, 145, 0
    );

    // Avanzamento
    g_status = CreateControl(
        L"STATIC",
        L"",
        SS_LEFT,
        25, 220, 550, 25, 0
    );

    g_progress = CreateControl(
        PROGRESS_CLASSW,
        L"",
        PBS_SMOOTH,
        25, 255, 550, 22, ID_PROGRESS
    );

    SendMessageW(
        g_progress,
        PBM_SETRANGE,
        0,
        MAKELPARAM(0, 100)
    );

    // Pulsanti
    g_back = CreateControl(
        L"BUTTON",
        L"< Indietro",
        BS_PUSHBUTTON,
        300, 350, 95, 30, ID_BACK
    );

    g_next = CreateControl(
        L"BUTTON",
        L"Avanti >",
        BS_DEFPUSHBUTTON,
        405, 350, 95, 30, ID_NEXT
    );

    g_cancel = CreateControl(
        L"BUTTON",
        L"Annulla",
        BS_PUSHBUTTON,
        510, 350, 95, 30, ID_CANCEL
    );

    // Font Windows standard
    HWND controlsToFont[] = {
        g_title,
        g_description,
        g_folderLabel,
        g_folderInput,
        g_browse,
        g_association,
        g_shortcut,
        g_path,
        g_summary,
        g_status,
        g_back,
        g_next,
        g_cancel
    };

    for (HWND control : controlsToFont) {
        SetControlFont(control);
    }

    // Font intestazione
    HFONT titleFont = CreateFontW(
        22, 0, 0, 0,
        FW_BOLD,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI"
    );

    SendMessageW(
        header,
        WM_SETFONT,
        (WPARAM)titleFont,
        TRUE
    );

    HFONT headingFont = CreateFontW(
        18, 0, 0, 0,
        FW_BOLD,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS,
        L"Segoe UI"
    );

    SendMessageW(
        g_title,
        WM_SETFONT,
        (WPARAM)headingFont,
        TRUE
    );

    // Percorso predefinito
    PWSTR localAppData = nullptr;

    if (SUCCEEDED(SHGetKnownFolderPath(
        FOLDERID_LocalAppData,
        0,
        nullptr,
        &localAppData
    ))) {
        std::wstring defaultPath =
            Join(localAppData, L"Programs\\DavideScript");

        SetWindowTextW(
            g_folderInput,
            defaultPath.c_str()
        );

        CoTaskMemFree(localAppData);
    }

    UpdatePage();

    return true;
}

// ============================================================
// MAIN
// ============================================================

int WINAPI wWinMain(
    HINSTANCE instance,
    HINSTANCE,
    PWSTR,
    int
) {
    HRESULT comResult = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED
    );

    bool comInitialized = SUCCEEDED(comResult);

    if (!CreateWizard(instance)) {
        MessageBoxW(
            nullptr,
            L"Impossibile avviare DavideScript Setup.",
            L"Errore",
            MB_ICONERROR | MB_OK
        );

        if (comInitialized) {
            CoUninitialize();
        }

        return 1;
    }

    ShowWindow(g_window, SW_SHOW);
    UpdateWindow(g_window);

    MSG msg{};

    while (GetMessageW(
        &msg,
        nullptr,
        0,
        0
    ) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (comInitialized) {
        CoUninitialize();
    }

    return (int)msg.wParam;
}
