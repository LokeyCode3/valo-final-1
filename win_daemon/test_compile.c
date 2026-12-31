#include <windows.h>

extern "C" __declspec(dllexport) DWORD GetPID() {
    return GetCurrentProcessId();
}
