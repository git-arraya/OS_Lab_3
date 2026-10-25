#include <windows.h>
#include <iostream>
#include <vector>
#include "marker.h"

void PrintArray(const int* arr, int size) {
    std::cout << "Массив: [ ";
    for (int i = 0; i < size; ++i) {
        std::cout << arr[i] << " ";
    }
    std::cout << "]\n" << std::endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    int arraySize = 0;
    std::cout << "Введите размерность массива: ";
    std::cin >> arraySize;

    if (arraySize <= 0) {
        std::cout << "Размерность должна быть больше нуля." << std::endl;
        return 1;
    }

    int* arr = new int[arraySize]();

    int threadCount = 0;
    std::cout << "Введите количество потоков marker: ";
    std::cin >> threadCount;

    if (threadCount <= 0) {
        std::cout << "Количество потоков должно быть больше нуля." << std::endl;
        delete[] arr;
        return 1;
    }

    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);

    HANDLE hStartEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    std::vector<HANDLE> hThreads(threadCount);
    std::vector<HANDLE> hCantContinueEvents(threadCount);
    std::vector<HANDLE> hContinueEvents(threadCount);
    std::vector<HANDLE> hTerminateEvents(threadCount);
    std::vector<ThreadData> threadData(threadCount);
    std::vector<bool> isAlive(threadCount, true);

    for (int i = 0; i < threadCount; ++i) {
        hCantContinueEvents[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
        hContinueEvents[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
        hTerminateEvents[i] = CreateEvent(NULL, FALSE, FALSE, NULL);

        threadData[i].id = i + 1;        threadData[i].arraySize = arraySize;
        threadData[i].arr = arr;
        threadData[i].cs = &cs;
        threadData[i].hStartEvent = hStartEvent;
        threadData[i].hCantContinueEvent = hCantContinueEvents[i];
        threadData[i].hContinueEvent = hContinueEvents[i];
        threadData[i].hTerminateEvent = hTerminateEvents[i];

        hThreads[i] = CreateThread(NULL, 0, MarkerThread, &threadData[i], 0, NULL);
    }

    SetEvent(hStartEvent);

    int activeThreads = threadCount;

    while (activeThreads > 0) {
        std::vector<HANDLE> activeCantContinueEvents;
        for (int i = 0; i < threadCount; ++i) {
            if (isAlive[i]) {
                activeCantContinueEvents.push_back(hCantContinueEvents[i]);
            }
        }

        WaitForMultipleObjects(
            static_cast<DWORD>(activeCantContinueEvents.size()),
            activeCantContinueEvents.data(),
            TRUE,            INFINITE
        );

        std::cout << "\n--- Все активные потоки приостановлены ---" << std::endl;
        PrintArray(arr, arraySize);

        int targetId = 0;
        while (true) {
            std::cout << "Введите порядковый номер потока marker для завершения (1-" << threadCount << "): ";
            std::cin >> targetId;

            if (targetId >= 1 && targetId <= threadCount && isAlive[targetId - 1]) {
                break;
            }
            std::cout << "Некорректный номер или поток уже завершен. Попробуйте снова.\n";
        }

        int targetIdx = targetId - 1;

        SetEvent(hTerminateEvents[targetIdx]);

        WaitForSingleObject(hThreads[targetIdx], INFINITE);
        isAlive[targetIdx] = false;
        activeThreads--;

        std::cout << "\n--- Поток #" << targetId << " завершен и очистил свои ячейки ---" << std::endl;
        PrintArray(arr, arraySize);

        for (int i = 0; i < threadCount; ++i) {
            if (isAlive[i]) {
                SetEvent(hContinueEvents[i]);
            }
        }
    }

    std::cout << "Все потоки marker завершили работу. Выход из программы." << std::endl;

    for (int i = 0; i < threadCount; ++i) {
        CloseHandle(hThreads[i]);
        CloseHandle(hCantContinueEvents[i]);
        CloseHandle(hContinueEvents[i]);
        CloseHandle(hTerminateEvents[i]);
    }
    CloseHandle(hStartEvent);
    DeleteCriticalSection(&cs);
    delete[] arr;

    return 0;
}
