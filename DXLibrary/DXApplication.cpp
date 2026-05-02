#include "DXApplication.h"
#include <vector>

LRESULT CALLBACK DXApplication::WindowProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    DXApplication* application = (DXApplication*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

    switch (message)
    {
    case WM_CREATE: {
            LPCREATESTRUCT pCreateStruct = (LPCREATESTRUCT)lParam;
            SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)pCreateStruct->lpCreateParams);
            application = (DXApplication*)GetWindowLongPtr(hWnd, GWLP_USERDATA);

            RAWINPUTDEVICE rid{};
            rid.hwndTarget = hWnd;
            rid.usUsagePage = 0x01;   // Generic desktop controls
            rid.usUsage = 0x02;       // Mouse
            RegisterRawInputDevices(&rid, 1, sizeof(rid));

            application->m_lastTime = std::chrono::high_resolution_clock::now();
        }
        return 0;

    case WM_PAINT:
        /* If Begin/EndPaint is not called within WM_PAINT,
        *  Windows will constantly repost WM_PAINT. That's
        *  right what we want for a DirectX application.
        *  And that is exactly how the offical DX12 Samples
        *  keep the client area being refreshed. */

        if (application) {
            auto time = std::chrono::high_resolution_clock::now();
            auto delta = std::chrono::duration<float>(time - application->m_lastTime);
            application->m_lastTime = time;

            application->OnUpdate(delta.count());
            application->OnRender();

            application->m_dx = 0;
            application->m_dy = 0;
            memcpy(application->m_oldkeys, application->m_keys, 256);
        }
        return 0;

    case WM_SETFOCUS: {
            RECT rc;
            GetClientRect(hWnd, &rc);

            POINT tl = { rc.left, rc.top };
            POINT br = { rc.right, rc.bottom };

            ClientToScreen(hWnd, &tl);
            ClientToScreen(hWnd, &br);

            RECT clip = { tl.x, tl.y, br.x, br.y };
            ClipCursor(&clip);
            ShowCursor(FALSE);
        }
        return 0;

    case WM_KILLFOCUS:
        ShowCursor(TRUE);
        ClipCursor(NULL);
        return 0;

    case WM_INPUT:
        if (application && GET_RAWINPUT_CODE_WPARAM(wParam) == RIM_INPUT) {
            UINT size;
            GetRawInputData((HRAWINPUT)lParam, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));

            std::vector<BYTE> input(size);
            if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, input.data(), &size, sizeof(RAWINPUTHEADER)) != size)
                break;

            RAWINPUT* raw = (RAWINPUT*)input.data();
            if (raw->header.dwType == RIM_TYPEMOUSE)
            {
                LONG dx = raw->data.mouse.lLastX;
                LONG dy = raw->data.mouse.lLastY;
                application->m_dx = float(dx) / application->GetWidth();
                application->m_dy = float(dy) / application->GetWidth();
            }
        }
        break;

    case WM_KEYDOWN:
        if (application) {
            application->m_keys[(UINT8)wParam] = true;
        }
        return 0;

    case WM_KEYUP:
        if (application) {
            application->m_keys[(UINT8)wParam] = false;
        }
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, message, wParam, lParam);
}

int DXApplication::Run()
{
    WNDCLASSEX windowClass = { 0 };
    windowClass.cbSize = sizeof(WNDCLASSEX);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = GetModuleHandle(NULL);
    windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
    windowClass.lpszClassName = L"DXApplicationClass";
    RegisterClassEx(&windowClass);

    UINT32 windowFlags = WS_OVERLAPPEDWINDOW;
    RECT windowRect = { 0, 0, m_initialWidth, m_initialHeight };
    AdjustWindowRect(&windowRect, windowFlags, FALSE);

    m_hWnd = CreateWindow(
        windowClass.lpszClassName,
        m_initialTitle.c_str(),
        windowFlags,
        (GetSystemMetrics(SM_CXSCREEN) - (windowRect.right - windowRect.left))/2,
        (GetSystemMetrics(SM_CYSCREEN) - (windowRect.bottom - windowRect.top))/2,
        windowRect.right - windowRect.left,
        windowRect.bottom - windowRect.top,
        nullptr,
        nullptr,
        windowClass.hInstance,
        this);

    OnInit();
    
    ShowWindow(m_hWnd, SW_SHOW);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    OnDestroy();
    
    return (char)msg.wParam;
}
