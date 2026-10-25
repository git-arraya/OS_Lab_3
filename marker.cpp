#include "marker.h"
#include <iostream>
#include <vector>

DWORD WINAPI MarkerThread(LPVOID lpParam) {
    ThreadData* data = static_cast<ThreadData*>(lpParam);

    WaitForSingleObject(data->hStartEvent, INFINITE);

    srand(data->id);

    int markedCount = 0;
    std::vector<int> markedIndices;
    while (true) {
        int index = rand() % data->arraySize;

        EnterCriticalSection(data->cs);

        if (data->arr[index] == 0) {
            Sleep(5);            data->arr[index] = data->id;            markedCount++;
            markedIndices.push_back(index);
            Sleep(5);
            LeaveCriticalSection(data->cs);
            continue;        }
        else {
            std::cout << "Поток marker #" << data->id
                << " | Помечено элементов: " << markedCount
                << " | Невозможно пометить индекс: " << index << std::endl;

            LeaveCriticalSection(data->cs);
            SetEvent(data->hCantContinueEvent);

            HANDLE waitEvents[2] = { data->hTerminateEvent, data->hContinueEvent };
            DWORD waitResult = WaitForMultipleObjects(2, waitEvents, FALSE, INFINITE);

            if (waitResult == WAIT_OBJECT_0) {
                EnterCriticalSection(data->cs);
                for (int idx : markedIndices) {
                    data->arr[idx] = 0;
                }
                LeaveCriticalSection(data->cs);

                return 0;
            }
        }
    }
    return 0;
}
