#include "DXCamera.h"

#if defined(_WIN32) && !defined(_DEBUG)
 #pragma comment(linker, "/subsystem:windows")
 #define main WinMain
#endif

int main()
{
    SetProcessDPIAware();
    DXCamera camera(L"DXCamera", 1360, 768);
    return camera.Run();
}
