#include "Camera.h"
#include "DXApplication.h"
#include <cmath>

using namespace DirectX;

void Camera::Update(DXApplication *window, float delta)
{
    horizontal += mouseSpeed * window->GetDeltaX();
    vertical   -= mouseSpeed * window->GetDeltaY();
    horizontal = fmod(horizontal, M_2_PI);
    vertical = fmax(-1.57f, fmin(vertical, 1.57f));

    XMVECTOR direction{
        cos(vertical) * sin(horizontal),
        sin(vertical),
        cos(vertical) * cos(horizontal),
        0,
    };

    XMVECTOR forward{
        sin(horizontal),
        0,
        cos(horizontal),
        0,
    };

    XMVECTOR right{
        sin(horizontal + M_PI_2),
        0,
        cos(horizontal + M_PI_2),
        0,
    };

    XMVECTOR velocity{0, 0, 0, 0};
    if (window->IsPressed('W')) {
        velocity += forward;
    }
    if (window->IsPressed('S')) {
        velocity -= forward;
    }
    if (window->IsPressed('D')) {
        velocity += right;
    }
    if (window->IsPressed('A')) {
        velocity -= right;
    }
    if (window->IsPressed(VK_SPACE)) {
        velocity += XMVectorSet(0, 1, 0, 0);
    }
    if (window->IsPressed(VK_SHIFT)) {
        velocity -= XMVectorSet(0, 1, 0, 0);
    }
    if (XMVectorGetX(XMVector3Length(velocity)) > 0) {
        position += XMVector3Normalize(velocity) * speed * delta;
    }

    XMMATRIX view = XMMatrixLookToLH(position, direction, XMVectorSet(0, 1, 0, 0));
    XMMATRIX projection = XMMatrixPerspectiveFovLH(XMConvertToRadians(fov), window->GetRatio(), 0.001f, 1000.0f);

    ViewProjection = view * projection;
}