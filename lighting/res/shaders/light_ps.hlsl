Texture2D shaderTexture : register(t0);
SamplerState sampleType : register(s0);

cbuffer LightBuffer
{
    float4 ambientColor;
    float4 diffuseColor;
    float3 lightDirection;
    float specularPower;
    float4 specularColor;
};

struct PixelInput_s
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float3 viewDirection : TEXCOORD1;
};

float4 LightPixelShader(PixelInput_s input) : SV_TARGET
{
    float3 normal = normalize(input.normal);
    float3 viewDir = normalize(input.viewDirection);
    float3 lightDir = normalize(-lightDirection);
    
    float4 color = float4(0.0, 0.0, 0.0, 0.0);
    float4 ambientLight = ambientColor;
    float4 diffuseLight = float4(0.0, 0.0, 0.0, 0.0);
    float4 specularLight = float4(0.0, 0.0, 0.0, 0.0);
    
    float diffuseImpact = saturate(dot(lightDir, normal));
    if (diffuseImpact > 0.0)
    {
        diffuseLight = diffuseColor * diffuseImpact;
        float3 reflectedLight = reflect(-lightDir, normal);
        float specularImpact = pow(saturate(dot(reflectedLight, normal)), specularPower);
        specularLight = specularColor * specularImpact;
    }
    
    color += (ambientLight + diffuseLight) * shaderTexture.Sample(sampleType, input.tex) + specularLight;
    return color;
}