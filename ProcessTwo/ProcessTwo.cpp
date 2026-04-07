#include <iostream>
#include <windows.h>

int main()
{
    srand(static_cast<unsigned int>(time(NULL)));

    // Нужны права на ожидание (SYNCHRONIZE)
    HANDLE hEvent = OpenEvent(
        SYNCHRONIZE,                    // dwDesiredAccess: право ожидать событие
        FALSE,                          // bInheritHandle: не наследовать
        L"Global\\MyNumberEvent"        // lpName: имя события
    );

    if (!hEvent) {
        std::cerr << "Process2: Failed to open event. Error: " << GetLastError() << std::endl;
        return 1;
    }

    // Ожидание сигнала от первого процесса
    std::cout << "Process2: Waiting for signal from Process1..." << std::endl;

    // WaitForSingleObject блокируется, пока первый процесс не вызовет SetEvent
    // Событие автоматически сбрасывается после ожидания (bManualReset = FALSE)
    DWORD waitResult = WaitForSingleObject(
        hEvent,                         // hHandle: хэндл события
        INFINITE                        // dwMilliseconds: ждать вечно
    );

    if (waitResult != WAIT_OBJECT_0) {
        std::cerr << "Process2: Wait failed. Result: " << waitResult << std::endl;
        CloseHandle(hEvent);
        return 1;
    }

    std::cout << "Process2: Received signal from Process1!" << std::endl;

    int randomNumber = rand() % 1000;
    std::cout << "Process2 (DEBUG!): Generated random number = " << randomNumber << std::endl;

    // Открываем мейлслот
    HANDLE hMailslot = CreateFile(
        L"\\\\.\\mailslot\\MyMailslot",  // lpFileName: путь к мейлслоту
        GENERIC_WRITE,                   // dwDesiredAccess: запись
        FILE_SHARE_WRITE,                // dwShareMode: разрешаем другим писать
        NULL,                            // lpSecurityAttributes: NULL
        OPEN_EXISTING,                   // dwCreationDisposition: открыть существующий
        0,                               // dwFlagsAndAttributes: 0
        NULL                             // hTemplateFile: NULL
    );

    if (hMailslot == INVALID_HANDLE_VALUE) {
        std::cerr << "Process2: Failed to open mailslot for writing. Error: "
            << GetLastError() << std::endl;
        CloseHandle(hEvent);
        return 1;
    }

    // Отправка в мейлслот
    DWORD bytesWritten;
    if (WriteFile(hMailslot, &randomNumber, sizeof(int), &bytesWritten, NULL)) {
        std::cout << "Process2: Random number sent successfully to Process1." << std::endl;
    }
    else {
        std::cerr << "Process2: Failed to write to mailslot. Error: "
            << GetLastError() << std::endl;
    }

    // Очистка
    CloseHandle(hMailslot);
    CloseHandle(hEvent);

    std::cout << "Process2: Exiting." << std::endl;
    return 0;
}
