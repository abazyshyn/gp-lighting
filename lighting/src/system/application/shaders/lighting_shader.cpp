#include "pch.h"

#include "lighting_shader.h"

namespace GP
{

    CLightingShader::CLightingShader()
        : m_vertexShader(nullptr),
          m_pixelShader(nullptr),
          m_inputLayout(nullptr),
          m_matrixBuffer(nullptr),
          m_sampleState(nullptr),
          m_lightBuffer(nullptr),
          m_cameraBuffer(nullptr),
          m_mappedSubresource()
    {
    }

    bool CLightingShader::Init(ID3D11Device *device, HWND hWnd)
    {
        std::filesystem::path vsFilename{std::filesystem::current_path() / "res" / "shaders" / "light_vs.hlsl"};
        std::filesystem::path psFilename{std::filesystem::current_path() / "res" / "shaders" / "light_ps.hlsl"};

        if (!InitShader(device, hWnd, vsFilename, psFilename))
        {
            return false;
        }

        return true;
    }

    void CLightingShader::Shutdown()
    {
        ShutdownShader();
    }

    bool CLightingShader::Render(ID3D11DeviceContext *deviceContext, int32_t indexCount)
    {
        RenderShader(deviceContext, indexCount);

        return true;
    }

    bool CLightingShader::SetShaderCamera(ID3D11DeviceContext *deviceContext, XMFLOAT3 cameraPosition)
    {
        if (FAILED(deviceContext->Map(m_cameraBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m_mappedSubresource)))
        {
            return false;
        }

        CameraBuffer_s *data = static_cast<CameraBuffer_s *>(m_mappedSubresource.pData);
        data->cameraPosition = cameraPosition;

        deviceContext->Unmap(m_cameraBuffer, 0);

        deviceContext->VSSetConstantBuffers(0, 1, &m_cameraBuffer);
        return true;
    }

    bool CLightingShader::SetShaderMatrixBuffer(ID3D11DeviceContext *deviceContext, XMMATRIX worldMatrix, XMMATRIX viewMatrix, XMMATRIX projectionMatrix)
    {
        if (FAILED(deviceContext->Map(m_matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m_mappedSubresource)))
        {
            return false;
        }

        MatrixBuffer_s *data = static_cast<MatrixBuffer_s *>(m_mappedSubresource.pData);
        data->worldMatrix = XMMatrixTranspose(worldMatrix);
        data->viewMatrix = XMMatrixTranspose(viewMatrix);
        data->projectionMatrix = XMMatrixTranspose(projectionMatrix);

        deviceContext->Unmap(m_matrixBuffer, 0);

        deviceContext->VSSetConstantBuffers(1, 1, &m_matrixBuffer);

        return true;
    }

    bool CLightingShader::SetShaderLight(ID3D11DeviceContext *deviceContext, XMFLOAT3 lightDirection, XMFLOAT4 ambientColor,
                                         XMFLOAT4 diffuseColor, XMFLOAT4 specularColor, float specularPower)
    {
        if (FAILED(deviceContext->Map(m_lightBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m_mappedSubresource)))
        {
            return false;
        }

        LightBuffer_s *data = static_cast<LightBuffer_s *>(m_mappedSubresource.pData);
        data->ambientColor = ambientColor;
        data->diffuseColor = diffuseColor;
        data->lightDirection = lightDirection;
        data->specularPower = specularPower;
        data->specularColor = specularColor;

        deviceContext->Unmap(m_lightBuffer, 0);

        deviceContext->PSSetConstantBuffers(0, 1, &m_lightBuffer);

        return true;
    }

