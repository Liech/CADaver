[[vk::image_format("rgba32f")]]
[[vk::binding(0, 0)]] RWTexture2D<float4> maskImage;
[[vk::image_format("rgba32f")]]
[[vk::binding(1, 0)]] RWTexture2D<float4> colorImage;

struct SelectionOutlineParams
{
    float4 outlineColor;
};

[[vk::binding(2, 0)]] ConstantBuffer<SelectionOutlineParams> outlineParams;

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

    int2 coord = int2(dispatchThreadId.xy);
    if (maskImage[coord].r > 0.5)
    {
        return;
    }

    const int outlineRadius = 3;
    float     minDistSq     = 1e9;

    for (int dy = -outlineRadius; dy <= outlineRadius; dy++)
    {
        int ny = coord.y + dy;
        if (ny < 0 || ny >= int(height))
        {
            continue;
        }

        for (int dx = -outlineRadius; dx <= outlineRadius; dx++)
        {
            int distSq = dx * dx + dy * dy;
            if (distSq > outlineRadius * outlineRadius)
            {
                continue;
            }

            int nx = coord.x + dx;
            if (nx < 0 || nx >= int(width))
            {
                continue;
            }

            if (maskImage[int2(nx, ny)].r > 0.5)
            {
                minDistSq = min(minDistSq, float(distSq));
            }
        }
    }

    if (minDistSq <= float(outlineRadius * outlineRadius))
    {
        float dist  = sqrt(minDistSq);
        float alpha = clamp(float(outlineRadius) + 0.5 - dist, 0.0, 1.0);
        float4 existing = colorImage[coord];
        float3 outlineColor = outlineParams.outlineColor.rgb;
        colorImage[coord] = float4(lerp(existing.rgb, outlineColor, alpha), existing.a);
    }
}
