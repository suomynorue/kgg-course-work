#version 330 core

layout(location = 0) in vec3 vertex_position;   // координаты вершины
layout(location = 1) in vec3 vertex_weights;    // рельеф: доля грунта в первой компоненте
layout(location = 2) in vec3 vertex_normal;     // нормаль
layout(location = 3) in vec2 vertex_texture;    // текстурные координаты

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpace;    // вид и проекция со стороны солнца
uniform mat4 spotSpace;     // вид и проекция из прожектора дрона
uniform float sway;     // размах качания на ветру; 0 - объект неподвижен
uniform float time;     // время с запуска, секунды

out vec3 normal;
out vec3 f_pos;
out vec2 TexCoord;
out float soil;
out vec4 lightPos;      // положение фрагмента на карте теней солнца
out vec4 spotPos;       // положение фрагмента на карте теней прожектора

void main()
{
    // Качание деревьев: смещение растет с высотой над корнем, фаза зависит от места дерева в сцене
    vec3 position = vertex_position;
    float phase = time * 1.3 + model[3].x * 0.3 + model[3].z * 0.2;
    float bend = sway * position.y * position.y * 0.0012;
    position.xz += bend * vec2(sin(phase), 0.6 * sin(phase * 1.31 + 1.0));

    // Преобразование координат нормали с учетом матрицы модели
    normal = mat3(transpose(inverse(model))) * vertex_normal;
    // Координаты фрагмента в сцене нужны для расчета освещения и дымки
    f_pos = vec3(model * vec4(position, 1.0));
    TexCoord = vertex_texture;
    soil = vertex_weights.r;
    lightPos = lightSpace * vec4(f_pos, 1.0);
    spotPos = spotSpace * vec4(f_pos, 1.0);

    gl_Position = projection * view * vec4(f_pos, 1.0);
}
