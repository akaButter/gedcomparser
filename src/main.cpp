#ifdef _WIN32
#include <windows.h>
#endif

#include "UiApp.cpp"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    UiApp app;
    app.run();
    return 0;
}