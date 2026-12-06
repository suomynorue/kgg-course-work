#version 330 core

layout(location = 0) in vec3 vertex_position;   // точка единичной сферы

uniform mat4 view;
uniform mat4 projection;

out vec3 direction;

void main()
{
    // Точка сферы служит направлением взгляда на небо
    direction = vertex_position;
    // Из матрицы вида берется только поворот: купол всегда вокруг камеры
    gl_Position = projection * mat4(mat3(view)) * vec4(vertex_position, 1.0);
}
