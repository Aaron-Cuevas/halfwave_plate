// main.cpp (fix: máscaras bien formadas, nada de smoothstep invertido)
#define GL_SILENCE_DEPRECATION
#define GLFW_INCLUDE_NONE
#include <OpenGL/gl3.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>

static float g_theta = 0.0f; // radianes

// Triángulo de pantalla completa
static const char* VS_SRC = R"(#version 330 core
const vec2 POS[3] = vec2[3](vec2(-1.0,-1.0), vec2(3.0,-1.0), vec2(-1.0,3.0));
out vec2 uv;
void main() {
    gl_Position = vec4(POS[gl_VertexID], 0.0, 1.0);
    uv = gl_Position.xy * 0.5 + 0.5; // [0,1]^2
}
)";

static const char* FS_SRC = R"(#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform float theta;   // eje rápido (rad)
uniform vec2  Ein;     // Jones de entrada
uniform float gain;

// --- Óptica ---
mat2 J_halfwave(float th){
    float c2 = cos(2.0*th), s2 = sin(2.0*th);
    return mat2(c2, -s2, -s2, -c2);
}

// --- Utilerías de dibujo (firmes y sin bugs) ---
float sdSegment(vec2 p, vec2 a, vec2 b){
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa,ba)/dot(ba,ba), 0.0, 1.0);
    return length(pa - ba*h);
}

float lineMask(vec2 p, vec2 a, vec2 b, float halfWidth){
    float d = sdSegment(p,a,b);
    float w = halfWidth;
    // 1 en el interior de la línea, 0 fuera
    return 1.0 - smoothstep(w, w + 1.5*fwidth(d), d);
}

float ringMask(vec2 p, float R, float halfWidth){
    float d = abs(length(p) - R);
    float w = halfWidth;
    return 1.0 - smoothstep(w, w + 1.5*fwidth(d), d);
}

mat2 rot(float a){ float c=cos(a), s=sin(a); return mat2(c,-s,s,c); }

vec3 hsv2rgb(vec3 c){
    vec3 p = abs(fract(c.xxx + vec3(0.0, 0.6666667, 0.3333333))*6.0 - 3.0);
    vec3 rgb = clamp(p - 1.0, 0.0, 1.0);
    return c.z * mix(vec3(1.0), rgb, c.y);
}

void main(){
    // Salida Jones ideal
    vec2 Eout = J_halfwave(theta) * Ein;
    float I = dot(Eout, Eout);                  // ~1
    float phi = atan(Eout.y, Eout.x);           // ángulo de polarización

    // Fondo coloreado por dirección de polarización
    float hue = (phi + 3.14159265) / (2.0*3.14159265);
    vec3 base = hsv2rgb(vec3(hue, 0.85, clamp(gain*I, 0.0, 1.0)));

    // Coordenadas centradas
    vec2 p = (uv - 0.5) * 2.0;

    // Guías y flecha
    float axes = max(lineMask(p, vec2(-0.85,0.0), vec2(0.85,0.0), 0.004),
                     lineMask(p, vec2(0.0,-0.85), vec2(0.0,0.85), 0.004));

    float ring = ringMask(p, 0.75, 0.004);

    vec2 q = rot(-phi) * p; // orienta la flecha
    float shaft = lineMask(q, vec2(-0.55,0.0), vec2(0.55,0.0), 0.012);
    float head1 = lineMask(q, vec2(0.35,0.0), vec2(0.55, 0.12), 0.012);
    float head2 = lineMask(q, vec2(0.35,0.0), vec2(0.55,-0.12), 0.012);
    float arrow = max(shaft, max(head1, head2));

    // Composición final
    vec3 color = base;
    color = mix(color, vec3(0.22), axes);   // ejes oscuros
    color = mix(color, vec3(0.95), ring);   // anillo claro
    color = mix(color, vec3(1.0), arrow);   // flecha blanca

    FragColor = vec4(color, 1.0);
}
)";

// --- utilidades de compilación ---
static GLuint makeShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok=0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){
        char log[4096]; GLsizei n=0;
        glGetShaderInfoLog(s, 4096, &n, log);
        fprintf(stderr, "Shader error:\n%.*s\n", n, log);
    }
    return s;
}
static GLuint makeProgram(const char* vs, const char* fs){
    GLuint v = makeShader(GL_VERTEX_SHADER,   vs);
    GLuint f = makeShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    GLint ok=0; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if(!ok){
        char log[4096]; GLsizei n=0;
        glGetProgramInfoLog(p, 4096, &n, log);
        fprintf(stderr, "Link error:\n%.*s\n", n, log);
    }
    return p;
}

static void key_cb(GLFWwindow* w, int key, int, int action, int){
    if(action==GLFW_PRESS || action==GLFW_REPEAT){
        const float deg = 3.14159265358979323846f/180.0f;
        if(key==GLFW_KEY_RIGHT) g_theta += 1.0f*deg;
        if(key==GLFW_KEY_LEFT ) g_theta -= 1.0f*deg;
        if(key==GLFW_KEY_UP   ) g_theta += 10.0f*deg;
        if(key==GLFW_KEY_DOWN ) g_theta -= 10.0f*deg;
        if(key==GLFW_KEY_R    ) g_theta  = 0.0f;
        if(key==GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, 1);
    }
}

int main(){
    if(!glfwInit()){ fprintf(stderr,"GLFW init failed\n"); return 1; }
#ifdef __APPLE__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
#endif
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* win = glfwCreateWindow(800, 600, "Half-wave plate (Jones)", nullptr, nullptr);
    if(!win){ fprintf(stderr,"Window failed\n"); glfwTerminate(); return 1; }
    glfwMakeContextCurrent(win);
    glfwSetKeyCallback(win, key_cb);
    glfwSwapInterval(1);

    GLuint prog = makeProgram(VS_SRC, FS_SRC);
    GLuint vao=0; glGenVertexArrays(1, &vao); glBindVertexArray(vao);

    GLint uTheta = glGetUniformLocation(prog, "theta");
    GLint uEin   = glGetUniformLocation(prog, "Ein");
    GLint uGain  = glGetUniformLocation(prog, "gain");

    glUseProgram(prog);
    glUniform2f(uEin, 0.0f, 1.0f); // entrada vertical
    glUniform1f(uGain, 1.0f);

    while(!glfwWindowShouldClose(win)){
        int w,h; glfwGetFramebufferSize(win,&w,&h);
        glViewport(0,0,w,h);
        glClearColor(0.05f,0.05f,0.06f,1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        char title[128];
        float deg = g_theta*180.0f/3.14159265358979323846f;
        snprintf(title, sizeof(title), "Half-wave plate | θ=%.1f° | 2θ=%.1f°", deg, 2.0f*deg);
        glfwSetWindowTitle(win, title);

        glUseProgram(prog);
        glUniform1f(uTheta, g_theta);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(win);
        glfwPollEvents();
    }
    glDeleteVertexArrays(1,&vao);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}
