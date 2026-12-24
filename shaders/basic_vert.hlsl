struct vs_out {
  float4 position : SV_Position;
  float3 color : COLOR0;
};

vs_out main(uint vertexId : SV_VertexID) {
  vs_out output;

  float2 pos[3] = {
    float2(0.0, -0.5),
    float2(0.5, 0.5),
    float2(-0.5, 0.5)
  };

  float3 col[3] = {
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0)
  };

  output.position = float4(pos[vertexId], 0.0, 1.0);
  output.color = col[vertexId];

  return output;
}