    bool CLightingShader::InitShader(ID3D11Device *device, HWND hWnd, const std::filesystem::path &vsFilename, const std::filesystem::path &psFilename)
    {
        ID3DBlob *errorMessageBuffer{nullptr};
        ID3DBlob *vertexShaderBuffer{nullptr};
        ID3DBlob *pixelShaderBuffer{nullptr};

        if (FAILED(D3DCompileFromFile(vsFilename.c_str(), nullptr, nullptr, "LightVertexShader", "vs_5_0",
                                      D3D10_SHADER_ENABLE_STRICTNESS, 0, &vertexShaderBuffer, &errorMessageBuffer)))
        {
            if (errorMessageBuffer)
            {
                OutputShaderErrorMessage(errorMessageBuffer, hWnd, vsFilename);
            }
            else
            {
                MessageBox(hWnd, std::filesystem::absolute(vsFilename).c_str(), L"Missing TextureVertexShader File", MB_OK);
            }

            return false;
        }

        if (FAILED(D3DCompileFromFile(psFilename.c_str(), nullptr, nullptr, "LightPixelShader", "ps_5_0",
                                      D3D10_SHADER_ENABLE_STRICTNESS, 0, &pixelShaderBuffer, &errorMessageBuffer)))
        {
            if (errorMessageBuffer)
            {
                OutputShaderErrorMessage(errorMessageBuffer, hWnd, vsFilename);
            }
            else
            {
                MessageBox(hWnd, std::filesystem::absolute(vsFilename).c_str(), L"Missing LighPixelShader File", MB_OK);
            }

            return false;
        }

        if (FAILED(device->CreateVertexShader(vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), nullptr, &m_vertexShader)))
        {
            MessageBox(hWnd, L"Could not create ID3D11VertexShader m_vertexShader", L"Error", MB_OK);
            return false;
        }

        if (FAILED(device->CreatePixelShader(pixelShaderBuffer->GetBufferPointer(), pixelShaderBuffer->GetBufferSize(), nullptr, &m_pixelShader)))
        {
            MessageBox(hWnd, L"Could not create ID3D11PixelShader m_pixelShader", L"Error", MB_OK);
            return false;
        }

        std::array<D3D11_INPUT_ELEMENT_DESC, 3> polygonLayout{};
        polygonLayout[0].SemanticName = "POSITION";
        polygonLayout[0].SemanticIndex = 0;
        polygonLayout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
        polygonLayout[0].InputSlot = 0;
        polygonLayout[0].AlignedByteOffset = 0;
        polygonLayout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
        polygonLayout[0].InstanceDataStepRate = 0;

        polygonLayout[1].SemanticName = "TEXCOORD";
        polygonLayout[1].SemanticIndex = 0;
        polygonLayout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
        polygonLayout[1].InputSlot = 0;
        polygonLayout[1].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
        polygonLayout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
        polygonLayout[1].InstanceDataStepRate = 0;

        polygonLayout[2].SemanticName = "NORMAL";
        polygonLayout[2].SemanticIndex = 0;
        polygonLayout[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
        polygonLayout[2].InputSlot = 0;
        polygonLayout[2].AlignedByteOffset = D3D11_APPEND_ALIGNED_ELEMENT;
        polygonLayout[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
        polygonLayout[2].InstanceDataStepRate = 0;

        if (FAILED(device->CreateInputLayout(polygonLayout.data(), static_cast<uint32_t>(polygonLayout.size()),
                                             vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), &m_inputLayout)))
        {
            MessageBox(hWnd, L"Could not create ID3D11InputLayout m_inputLayout", L"Error", MB_OK);
            return false;
        }

        if (vertexShaderBuffer)
        {
            vertexShaderBuffer->Release();
            vertexShaderBuffer = nullptr;
        }

        if (pixelShaderBuffer)
        {
            pixelShaderBuffer->Release();
            pixelShaderBuffer = nullptr;
        }

        if (errorMessageBuffer)
        {
            errorMessageBuffer->Release();
            errorMessageBuffer = nullptr;
        }

        D3D11_BUFFER_DESC cameraBufferDescription{};
        cameraBufferDescription.Usage = D3D11_USAGE_DYNAMIC;
        cameraBufferDescription.ByteWidth = static_cast<uint32_t>(sizeof(CameraBuffer_s));
        cameraBufferDescription.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cameraBufferDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        cameraBufferDescription.MiscFlags = 0;
        cameraBufferDescription.StructureByteStride = 0;

        if (FAILED(device->CreateBuffer(&cameraBufferDescription, nullptr, &m_cameraBuffer)))
        {
            MessageBox(hWnd, L"Could not create ID3D11Buffer m_cameraBuffer", L"Error", MB_OK);
            return false;
        }

        D3D11_BUFFER_DESC matrixBufferDescription{};
        matrixBufferDescription.Usage = D3D11_USAGE_DYNAMIC;
        matrixBufferDescription.ByteWidth = static_cast<uint32_t>(sizeof(MatrixBuffer_s));
        matrixBufferDescription.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        matrixBufferDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        matrixBufferDescription.MiscFlags = 0;
        matrixBufferDescription.StructureByteStride = 0;

        if (FAILED(device->CreateBuffer(&matrixBufferDescription, nullptr, &m_matrixBuffer)))
        {
            MessageBox(hWnd, L"Could not create ID3D11Buffer m_matrixBuffer", L"Error", MB_OK);
            return false;
        }

        D3D11_BUFFER_DESC lightBufferDescription{};
        lightBufferDescription.Usage = D3D11_USAGE_DYNAMIC;
        lightBufferDescription.ByteWidth = static_cast<uint32_t>(sizeof(LightBuffer_s));
        lightBufferDescription.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        lightBufferDescription.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        lightBufferDescription.MiscFlags = 0;
        lightBufferDescription.StructureByteStride = 0;

        if (FAILED(device->CreateBuffer(&lightBufferDescription, nullptr, &m_lightBuffer)))
        {
            MessageBox(hWnd, L"Could not create ID3D11Buffer m_lightBuffer", L"Error", MB_OK);
            return false;
        }

        D3D11_SAMPLER_DESC samplerDescription{};
        samplerDescription.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        samplerDescription.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDescription.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDescription.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        samplerDescription.MipLODBias = 0.0f;
        samplerDescription.MaxAnisotropy = 1;
        samplerDescription.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
        samplerDescription.BorderColor[0] = 0.0f;
        samplerDescription.BorderColor[1] = 0.0f;
        samplerDescription.BorderColor[2] = 0.0f;
        samplerDescription.BorderColor[3] = 0.0f;
        samplerDescription.MinLOD = 0.0f;
        samplerDescription.MaxLOD = D3D11_FLOAT32_MAX;

        if (FAILED(device->CreateSamplerState(&samplerDescription, &m_sampleState)))
        {
            MessageBox(hWnd, L"Could not create ID3D11SamplerState m_sampleState", L"Error", MB_OK);
            return false;
        }

        return true;
    }

