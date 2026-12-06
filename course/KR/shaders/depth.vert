#version 330 core

layout(location = 0) in vec3 vertex_position;   // координаты вершины

uniform mat4 model;
uniform mat4 lightSpace;    // вид и проекция со стороны солнца
uniform float sway;         // размах качания на ветру
uniform float time;

void main()
{
    // Деревья качаются так же, как в основном шейдере, иначе тень отставала бы от веток
    vec3 position = vertex_position;
    float phase = time * 1.3 + model[3].x * 0.3 + model[3].z * 0.2;
    float bend = sway * position.y * position.y * 0.0012;
    position.xz += bend * vec2(sin(phase), 0.6 * sin(phase * 1.31 + 1.0));

    gl_Position = lightSpace * model * vec4(position, 1.0);
}
