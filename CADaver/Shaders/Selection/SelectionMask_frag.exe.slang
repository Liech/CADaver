import Triangulation.TriangulationCore;

[shader("fragment")]
float4 main(TriangulationVertexOutput input) : SV_Target0
{
    if (scene.projectionMatrix[3][3] > 1e30)
    {
        return float4(1.0, 1.0, 1.0, 1.0) + float4(0.00001) * (float(input.faceID + input.vertexID + 1u) + meshParams.wireframeColor.x);
    }
    return float4(1.0, 1.0, 1.0, 1.0);
}
