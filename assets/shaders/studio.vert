in vec2 Position;
in vec2 TexCoord;
in vec4 Color;
out vec2 uv;
out vec4 tint;
uniform vec2 viewport;
void main(){
    vec2 p=Position/viewport*2.0-1.0;
    gl_Position=vec4(p.x,-p.y,0.0,1.0);
    uv=TexCoord; tint=Color;
}
