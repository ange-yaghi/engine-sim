#version 410 core

uniform sampler2D layer0;
uniform sampler2D layer1;

out vec4 out_Color;

in vec4 ex_Pos;
in vec2 ex_Tex;

void main(void) {
	vec4 l0_color = texture(layer0, ex_Tex).rgba;
	vec4 l1_color = texture(layer1, ex_Tex).rgba;
	float alpha = l1_color.a;

	out_Color = alpha * l1_color + (1 - alpha) * l0_color;
}
