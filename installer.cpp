#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <objbase.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shlwapi.lib")

static const wchar_t* ENGINE_URL =
    L"https://github.com/tabletdavsam-star/DavideScript/releases/download/v1.0.0-dev1/DavideScript.exe";
static const wchar_t* ICON_URL =
    L"https://raw.githubusercontent.com/tabletdavsam-star/DavideScript/main/davidescript.ico";
static const char* EXPECTED_SHA256 =
    "52ae6441cfb2111f97bbb5dbec071d95561aade6d8409b6431ed272b231fdb56";

static void Fail(const std::wstring& message) {
    MessageBoxW(nullptr, message.c_str(), L"Installazione DavideScript", MB_ICONERROR | MB_OK);
}
static std::wstring Join(const std::wstring& a, const std::wstring& b) {
    return a + L"\\" + b;
}
static bool EnsureDir(const std::wstring& path) {
    if (CreateDirectoryW(path.c_str(), nullptr)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS;
}
static bool DownloadHttps(const wchar_t* url, const std::wstring& destination) {
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = (DWORD)-1;
    parts.dwHostNameLength = (DWORD)-1;
    parts.dwUrlPathLength = (DWORD)-1;
    parts.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url, 0, 0, &parts) || parts.nScheme != INTERNET_SCHEME_HTTPS)
        return false;

    std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength) path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);

    HINTERNET session = WinHttpOpen(L"DavideScript-Setup/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    HINTERNET connection = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
    HINTERNET request = connection ? WinHttpOpenRequest(connection, L"GET", path.c_str(),
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH) : nullptr;
    bool ok = false;
    if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(request, nullptr)) {
        DWORD status = 0, size = sizeof(status);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX) &&
            status == 200) {
            std::ofstream out(destination, std::ios::binary);
            if (out) {
                DWORD available = 0;
                ok = true;
                do {
                    available = 0;
                    if (!WinHttpQueryDataAvailable(request, &available)) { ok = false; break; }
                    if (!available) break;
                    std::vector<char> buffer(available);
                    DWORD read = 0;
                    if (!WinHttpReadData(request, buffer.data(), available, &read)) { ok = false; break; }
                    out.write(buffer.data(), read);
                    if (!out) { ok = false; break; }
                } while (available > 0);
                out.close();
                if (!out) ok = false;
            }
        }
    }
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    return ok;
}
static std::string Sha256(const std::wstring& file) {
    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    DWORD objectSize = 0, cb = 0, hashSize = 0;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return {};
    BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectSize, sizeof(objectSize), &cb, 0);
    BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, (PUCHAR)&hashSize, sizeof(hashSize), &cb, 0);
    std::vector<UCHAR> object(objectSize), digest(hashSize), buffer(1024 * 64);
    if (BCryptCreateHash(alg, &hash, object.data(), objectSize, nullptr, 0, 0) < 0) {
        BCryptCloseAlgorithmProvider(alg, 0); return {};
    }
    std::ifstream in(file, std::ios::binary);
    bool ok = (bool)in;
    while (ok && in) {
        in.read((char*)buffer.data(), (std::streamsize)buffer.size());
        std::streamsize n = in.gcount();
        if (n > 0 && BCryptHashData(hash, buffer.data(), (ULONG)n, 0) < 0) ok = false;
    }
    if (ok && BCryptFinishHash(hash, digest.data(), hashSize, 0) < 0) ok = false;
    BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (!ok) return {};
    std::ostringstream result;
    result << std::hex << std::setfill('0');
    for (UCHAR c : digest) result << std::setw(2) << (unsigned)c;
    return result.str();
}
static bool SetRegString(HKEY root, const std::wstring& key, const wchar_t* name,
                         const std::wstring& value) {
    HKEY h = nullptr;
    if (RegCreateKeyExW(root, key.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &h, nullptr) != ERROR_SUCCESS)
        return false;
    LONG rc = RegSetValueExW(h, name, 0, REG_SZ, (const BYTE*)value.c_str(),
        (DWORD)((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return rc == ERROR_SUCCESS;
}
static bool CreateShortcut(const std::wstring& link, const std::wstring& target,
                           const std::wstring& icon) {
    IShellLinkW* shellLink = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IShellLinkW, (void**)&shellLink);
    if (FAILED(hr)) return false;
    shellLink->SetPath(target.c_str());
    shellLink->SetWorkingDirectory(target.substr(0, target.find_last_of(L"\\/")).c_str());
    shellLink->SetIconLocation(icon.c_str(), 0);
    IPersistFile* persist = nullptr;
    hr = shellLink->QueryInterface(IID_IPersistFile, (void**)&persist);
    if (SUCCEEDED(hr)) {
        hr = persist->Save(link.c_str(), TRUE);
        persist->Release();
    }
    shellLink->Release();
    return SUCCEEDED(hr);
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    if (MessageBoxW(nullptr,
        L"DavideScript 1.0 - Installazione\n\nVerrà installato per l'utente corrente, senza richiedere i permessi di amministratore.\n\nContinuare?",
        L"DavideScript Setup", MB_ICONINFORMATION | MB_YESNO) != IDYES) return 0;

    PWSTR localAppData = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData))) {
        Fail(L"Impossibile individuare la cartella AppData."); return 1;
    }
    std::wstring installDir = Join(localAppData, L"Programs\\DavideScript");
    CoTaskMemFree(localAppData);

    // Create the parent directories one level at a time.
    PWSTR lad = nullptr;
    SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &lad);
    std::wstring programs = Join(lad, L"Programs");
    CoTaskMemFree(lad);
    if (!EnsureDir(programs) || !EnsureDir(installDir)) {
        Fail(L"Impossibile creare la cartella di installazione."); return 1;
    }

    wchar_t tempPath[MAX_PATH], tempFile[MAX_PATH];
    GetTempPathW(MAX_PATH, tempPath);
    GetTempFileNameW(tempPath, L"DSI", 0, tempFile);
    std::wstring engineTemp = tempFile;
    std::wstring iconTemp = engineTemp + L".ico";

    if (!DownloadHttps(ENGINE_URL, engineTemp)) {
        DeleteFileW(engineTemp.c_str());
        Fail(L"Download del motore non riuscito. Controlla la connessione e riprova."); return 1;
    }
    std::string actual = Sha256(engineTemp);
    if (actual.empty() || actual != EXPECTED_SHA256) {
        DeleteFileW(engineTemp.c_str());
        Fail(L"Verifica SHA-256 non superata.\n\nIl file scaricato non corrisponde al motore atteso. Installazione annullata.");
        return 1;
    }
    if (!DownloadHttps(ICON_URL, iconTemp)) {
        DeleteFileW(engineTemp.c_str());
        Fail(L"Download dell'icona non riuscito. Installazione annullata."); return 1;
    }

    std::wstring enginePath = Join(installDir, L"DavideScript.exe");
    std::wstring iconPath = Join(installDir, L"davidescript.ico");
    if (!CopyFileW(engineTemp.c_str(), enginePath.c_str(), FALSE) ||
        !CopyFileW(iconTemp.c_str(), iconPath.c_str(), FALSE)) {
        DeleteFileW(engineTemp.c_str()); DeleteFileW(iconTemp.c_str());
        Fail(L"Impossibile copiare i file nella cartella di installazione."); return 1;
    }
    DeleteFileW(engineTemp.c_str());
    DeleteFileW(iconTemp.c_str());

    const std::wstring progId = L"DavideScript.Source";
    bool registryOk =
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\.ScriptD", nullptr, progId) &&
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId, nullptr, L"File sorgente DavideScript") &&
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId + L"\\DefaultIcon", nullptr, L"\"" + iconPath + L"\",0") &&
        SetRegString(HKEY_CURRENT_USER, L"Software\\Classes\\" + progId + L"\\shell\\open\\command", nullptr,
                     L"\"" + enginePath + L"\" \"%1\"");
    if (!registryOk) {
        Fail(L"Il motore è stato copiato, ma Windows non ha permesso di registrare l'associazione .ScriptD.");
        return 1;
    }

    PWSTR startMenu = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Programs, KF_FLAG_CREATE, nullptr, &startMenu))) {
        std::wstring folder = Join(startMenu, L"DavideScript");
        EnsureDir(folder);
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        CreateShortcut(Join(folder, L"DavideScript.lnk"), enginePath, iconPath);
        CoUninitialize();
        CoTaskMemFree(startMenu);
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    MessageBoxW(nullptr,
        L"Installazione completata!\n\nI file .ScriptD sono ora associati a DavideScript.\nMotore installato nella cartella AppData dell'utente.",
        L"DavideScript", MB_ICONINFORMATION | MB_OK);
    return 0;
}
