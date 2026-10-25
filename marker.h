#pragma once
#include <windows.h>

struct ThreadData {
    int id;
    int arraySize;
    int* arr;
    CRITICAL_SECTION* cs;
    HANDLE hStartEvent;
    HANDLE hCantContinueEvent;
    HANDLE hContinueEvent;
    HANDLE hTerminateEvent;
};

DWORD WINAPI MarkerThread(LPVOID lpParam);