    void CLightingShader::ShutdownShader()
    {
        if (m_vertexShader)
        {
            m_vertexShader->Release();
            m_vertexShader = nullptr;
        }

        if (m_pixelShader)
        {
            m_pixelShader->Release();
            m_pixelShader = nullptr;
        }

        if (m_inputLayout)
        {
            m_inputLayout->Release();
            m_inputLayout = nullptr;
        }

        if (m_matrixBuffer)
        {
            m_matrixBuffer->Release();
            m_matrixBuffer = nullptr;
        }

        if (m_cameraBuffer)
        {
            m_cameraBuffer->Release();
            m_cameraBuffer = nullptr;
        }

        if (m_lightBuffer)
        {
            m_lightBuffer->Release();
            m_lightBuffer = nullptr;
        }

        if (m_sampleState)
        {
            m_sampleState->Release();
            m_sampleState = nullptr;
        }
    }

    void CLightingShader::OutputShaderErrorMessage(ID3D10Blob *errorMessage, HWND hWnd, const std::filesystem::path &shaderFilename)
    {
        char *compileErrors = static_cast<char *>(errorMessage->GetBufferPointer());
        size_t bufferSize = errorMessage->GetBufferSize();

        std::ofstream fout;
        fout.open("shader-error.txt");
        if (!fout.is_open())
        {
            MessageBox(hWnd, L"Error compiling shader. Could not open shader-error.txt for logging.", shaderFilename.c_str(), MB_OK);
            return;
        }

        for (size_t i = 0; i < bufferSize; ++i)
        {
            fout << compileErrors[i];
        }

        fout.close();

        errorMessage->Release();
        errorMessage = nullptr;
        MessageBox(hWnd, L"Error compiling shader. Check shader-error.txt for message.", shaderFilename.c_str(), MB_OK);
    }

    void CLightingShader::RenderShader(ID3D11DeviceContext *deviceContext, int32_t indexCount)
    {
        deviceContext->IASetInputLayout(m_inputLayout);

        deviceContext->VSSetShader(m_vertexShader, nullptr, 0);
        deviceContext->PSSetShader(m_pixelShader, nullptr, 0);
        deviceContext->PSSetSamplers(0, 1, &m_sampleState);

        deviceContext->DrawIndexed(indexCount, 0, 0);
    }

} // namespace GP
