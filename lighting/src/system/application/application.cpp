#include "pch.h"

#include "application.h"

#include "light/light.h"

namespace GP
{

    bool CApplication::Init(int32_t windowWidth, int32_t windowHeight, HWND hWnd)
    {
        if (!m_Direct3D.Init(windowWidth, windowHeight, VSYNC_ENABLED, hWnd, FULL_SCREEN, NEAR_PLANE, FAR_PLANE))
        {
            MessageBox(hWnd, L"Could not initialize Direct3D", L"Error", MB_OK);
            return false;
        }
        if (!m_Model.Init("sphere.txt", "stone01.tga", m_Direct3D.GetDevice(), m_Direct3D.GetDeviceContext()))
        {
            MessageBox(hWnd, L"Could not initialize model", L"Error", MB_OK);
            return false;
        }
        if (!m_LightingShader.Init(m_Direct3D.GetDevice(), hWnd))
        {
            MessageBox(hWnd, L"Could not initialize texture shader", L"Error", MB_OK);
            return false;
        }

        m_Camera.SetPosition(0.0f, 0.0f, -5.0f);
        m_Camera.SetRotation(0.0f, 0.0f, 0.0f);

        CLight light{};
        light.SetAmbientColor(XMFLOAT4(0.35f, 0.35f, 0.35f, 1.0f));
        light.SetDiffuseColor(XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
        light.SetDirection(XMFLOAT3(1.0f, 0.0f, 1.0f));
        light.SetSpecularColor(XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
        light.SetSpecularPower(32.0f);

        if (!m_LightingShader.SetShaderCamera(m_Direct3D.GetDeviceContext(), m_Camera.GetPosition()))
        {
            return false;
        }
        if (!m_LightingShader.SetShaderLight(m_Direct3D.GetDeviceContext(), light.GetDirection(), light.GetAmbientColor(),
                                             light.GetDiffuseColor(), light.GetSpecularColor(), light.GetSpecularPower()))
        {
            return false;
        }
        m_LightingShader.SetShaderTexture(m_Direct3D.GetDeviceContext(), m_Model.GetTexture());

        return true;
    }

    void CApplication::Shutdown()
    {
        m_Model.Shutdown();
        m_LightingShader.Shutdown();
        m_Direct3D.Shutdown();
    }

    bool CApplication::Frame()
    {
        if (!Render())
        {
            return false;
        }

        return true;
    }

    bool CApplication::Render()
    {
        m_Direct3D.BeginScene(0.0f, 0.0f, 0.0f, 1.0f);

        m_Camera.Render();

        XMMATRIX worldMatrix{XMMatrixIdentity()};
        XMMATRIX viewMatrix{XMMatrixIdentity()};
        XMMATRIX prespectiveMatrix{XMMatrixIdentity()};
        m_Direct3D.GetWorldMatrix(worldMatrix);
        m_Camera.GetViewMatrix(viewMatrix);
        m_Direct3D.GetPerspectiveMatrix(prespectiveMatrix);

        static float rotation = 0.0f;
        rotation -= XMConvertToRadians(0.8f);
        rotation = XMScalarModAngle(rotation);
        XMMATRIX rotationMatrix{XMMatrixRotationY(rotation)};
        XMMATRIX translationMatrix{XMMatrixTranslation(0.0f, 0.0f, 0.0f)};
        worldMatrix = XMMatrixMultiply(rotationMatrix, translationMatrix);

        m_LightingShader.SetShaderMatrixBuffer(m_Direct3D.GetDeviceContext(), worldMatrix, viewMatrix, prespectiveMatrix);

        m_Model.Render(m_Direct3D.GetDeviceContext());
        if (!m_LightingShader.Render(m_Direct3D.GetDeviceContext(), m_Model.GetIndexCount()))
        {
            return false;
        }

        m_Direct3D.EndScene();

        return true;
    }

} // namespace GP
