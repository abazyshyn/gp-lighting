cbuffer MatrixBuffer : register(b1)
{
	matrix worldMatrix;
	matrix viewMatrix;
	matrix projectionMatrix;
};

cbuffer CameraBuffer : register(b0)
{
	float3 cameraPosition;
	float _padding;
};

struct VertexInput_s
{
	float4 position : POSITION;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
};

struct PixelInput_s
{
    float4 position : SV_POSITION;
	float2 tex : TEXCOORD0;
	float3 normal : NORMAL;
	float3 viewDirection : TEXCOORD1;
};

PixelInput_s LightVertexShader(VertexInput_s input)
{
	PixelInput_s output;
	
	input.position.w = 1.0;
	output.position = mul(input.position, worldMatrix);
	output.position = mul(output.position, viewMatrix);
	output.position = mul(output.position, projectionMatrix);
	
	output.tex = input.tex;
	
	output.normal = normalize(mul(input.normal, (float3x3)worldMatrix));
	
	float4 worldPosition = mul(input.position, worldMatrix);
	output.viewDirection = normalize(cameraPosition.xyz - worldPosition.xyz);
	
	return output;
}