#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 p;
out vec4 col;
out vec2 uv;
void main(){
    p=vertexPosition;
    col=vertexColor;
    uv=vertexTexCoord;
    gl_Position=mvp*vec4(p,1.);
}
