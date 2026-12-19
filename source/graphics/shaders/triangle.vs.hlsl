struct VertexInput {
    float2 position : POSITION;
    float3 color : COLOR;
};

struct VertexOutput {
    float4 position : SV_Position;
    float3 color : COLOR;
};

VertexOutput main(VertexInput input) {
    VertexOutput output;
    output.position = float4(input.position, 0.0f, 1.0f);
    output.color = input.color;
    
    return output;
}
