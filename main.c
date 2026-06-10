




#define UNICODE
#define _UNICODE

#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <commctrl.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "psapi.lib")

#define ID_LISTVIEW 101
#define ID_BTN_REFRESH 102
#define ID_BTN_KILL 103

HWND hListView;

// ---------------------- PROTOTYPES ----------------------
void InitListViewColumns(HWND hList);
void AddProcessToList(HWND hList);
void ClearListView(HWND hList);
DWORD GetSelectedPID(HWND hList);

// ---------------------- WINDOW PROC ----------------------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

    case WM_CREATE: {
        INITCOMMONCONTROLSEX icex;
        icex.dwICC = ICC_LISTVIEW_CLASSES;
        icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
        InitCommonControlsEx(&icex);

        hListView = CreateWindowW(WC_LISTVIEWW, L"",
            WS_CHILD | WS_VISIBLE | LVS_REPORT,
            10, 10, 560, 300,
            hwnd, (HMENU)ID_LISTVIEW, NULL, NULL);

        ListView_SetExtendedListViewStyle(hListView, LVS_EX_FULLROWSELECT);

        InitListViewColumns(hListView);

        CreateWindowW(L"BUTTON", L"Atualizar",
            WS_VISIBLE | WS_CHILD,
            10, 320, 120, 30,
            hwnd, (HMENU)ID_BTN_REFRESH, NULL, NULL);

        CreateWindowW(L"BUTTON", L"Encerrar Processo",
            WS_VISIBLE | WS_CHILD,
            140, 320, 180, 30,
            hwnd, (HMENU)ID_BTN_KILL, NULL, NULL);

        AddProcessToList(hListView);
        break;
    }

    case WM_COMMAND: {
        switch (LOWORD(wParam)) {

        case ID_BTN_REFRESH:
            ClearListView(hListView);
            AddProcessToList(hListView);
            break;

        case ID_BTN_KILL: {
            DWORD pid = GetSelectedPID(hListView);
            if (pid == 0) {
                MessageBoxW(hwnd, L"Selecione um processo!", L"Aviso", MB_OK);
                break;
            }

            HANDLE hProcess = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
            if (hProcess) {
                TerminateProcess(hProcess, 0);
                CloseHandle(hProcess);
                MessageBoxW(hwnd, L"Processo encerrado.", L"OK", MB_OK);
            } else {
                MessageBoxW(hwnd, L"Não foi possível encerrar o processo.", L"Erro", MB_OK);
            }

            ClearListView(hListView);
            AddProcessToList(hListView);
            break;
        }
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// ---------------------- LISTVIEW SETUP ----------------------
void InitListViewColumns(HWND hList) {
    LVCOLUMN col;

    col.mask = LVCF_TEXT | LVCF_WIDTH;

    col.pszText = L"Processo";
    col.cx = 250;
    ListView_InsertColumn(hList, 0, &col);

    col.pszText = L"PID";
    col.cx = 80;
    ListView_InsertColumn(hList, 1, &col);

    col.pszText = L"Memória (KB)";
    col.cx = 120;
    ListView_InsertColumn(hList, 2, &col);

    col.pszText = L"CPU %";
    col.cx = 80;
    ListView_InsertColumn(hList, 3, &col);
}

// ---------------------- PROCESS LIST ----------------------
void AddProcessToList(HWND hList) {
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnap, &pe)) {
        int index = 0;

        do {
            HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe.th32ProcessID);

            SIZE_T memKB = 0;

            if (hProcess) {
                PROCESS_MEMORY_COUNTERS pmc;
                if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc))) {
                    memKB = pmc.WorkingSetSize / 1024;
                }
                CloseHandle(hProcess);
            }

            wchar_t pid[32];
            wchar_t mem[32];

            wsprintfW(pid, L"%lu", pe.th32ProcessID);
            wsprintfW(mem, L"%llu", (unsigned long long)memKB);

            ListView_InsertItem(hList, &(LVITEM){
                .mask = LVIF_TEXT,
                .iItem = index,
                .pszText = pe.szExeFile
            });

            ListView_SetItemText(hList, index, 1, pid);
            ListView_SetItemText(hList, index, 2, mem);
            ListView_SetItemText(hList, index, 3, L"N/A");

            index++;

        } while (Process32Next(hSnap, &pe));
    }

    CloseHandle(hSnap);
}

// ---------------------- CLEAR LIST ----------------------
void ClearListView(HWND hList) {
    ListView_DeleteAllItems(hList);
}

// ---------------------- GET SELECTED PID ----------------------
DWORD GetSelectedPID(HWND hList) {
    int i = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (i == -1) return 0;

    wchar_t pidStr[32];
    ListView_GetItemText(hList, i, 1, pidStr, 32);

    return _wtoi(pidStr);
}

// ---------------------- WINMAIN ----------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {

    WNDCLASSW wc = {0};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"TaskManagerC";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(
        L"TaskManagerC",
        L"Task Manager em C (WinAPI)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 620, 420,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}