
static const float PI = acos(-1);

struct PushParams {
    uint faceSize;
}
[[vk::push_constant]]
PushParams pushData;

[[vk::binding(0, 0)]] Sampler2D equirectangular;
[[vk::binding(1, 0)]] RWTexture2DArray<float4> cubemap;

[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 threadId: SV_DispatchThreadID) {
    uint2 position = threadId.xy;

    if (position.x >= pushData.faceSize || position.y >= pushData.faceSize) return;
    
    uint face = threadId.z;

    float2 uv = (position + 0.5) / pushData.faceSize * 2.0 - 1.0;
    float u = uv.x;
    float v = uv.y;

    float3 dir;

    switch (face) {
    case 0: dir = normalize(float3(1, -v, -u)); break; // +X
    case 1: dir = normalize(float3(-1, -v, u)); break; // -X
    case 2: dir = normalize(float3(u, 1, v)); break; // +Y
    case 3: dir = normalize(float3(u, -1, -v)); break; // -Y
    case 4: dir = normalize(float3(u, -v, 1)); break; // +Z
    case 5: dir = normalize(float3(-u, -v, -1)); break; // -Z
    }

    float U = atan2(dir.z, dir.x) / (2 * PI) + 0.5;
    float V = 0.5 - asin(dir.y) / PI;

    float4 color = equirectangular.SampleLevel(float2(U, V), 0);

    cubemap[uint3(position.x, position.y, face)] = color;

}
