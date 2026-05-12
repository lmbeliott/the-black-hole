static const int MAX_STEPS = 1500;
static const float EPSILON = 1e-5f;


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

struct RayState {
    float r;
    float u2; // dr/dlambda
    float phi;
}

RayState operator +(RayState a, RayState b) {
    return RayState(a.r + b.r, a.u2 + b.u2, a.phi + b.phi);
}

RayState operator *(float s, RayState a) {
    return RayState(s * a.r, s * a.u2, s * a.phi);
}

struct InitialConditions {
    RayState rayState;
    float L;
}


float veff_derivative(float r, float L) {
    return -(L * L) / (2 * r * r * r * r) * (3 * pushData.SchwarzschildRadius - 2 * r);
}
float angular_speed_derivative(float r, float L) {
    return L / (r * r);
}

InitialConditions initial_conditions(float3 d_hat)
{
    float3 r_hat = normalize(pushData.cameraPosition);
    float cos_a = dot(r_hat, d_hat);
    cos_a = clamp(cos_a, -1.0, 1.0);
    float sin_a = sqrt(max(0.0, 1.0 - cos_a * cos_a));
    float r = length(pushData.cameraPosition);
    float schwarzschildFactor = max(EPSILON, 1.0f - pushData.SchwarzschildRadius / r);
    float u2 = cos_a;
    float L = r * sin_a / sqrt(schwarzschildFactor);
    return InitialConditions(RayState(r, u2, 0.0), L);
}
RayState rhs(RayState state, float L ) {
    float dr = state.u2;
    float du2 = veff_derivative(state.r, L);
    float dphi = angular_speed_derivative(state.r, L);
    return RayState(dr, du2, dphi);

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

RayState rk4_step(RayState state, float delta_lambda,float L) {
    RayState k1 = rhs(state,L);
    RayState k2 = rhs(state + delta_lambda / 2 * k1, L);
    RayState k3 = rhs(state + delta_lambda / 2 * k2, L);
    RayState k4 = rhs(state + delta_lambda * k3,L);

    return state + (delta_lambda / 6.0f) * (k1 + 2.0f * k2 + 2.0f * k3 + k4);
}

float3 rotate_rodrigues(float3 v, float3 axis, float angle) {
    return v * cos(angle) + cross(axis, v) * sin(angle) + axis * dot(axis, v) * (1.0f - cos(angle));
}

float3 final_direction(RayState ray_state, float L, float3 d_hat) {
    float3 radial0 = normalize(pushData.cameraPosition);
    float cos_a = clamp(dot(radial0, d_hat), -1.0f, 1.0f);
    float3 tangent0 = d_hat - cos_a * radial0;
    float tangentLength = length(tangent0);

    if (tangentLength < EPSILON) {
        return ray_state.u2 >= 0.0f ? radial0 : -radial0;
    }

    tangent0 /= tangentLength;
    float3 normal = normalize(cross(radial0, tangent0));
    float3 radial = rotate_rodrigues(radial0, normal, ray_state.phi);
    float3 tangent = rotate_rodrigues(tangent0, normal, ray_state.phi);

    return normalize(ray_state.u2 * radial + (L / max(ray_state.r, EPSILON)) * tangent);
}

float4 trace_ray(InitialConditions ray,float3 d_hat) {

    RayState ray_state = ray.rayState;
    float min_step = 1e-4 * pushData.SchwarzschildRadius;
    float max_step = 0.3 * pushData.SchwarzschildRadius;
    int steps = 0;
    while (ray_state.r > pushData.SchwarzschildRadius && ray_state.r < 1000 * pushData.SchwarzschildRadius)
    {
        if (steps++ > MAX_STEPS) break;
        float d_lambda = 0.1 * (ray_state.r - pushData.SchwarzschildRadius);
        d_lambda = clamp(d_lambda, min_step, max_step);
        ray_state=rk4_step(ray_state, d_lambda, ray.L);
    }
    if (ray_state.r <= pushData.SchwarzschildRadius) {
        return float4(0, 0, 0, 1);
    }
    float3 direction = final_direction(ray_state, ray.L, d_hat);

    return skybox.SampleLevel(direction, 0);
}
float3 ACES(float3 color)
{
    float a = 2.51f;
    float b = 0.03f;
    float c = 2.43f;
    float d = 0.59f;
    float e = 0.14f;
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

[shader("compute")]
[numthreads(16, 16, 1)]
void main(uint3 threadId: SV_DispatchThreadID) {
    uint2 pixel = threadId.xy;
    if (any(pixel >= pushData.screenResolution)) return;

    float3 d_hat = ray_direction(pixel);

    InitialConditions ic = initial_conditions(d_hat);

    float4 color = trace_ray(ic, d_hat);

    float exposure = 1.5;
    float3 exposedColor = color.xyz * exposure;

    // 3. TONE MAPPING
    float3 mapped = ACES(exposedColor);

    outputImage[pixel] = float4(mapped, 1.0);

}
