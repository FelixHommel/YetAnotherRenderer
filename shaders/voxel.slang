// NOTE: vk::binding(binding, set)

[[vk::binding(0, 0)]]
RWTexture2D<unorm float4> uOutput;

[[vk::binding(1, 0)]]
Texture3D<uint> uVoxels;

struct Palette
{
    float4 colors[256];
};

[[vk::binding(2, 0)]]
ConstantBuffer<Palette> uPalette;

struct PushConstant
{
    float4 camPos;
    float4 camFwd;
    float4 camRight;
    float4 camUp;
    float4 params;
};

[[vk::push_constant]]
ConstantBuffer<PushConstant> pushConstant;

int3 imageSize3D(Texture3D<uint> texture)
{
    uint width;
    uint height;
    uint depth;

    texture.GetDimensions(width, height, depth);

    return int3(width, height, depth);
}

bool traceGrid(float3 ro, float3 rd, out int3 hitCell, out float3 hitNormal, out float hitT)
{
    hitCell = int3(0);
    hitNormal = float3(0.f, 1.f, 0.f);
    hitT = 0.f;

    int3 size = imageSize3D(uVoxels);

    rd = lerp(rd, float3(1e-6), lessThan(abs(rd), float3(1e-6)));
}

[shader("compute")]
[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadID : SV_DispatchThreadID)
{
}
