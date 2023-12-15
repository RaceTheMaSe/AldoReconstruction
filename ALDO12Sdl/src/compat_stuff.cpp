#include <windows.h>

// https://stackoverflow.com/questions/5801813/c-usleep-is-obsolete-workarounds-for-windows-mingw
#if defined(_WIN32) /*&& __cplusplus < 201103L*/
int usleep(unsigned int usec)
{ 
    HANDLE timer; 
    LARGE_INTEGER ft; 

    ft.QuadPart = -(int)(10*usec); // Convert to 100 nanosecond interval, negative value indicates relative time

    timer = CreateWaitableTimer(NULL, TRUE, NULL); 
    SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0); 
    WaitForSingleObject(timer, INFINITE); 
    CloseHandle(timer); 
    return 0;
}
#endif
