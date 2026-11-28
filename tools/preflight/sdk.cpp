#ifdef _WIN32
#include <windows.h>
#endif
int main() {
#ifdef _WIN32
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return info.dwNumberOfProcessors == 0;
#else
    return 0;
#endif
}
