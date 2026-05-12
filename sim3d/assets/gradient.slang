

struct PushParams

{ 
    uint2 screenResolution;
    
    
};

[[vk::push_constant]]
PushParams pushData;

[[vk::binding(0, 0)]] RWTexture2D<float4> outputImage;
[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 threadId: SV_DispatchThreadID) {
    uint2 pixel = threadId.xy;
    if (any(pixel >= pushData.screenResolution)) return;

    float red = float(pixel.x) / float(pushData.screenResolution.x);
    float green = float(pixel.y) / float(pushData.screenResolution.y);
    float blue = (2 - (red + green)) / 2;
    

    float4 color = float4(red,green,blue,1);

    outputImage[pixel] = color;
}
