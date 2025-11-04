#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec3 color;

uniform float u_angle;   // 翻页角度 (0 ~ π)
// uniform float u_bend;    // 弯曲程度

out vec3 vColor;

void main() {
    float x = aPos.x;
    float y = aPos.y;
    float u_bend = 0.2;

    // 页面沿 Y 轴弯曲
    float bend = u_bend * sin(x * 3.1415); 

    // 模拟沿Y轴翻转
    float theta = u_angle;
    float rotatedX = x * cos(theta) - bend * sin(theta);
    float rotatedZ = x * sin(theta) + bend * cos(theta);

    // 简单透视缩放
    float zFactor = 1.0 / (1.0 + 0.8 * rotatedZ);

    gl_Position = vec4(rotatedX * zFactor, y * zFactor, rotatedZ, 1.0);

    // 根据深度变化给颜色变化
    vColor = vec3(0.7 + 0.3 * rotatedZ, 0.5, 1.0 - 0.5 * rotatedZ);
}

// void main(){
//     gl_Position = vec4(pos, 1.0, 1.0);
//     outColor = vec4(color, 1.0);
// }
