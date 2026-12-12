#define UNIFORM [[__minimazer_skip]] [[__glsl_uniform]]
#define OUT [[__minimazer_skip]] [[__glsl_out]]

[[__minimazer_skip]] [[__glsl_layout_in(0)]] vec2 position;
[[__minimazer_skip]] [[__glsl_layout_in(1)]] vec4 color;
[[__minimazer_skip]] [[__glsl_layout_in(2)]] vec2 texCoord;
[[__minimazer_skip]] [[__glsl_layout_in(3)]] mat4 modelMat;
UNIFORM mat4 projectionMat;
UNIFORM mat4 viewMat;
OUT vec4 Color;
OUT vec2 TexCoord;
void main() {
	gl_Position = projectionMat * viewMat * modelMat * vec4(position, 0, 1);
	Color = color;
	TexCoord = texCoord;
}