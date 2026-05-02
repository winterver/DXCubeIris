#pragma once
#include <DirectXMath.h>

class DXApplication;

class Camera
{
public:
    static constexpr float M_PI = 3.141592653589f;
    static constexpr float M_PI_2 = M_PI / 2.0f;
    static constexpr float M_2_PI = M_PI * 2.0f;

    float fov = 75.0f;
    float vertical = 0.0f;
    float horizontal = 0.0f;
    float speed = 3.0f;
    float mouseSpeed = 5.0f;
    DirectX::XMVECTOR position{0.0f, 0.0f, -2.0f, 0.0f};
    DirectX::XMMATRIX ViewProjection;

    void Update(DXApplication *window, float delta);
};