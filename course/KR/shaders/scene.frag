#version 330 core

#define MAX_NUM_LIGHTS 4
#define SUN_BIAS 0.0004
#define SPOT_BIAS 0.015

struct Material
{
    sampler2D texture;
    vec3 color;         // множитель цвета текстуры
    vec3 specular;
    float shininess;
    vec3 emission;      // собственное свечение
    float opacity;
};

struct DirLight
{
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight
{
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight
{
    vec3 position;
    vec3 direction;
    float cutOff;       // косинус внутреннего угла конуса
    float outerCutOff;  // косинус внешнего угла конуса
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct LightsInfo
{
    DirLight dirLight;
    PointLight pointLights[MAX_NUM_LIGHTS];
    SpotLight spotLights[MAX_NUM_LIGHTS];
    int numPLights;
    int numSLights;
};

// Текстуры рельефа
struct Ground
{
    sampler2D grass;
    sampler2D dryGrass;
    sampler2D soil;
    sampler2D road;
    float roadZ;        // координата оси дороги
    float roadHalf;     // половина ширины дороги
};

in vec3 normal;
in vec3 f_pos;
in vec2 TexCoord;
in float soil;
in vec4 lightPos;
in vec4 spotPos;

uniform Material material;
uniform LightsInfo lights;
uniform Ground ground;
uniform bool terrain;       // true - рисуется рельеф
uniform sampler2D shadowMap;        // глубина сцены со стороны солнца
uniform sampler2D spotShadowMap;    // глубина сцены из прожектора дрона
uniform vec3 campos;
uniform vec3 fogColor;
uniform float fogDensity;

out vec4 frag_colour;

// Цвет рельефа: смесь травы, грунта и дороги
vec3 GroundColour(vec3 norm)
{
    // Текстурные координаты берутся из положения в сцене: текстура повторяется каждые 4 метра.
    // На стенках траншеи вместо горизонтальной координаты используется высота
    vec2 uv = f_pos.xz * 0.25;
    if (norm.y < 0.6)
        uv = abs(norm.x) > abs(norm.z) ? f_pos.zy * 0.25 : f_pos.xy * 0.25;

    // Каждая текстура берется в двух масштабах, чтобы повторение рисунка не бросалось в глаза
    vec3 grass = 0.5 * (texture(ground.grass, uv).rgb + texture(ground.grass, uv * 0.27).rgb);
    vec3 dryGrass = 0.27 * (texture(ground.dryGrass, uv).rgb + texture(ground.dryGrass, uv * 0.27).rgb);

    // Крупные пятна сухой травы: картой пятен служит та же текстура травы с очень мелким масштабом
    float patches = texture(ground.grass, f_pos.xz * 0.009).g;
    vec3 colour = mix(grass, dryGrass, 0.8 * smoothstep(0.20, 0.29, patches));

    vec3 earth = 0.7 * texture(ground.soil, uv).rgb;
    colour = mix(colour, earth, soil);

    // Дорога идет вдоль оси X с небольшими изгибами, колеи текстуры направлены вдоль нее
    float side = abs(f_pos.z - ground.roadZ + 0.8 * sin(f_pos.x * 0.07));
    float roadWeight = 1.0 - smoothstep(ground.roadHalf - 1.2, ground.roadHalf + 0.8, side);
    vec3 mud = mix(texture(ground.road, f_pos.zx * 0.2).rgb, earth, 0.45);
    colour = mix(colour, mud, roadWeight * (1.0 - soil));
    return colour;
}

// Доля света источника, доходящего до фрагмента: 1 - освещен, 0 - в тени.
// map - карта теней источника, position - положение фрагмента на ней, bias - смещение глубины
float Lit(sampler2D map, vec4 position, float bias)
{
    // Положение фрагмента на карте теней: из диапазона [-1, 1] в [0, 1]
    vec3 p = position.xyz / position.w * 0.5 + 0.5;
    if (p.z > 1.0)
        return 1.0;

    // Фрагмент в тени, если он дальше от источника, чем записанная в карте ближайшая поверхность.
    // Проверка в девяти соседних точках карты смягчает край тени
    vec2 texel = 1.0 / vec2(textureSize(map, 0));
    float lit = 0.0;
    for (int x=-1; x<=1; x++)
        for (int y=-1; y<=1; y++)
            lit += p.z - bias > texture(map, p.xy + vec2(x, y) * texel).r ? 0.0 : 1.0;
    return lit / 9.0;
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 colour)
{
    vec3 lightDir = normalize(-light.direction);
    // Диффузный коэффициент
    float diff = max(dot(normal, lightDir), 0.0);
    // Зеркальный коэффициент
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    vec3 ambient = light.ambient * colour;
    vec3 diffuse = light.diffuse * diff * colour;
    vec3 specular = light.specular * spec * material.specular;
    // В тени остается только фоновая часть
    return ambient + (diffuse + specular) * Lit(shadowMap, lightPos, SUN_BIAS);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 colour)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    // Затухание
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = light.ambient * colour;
    vec3 diffuse = light.diffuse * diff * colour;
    vec3 specular = light.specular * spec * material.specular;
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 colour)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // Косинус угла между осью конуса и направлением на фрагмент
    float theta = dot(lightDir, normalize(-light.direction));
    // Между внутренним и внешним углами свет плавно затухает
    float intensity = clamp((theta - light.outerCutOff) / (light.cutOff - light.outerCutOff), 0.0, 1.0);
    if (intensity == 0.0)
        return light.ambient * colour;      // фрагмент вне конуса: дальше считать нечего

    // Тень от прожектора дрона. У перспективной проекции глубина меняется с расстоянием неравномерно,
    // поэтому смещение уменьшается пропорционально квадрату расстояния до источника
    float lit = Lit(spotShadowMap, spotPos, SPOT_BIAS / (spotPos.w * spotPos.w));

    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = light.ambient * colour;
    vec3 diffuse = light.diffuse * diff * colour;
    vec3 specular = light.specular * spec * material.specular;
    return ambient + (diffuse + specular) * attenuation * intensity * lit;
}

void main()
{
    // После интерполяции длина нормали отличается от единицы
    vec3 norm = normalize(normal);
    vec3 viewDir = normalize(campos - f_pos);

    // Текстура заменяет фоновый и диффузный цвета материала
    vec3 colour;
    if (terrain)
        colour = GroundColour(norm);
    else
        colour = material.color * vec3(texture(material.texture, TexCoord));

    vec3 result = CalcDirLight(lights.dirLight, norm, viewDir, colour);

    for (int i=0; i<lights.numPLights; i++)
        result += CalcPointLight(lights.pointLights[i], norm, f_pos, viewDir, colour);

    for (int i=0; i<lights.numSLights; i++)
        result += CalcSpotLight(lights.spotLights[i], norm, f_pos, viewDir, colour);

    result += material.emission;

    // Дымка: чем дальше фрагмент от камеры, тем ближе его цвет к цвету неба у горизонта
    float fog = 1.0 - exp(-fogDensity * length(campos - f_pos));
    result = mix(result, fogColor, fog);

    frag_colour = vec4(result, material.opacity);
}
