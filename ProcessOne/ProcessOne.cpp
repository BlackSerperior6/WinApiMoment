#include <iostream>
#include <windows.h>

int main()
{
    HANDLE hEvent = OpenEvent(
        EVENT_MODIFY_STATE,            // dwDesiredAccess: право сигнализировать событие
        // (достаточно для SetEvent, не нужно ждать)
        FALSE,                         // bInheritHandle: не наследовать потомками
        L"Global\\MyNumberEvent"       // lpName: имя события
    );
    if (!hEvent) {
        std::cerr << "Process1: Failed to open event. Error: " << GetLastError() << std::endl;
        return 1;
    }

    // Открываем мейлслот
    HANDLE hMailslot = CreateMailslot(
        L"\\\\.\\mailslot\\MyMailslot",  // lpName: имя мейлслота
        sizeof(int),                     // nMaxMessageSize: максимум int байт
        MAILSLOT_WAIT_FOREVER,           // lReadTimeout: ждать вечно
        NULL                             // lpSecurityAttributes: стандартные атрибуты
    );

    if (hMailslot == INVALID_HANDLE_VALUE) {
        std::cerr << "Process1: Failed to open mailslot. Error: " << GetLastError() << std::endl;
        CloseHandle(hEvent);
        return 1;
    }

    //Cигнализируем событие
    std::cout << "Process1: Signaling event." << std::endl;

    if (!SetEvent(hEvent)) {
        std::cerr << "Process1: Failed to set event. Error: " << GetLastError() << std::endl;
        CloseHandle(hMailslot);
        CloseHandle(hEvent);
        return 1;
    }

    // Чтение числа из mailslot
    int randomNumber;
    DWORD bytesRead;

    std::cout << "Process1: Waiting for random number from Process2..." << std::endl;

    // ReadFile - функция блокирующая поток
    if (ReadFile(hMailslot, &randomNumber, sizeof(int), &bytesRead, NULL)) {
        std::cout << "Process1: Received random number = " << randomNumber << std::endl;
    }
    else
    {
        std::cerr << "Process1: Failed to read from mailslot. Error: " << GetLastError() << std::endl;
    }

    // Очитка ненужных хендлов
    CloseHandle(hMailslot);
    CloseHandle(hEvent);

    std::cout << "Process1: Exiting." << std::endl;
    return 0;
}
