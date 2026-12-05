[[vk::image_format("rgba32f")]]
[[vk::binding(0, 0)]] RWTexture2D<float4> maskImage;

[shader("compute")]
[numthreads(8, 8, 1)]
void main(uint3 dispatchThreadId : SV_DispatchThreadID)
{
    uint width  = 0u;
    uint height = 0u;
    maskImage.GetDimensions(width, height);

    if (dispatchThreadId.x >= width || dispatchThreadId.y >= height)
    {
        return;
    }

    maskImage[int2(dispatchThreadId.xy)] = float4(0.0, 0.0, 0.0, 0.0);
}
