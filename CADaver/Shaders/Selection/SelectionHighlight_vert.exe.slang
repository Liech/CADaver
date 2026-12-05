import Triangulation.TriangulationCore;

[shader("vertex")]
TriangulationVertexOutput main(TriangulationVertexInput input, uint vertexID : SV_VertexID)
{
    TriangulationVertexOutput output = buildVertexOutput(input, vertexID);
    output.position.z -= 0.0002 * output.position.w;
    return output;
}
