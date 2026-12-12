#define IN [[__minimazer_skip]] [[__glsl_in]]
#define UNIFORM [[__minimazer_skip]] [[__glsl_uniform]]
#define OUT [[__minimazer_skip]] [[__glsl_out]]

float random(vec2 st) {
    return fract(sin(dot(st.xy, vec2(12.9898, 78.233))) * 43758.5453123);
}

float random(float x) {
    return fract(sin(x) * float(10000));
}