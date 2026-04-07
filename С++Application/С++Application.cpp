#include <iostream>
#include "Windows.h"
#include "conio.h"
#include <string>

using namespace std;

int main()
{
    //Создание события
    HANDLE hEvent = CreateEvent(
        NULL,                           // lpEventAttributes: стандартные атрибуты
        FALSE,                          // bManualReset: FALSE = автоматический сброс
        // (после WaitForSingleObject сбрасывается)
        FALSE,                          // bInitialState: FALSE = несигнальное состояние
        L"Global\\MyNumberEvent"        // lpName: глобальное имя события
    );
    if (!hEvent) {
        std::cerr << "Main: Failed to create event. Error: " << GetLastError() << std::endl;
        return 1;
    }

    std::cout << "Main: Event created successfully." << std::endl;

    // запуск первого процесса
    STARTUPINFOW si1 = { sizeof(si1) };
    PROCESS_INFORMATION pi1;
    wchar_t cmdLine1[] = L"ProcessOne.exe";

    if (!CreateProcess(NULL, cmdLine1, NULL, NULL, FALSE, 0, NULL, NULL, &si1, &pi1)) {
        std::cerr << "Main: Failed to start Process1. Error: " << GetLastError() << std::endl;
        CloseHandle(hEvent);
        return 1;
    }

    // Запуск второго процесса
    STARTUPINFOW si2 = { sizeof(si2) };
    PROCESS_INFORMATION pi2;
    wchar_t cmdLine2[] = L"ProcessTwo.exe";

    if (!CreateProcess(NULL, cmdLine2, NULL, NULL, FALSE, 0, NULL, NULL, &si2, &pi2)) {
        std::cerr << "Main: Failed to start Process2. Error: " << GetLastError() << std::endl;
        TerminateProcess(pi1.hProcess, 1);
        CloseHandle(pi1.hProcess);
        CloseHandle(pi1.hThread);
        CloseHandle(hEvent);
        return 1;
    }

    std::cout << "Main: Both child processes started." << std::endl;

    CloseHandle(pi1.hThread);   // Закрываем хэндл потока первого процесса
    CloseHandle(pi2.hThread);   // Закрываем хэндл потока второго процесса

    // Ожидание завершения обеих процессов
    HANDLE processes[2] = { pi1.hProcess, pi2.hProcess };

    std::cout << "Main: Waiting for child processes to finish..." << std::endl;

    WaitForMultipleObjects(
        2,                              // nCount: количество процессов
        processes,                      // lpHandles: массив хэндлов
        TRUE,                           // bWaitAll: ждать ВСЕ процессы
        INFINITE                        // dwMilliseconds: ждать вечно
    );

    DWORD exitCode1, exitCode2;

    if (GetExitCodeProcess(pi1.hProcess, &exitCode1)) {
        std::cout << "Process 1 exit code: " << exitCode1 << std::endl;
    }
    else {
        std::cout << "Failed to get exit code for process 1. Error: "
            << GetLastError() << std::endl;
    }

    if (GetExitCodeProcess(pi2.hProcess, &exitCode2)) {
        std::cout << "Process 2 exit code: " << exitCode2 << std::endl;
    }
    else {
        std::cout << "Failed to get exit code for process 2. Error: "
            << GetLastError() << std::endl;
    }

    std::cout << "Main: Both child processes have terminated." << std::endl;

    // чистка
    CloseHandle(pi1.hProcess);
    CloseHandle(pi2.hProcess);
    CloseHandle(hEvent);

    std::cout << "Main: Exiting." << std::endl;
    return 0;
}
