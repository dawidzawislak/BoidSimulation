#shader vertex
#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Projection;

out vec3 FragPos;   
out vec3 Normal;    

void main()
{
    vec4 worldPos = u_Model * vec4(position, 1.0);
    FragPos = worldPos.xyz;
    
    Normal = mat3(transpose(inverse(u_Model))) * normal;

    gl_Position = u_Projection * u_View * worldPos;
}

#shader fragment
#version 330 core

in vec3 FragPos;
in vec3 Normal;

out vec4 color;

uniform vec3 u_LightPos;
uniform vec4 u_Color;

void main()
{
    vec3 lightDir = normalize(u_LightPos - FragPos);

    float diff = max(dot(normalize(Normal), lightDir), 0.0);

    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * vec3(1.0);

    vec3 result = (ambient + diff) * u_Color.xyz;

    color = vec4(result, u_Color.a);
}