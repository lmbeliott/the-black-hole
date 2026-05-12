struct PushParams

{ 
    uint2 screenResolution;
    float2 fovs;
    float3 cameraPosition;
    float3 cameraForward;
    float SchwarzschildRadius;
    
    
};

[[vk::push_constant]]
PushParams pushData;

[[vk::binding(0, 0)]] SamplerCube skybox;
[[vk::binding(1, 0)]] RWTexture2D<float4> outputImage;

float3 ACES(float3 color)
{
    float a = 2.51f;
    float b = 0.03f;
    float c = 2.43f;
    float d = 0.59f;
    float e = 0.14f;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

float3 ray_direction(uint2 pixel) {
    float2 ndc = ((float2(pixel) + 0.5f) / float2(pushData.screenResolution)) * 2.0f - 1.0f;
    ndc.y = -ndc.y;

    float3 worldUp = abs(dot(pushData.cameraForward, float3(0, 1, 0))) > 0.999
                         ? float3(0, 0, 1)
                         : float3(0, 1, 0);
    float3 right = normalize(cross(worldUp, pushData.cameraForward));
    float3 up = normalize(cross(pushData.cameraForward, right));
    float2 halfSize = tan(pushData.fovs * 0.5f);

    return normalize(pushData.cameraForward + ndc.x * halfSize.x * right + ndc.y * halfSize.y * up);
}

[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 threadId: SV_DispatchThreadID) {
    uint2 pixel = threadId.xy;
    if (any(pixel >= pushData.screenResolution)) return;

    float3 direction = ray_direction(pixel);

    float4 color = skybox.SampleLevel(direction, 0);

    // exposition
    float exposure = 1;
    float3 exposedColor = color.xyz * exposure; 

    // 3. TONE MAPPING
    float3 mapped = ACES(exposedColor);

    outputImage[pixel] = float4(mapped, 1.0);
}

