#version 330 core

const float PI = 3.14159265;

in vec3 direction;

uniform sampler2D sky;      // панорама неба
uniform float turn;         // поворот панорамы вокруг вертикали, доля оборота
uniform vec3 tint;          // оттенок и яркость неба
uniform vec3 fogColor;

out vec4 frag_colour;

void main()
{
    vec3 d = normalize(direction);

    // Панорама: по горизонтали азимут, по вертикали угол возвышения
    vec2 uv = vec2(atan(d.z, d.x) / (2.0 * PI) + 0.5 + turn, asin(d.y) / PI + 0.5);
    vec3 colour = vec3(texture(sky, uv)) * tint;

    // У горизонта небо переходит в цвет дымки, в который уходит и степь
    colour = mix(fogColor, colour, smoothstep(0.0, 0.15, d.y));

    frag_colour = vec4(colour, 1.0);
}
