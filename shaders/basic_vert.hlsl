[[vk::binding(0, 0)]]
cbuffer something {
  float time;
};

struct vs_in {
  [[vk::location(0)]]
  float2 position : TEXCOORD0;
  [[vk::location(1)]]
  float3 color : COLOR0;
};

struct vs_out {
  float4 position : SV_Position;
  float3 color : COLOR0;
};

vs_out main(vs_in input, uint vertexId : SV_VertexID) {
  vs_out output;

  output.position = float4(input.position * time, 0.0, 1.0);
  output.color = input.color;

  return output;
}
