
static const int LINE_ESPACEMENT = 60;
static const int LINE_WIDTH = 2;

struct PushParams {
    uint faceSize;
}
[[vk::push_constant]]
PushParams pushData;



[[vk::binding(1, 0)]] RWTexture2DArray<float4> cubemap;

bool line(uint2 pos) {
    return pos.x % LINE_ESPACEMENT <= LINE_WIDTH || pos.y % LINE_ESPACEMENT <= LINE_WIDTH;
}


[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 threadId: SV_DispatchThreadID) {
    uint2 position = threadId.xy;
    if (position.x >= pushData.faceSize || position.y >= pushData.faceSize) return;
    uint face = threadId.z;

    float4 color;

    if (line(position)) {
        color = float4(1, 1, 1, 1);
    }
    else {
        color = float4(0, 0, 0, 1);
    }

    cubemap[uint3(position.x, position.y, face)] = color;
}
