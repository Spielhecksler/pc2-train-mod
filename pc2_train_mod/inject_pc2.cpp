// 32-bit: inject DLL into fastfood2.exe by PID
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <cstdio>
#include <cstring>

#pragma comment(lib, "psapi.lib")

static bool ModuleNameLoaded(HANDLE proc, const char* needle) {
    HMODULE mods[512];
    DWORD needed = 0;
    if (!EnumProcessModules(proc, mods, sizeof(mods), &needed)) return false;
    const unsigned count = needed / sizeof(HMODULE);
    for (unsigned i = 0; i < count; ++i) {
        char path[MAX_PATH]{};
        if (GetModuleFileNameExA(proc, mods[i], path, MAX_PATH) == 0) continue;
        if (strstr(path, needle) != nullptr) return true;
    }
    return false;
}

static int Inject(DWORD pid, const char* dllPath) {
    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                                  PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) {
        fprintf(stderr, "OpenProcess(%lu) failed: %lu\n", pid, GetLastError());
        return 1;
    }

    BOOL wow = FALSE;
    IsWow64Process(proc, &wow);
    if (!wow) {
        fprintf(stderr, "Warning: target is not WOW64 32-bit (is fastfood2 32-bit?)\n");
    }

    if (ModuleNameLoaded(proc, "pc2_train_mod")) {
        fprintf(stderr,
                "pc2_train_mod schon im Prozess - LoadLibrary wuerde keinen neuen Code laden.\n"
                "Spiel beenden, neu starten, dann build_and_inject.bat erneut.\n");
        CloseHandle(proc);
        return 2;
    }

    size_t len = strlen(dllPath) + 1;
    void* remote = VirtualAllocEx(proc, nullptr, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        fprintf(stderr, "VirtualAllocEx failed: %lu\n", GetLastError());
        CloseHandle(proc);
        return 1;
    }
    if (!WriteProcessMemory(proc, remote, dllPath, len, nullptr)) {
        fprintf(stderr, "WriteProcessMemory failed: %lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }

    HMODULE k32 = GetModuleHandleA("kernel32.dll");
    auto loadLib = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        GetProcAddress(k32, "LoadLibraryA"));
    HANDLE th =
        CreateRemoteThread(proc, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!th) {
        fprintf(stderr, "CreateRemoteThread failed: %lu\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
        CloseHandle(proc);
        return 1;
    }
    WaitForSingleObject(th, 15000);
    DWORD code = 0;
    GetExitCodeThread(th, &code);
    CloseHandle(th);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);
    if (code == 0) {
        fprintf(stderr, "LoadLibrary returned NULL\n");
        return 1;
    }
    printf("Injected OK (module=%p) pid=%lu\n", reinterpret_cast<void*>(static_cast<uintptr_t>(code)),
           pid);
    return 0;
}

static DWORD FindFastfood2Pid() {
    PROCESSENTRY32 pe{};
    pe.dwSize = sizeof(pe);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    DWORD pid = 0;
    if (Process32First(snap, &pe)) {
        do {
            if (_stricmp(pe.szExeFile, "fastfood2.exe") == 0) {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32Next(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static bool LooksLikeDllPath(const char* s) {
    return (s && (strstr(s, ".dll") || strchr(s, '\\') || strchr(s, '/')));
}

static void ResolveDefaultDll(char* out, size_t outChars) {
    if (!out || outChars < 2) return;
    char exePath[MAX_PATH]{};
    if (GetModuleFileNameA(nullptr, exePath, MAX_PATH)) {
        char* slash = strrchr(exePath, '\\');
        if (slash) {
            *slash = '\0';
            char next[MAX_PATH];
            snprintf(next, sizeof(next), "%s\\pc2_train_mod.dll", exePath);
            if (GetFileAttributesA(next) != INVALID_FILE_ATTRIBUTES) {
                GetFullPathNameA(next, (DWORD)outChars, out, nullptr);
                return;
            }
        }
    }
    if (GetFullPathNameA("pc2_train_mod.dll", (DWORD)outChars, out, nullptr) &&
        GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES)
        return;
  GetFullPathNameA("pc2_train_mod\\dist\\pc2_train_mod.dll", (DWORD)outChars, out, nullptr);
}

int main(int argc, char** argv) {
    DWORD pid = FindFastfood2Pid();
    char dllFull[MAX_PATH];

    if (argc == 1) {
        if (!pid) {
            fprintf(stderr, "Kein fastfood2.exe — Spiel starten oder: inject_pc2.exe <pid> <dll>\n");
            return 1;
        }
        ResolveDefaultDll(dllFull, sizeof(dllFull));
        return Inject(pid, dllFull);
    }

    if (argc == 2 && LooksLikeDllPath(argv[1])) {
        if (!pid) {
            fprintf(stderr, "Kein fastfood2.exe gefunden.\n");
            return 1;
        }
        GetFullPathNameA(argv[1], MAX_PATH, dllFull, nullptr);
        return Inject(pid, dllFull);
    }

    pid = static_cast<DWORD>(strtoul(argv[1], nullptr, 10));
    if (argc >= 3)
        GetFullPathNameA(argv[2], MAX_PATH, dllFull, nullptr);
    else
        ResolveDefaultDll(dllFull, sizeof(dllFull));

    if (!pid) {
        fprintf(stderr, "Ungueltige PID\n");
        return 1;
    }
    return Inject(pid, dllFull);
}