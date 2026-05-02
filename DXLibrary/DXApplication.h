#pragma once
#include <windows.h>
#include <string>
#include <chrono>

class DXApplication
{
public:
    DXApplication(std::wstring title, int width, int height)
        : m_initialTitle(title)
        , m_initialWidth(width)
        , m_initialHeight(height)       { }

    float GetDeltaX()                   { return m_dx; }
    float GetDeltaY()                   { return m_dy; }
    bool IsPressed(UINT8 key)           { return m_keys[key]; }
    bool IsJustPressed(UINT8 key)       { return !m_oldkeys[key] && m_keys[key]; }
    int GetWidth()                      { RECT rect; GetClientRect(m_hWnd, &rect); return rect.right - rect.left; }
    int GetHeight()                     { RECT rect; GetClientRect(m_hWnd, &rect); return rect.bottom - rect.top; }
    float GetRatio()                    { return float(GetWidth())/GetHeight(); }
    HWND GetHWND()                      { return m_hWnd; }
    void Exit()                         { PostQuitMessage(0); }
    int Run();

protected:
    virtual void OnInit()               = 0;
    virtual void OnDestroy()            = 0;
    virtual void OnUpdate(float delta)  = 0;
    virtual void OnRender()             = 0;

private:
    float m_dx{};
    float m_dy{};
    bool m_keys[256]{};
    bool m_oldkeys[256]{};

    std::chrono::time_point<std::chrono::high_resolution_clock> m_lastTime{};
    static LRESULT CALLBACK DXApplication::WindowProc(HWND, UINT, WPARAM, LPARAM);

private:
    std::wstring m_initialTitle;
    int m_initialWidth;
    int m_initialHeight;
    HWND m_hWnd;
};
