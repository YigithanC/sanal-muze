#version 330 core
in vec2 uv;
out vec4 FragColor;
uniform sampler2D fontTex;
uniform vec4 col;
void main(){
    float a = texture(fontTex, uv).r;
    FragColor = vec4(col.rgb, col.a * a);
}
