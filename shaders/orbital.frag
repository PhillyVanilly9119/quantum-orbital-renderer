#version 330 core

out vec4 FragColor;
in vec2 Uv;

uniform float iTime;
uniform vec3 iResolution;
uniform vec3 iCameraPos;
uniform vec3 iCameraDir;
uniform vec3 iCameraUp;

uniform int n;
uniform int l;
uniform int m;
uniform float uRMax;

const float PI = 3.14159265359;

float factorial(int k) {
    float res = 1.0;
    for (int i = 2; i <= k; i++) res *= float(i);
    return res;
}

// Associated Legendre P_l^|m|(x)
float legendre(int l, int m, float x) {
    float pmm = 1.0;
    if (m > 0) {
        float somx2 = sqrt((1.0 - x) * (1.0 + x));
        float fact = 1.0;
        for (int i = 1; i <= m; i++) {
            pmm *= -fact * somx2;
            fact += 2.0;
        }
    }
    if (l == m) return pmm;
    
    float pmmp1 = x * (2.0 * float(m) + 1.0) * pmm;
    if (l == m + 1) return pmmp1;
    
    float pll = 0.0;
    for (int ll = m + 2; ll <= l; ll++) {
        pll = ((2.0 * float(ll) - 1.0) * x * pmmp1 - (float(ll + m) - 1.0) * pmm) / (float(ll - m));
        pmm = pmmp1;
        pmmp1 = pll;
    }
    return pmmp1;
}

// Laguerre L_n^k(x)
float laguerre(int n, int k, float x) {
    if (n < 0) return 0.0; // Should not happen for valid n,l
    if (n == 0) return 1.0;
    float Lk_0 = 1.0; 
    float Lk_1 = 1.0 + float(k) - x; 
    
    if (n == 1) return Lk_1;
    
    float Lk_curr = 0.0;
    for (int i = 2; i <= n; i++) {
        Lk_curr = ((2.0 * float(i) + float(k) - 1.0 - x) * Lk_1 - (float(i) + float(k) - 1.0) * Lk_0) / float(i);
        Lk_0 = Lk_1;
        Lk_1 = Lk_curr;
    }
    return Lk_curr;
}

// Real Spherical Harmonic
float sphericalHarmonic(int l, int m, float theta, float phi) {
    int absM = abs(m);
    // N^2 normalization
    // C++ std::sph_legendre includes normalization? No, usually separate.
    // Physics definition: Y_lm needs sqrt((2l+1)/(4pi) * (l-m)!/(l+m)!)
    float prefactor = (2.0 * float(l) + 1.0) / (4.0 * PI);
    float factRatio = factorial(l - absM) / factorial(l + absM);
    float N = sqrt(prefactor * factRatio);
    
    float P = legendre(l, absM, cos(theta));
    
    float Y = N * P;
    
    if (m == 0) return Y;
    else if (m > 0) return sqrt(2.0) * Y * cos(float(m) * phi);
    else return sqrt(2.0) * Y * sin(float(absM) * phi);
}

// Returns Density (probability)
float getPsiSq(vec3 pos) {
    float r = length(pos);
    if (r < 0.01) return 0.0; // Avoid singularity
    
    // Convert to spherical
    // acos is in [0, pi], from z axis
    float theta = acos(pos.z / r); 
    // atan is in [-pi, pi], from x axis
    float phi = atan(pos.y, pos.x);
    
    // Radial
    float rho = 2.0 * r / float(n);
    float normDist = factorial(n - l - 1) / (2.0 * float(n) * factorial(n + l));
    float N_r = sqrt( pow(2.0 / float(n), 3.0) * normDist );
    
    float L = laguerre(n - l - 1, 2 * l + 1, rho);
    float R = N_r * exp(-rho / 2.0) * pow(rho, float(l)) * L;
    
    // Angular
    float Y = sphericalHarmonic(l, m, theta, phi);
    
    float psi = R * Y;
    return psi * psi;
}

void main() {
    // Coordinate Setup
    vec2 uv = Uv; // -1 to 1 from Vertex Shader?
    // Wait, shader passed position.xy which is -1 to 1.
    // Correct.
    
    float aspect = iResolution.x / iResolution.y;
    vec2 p = uv; 
    p.x *= aspect;
    
    // Camera Basis
    vec3 w = normalize(iCameraDir);
    vec3 up = normalize(iCameraUp); // (0,1,0)
    vec3 u = normalize(cross(w, up));
    vec3 v = normalize(cross(u, w));
    
    vec3 ro = iCameraPos;
    float fovScale = tan(radians(45.0) / 2.0); // FOV 45
    vec3 rd = normalize(p.x * u * fovScale + p.y * v * fovScale + w);
    
    // Raymarch
    // Step size depends on n. Larger orbitals need larger steps but same number of steps covers bigger area?
    // Or just fixed steps.
    // Box intersection to optimize?
    // box size: 10 * n^2 (approx). passed as uRMax
    float maxDist = uRMax; 
    
    float t = 0.0;
    vec3 col = vec3(0.0);
    float T = 1.0; // Transmittance
    
    int steps = 120;
    float dt = maxDist / float(steps); // Dynamic step size based on n
    
    // Jitter start
    t += fract(sin(dot(uv, vec2(12.9898, 78.233))) * 43758.5453) * dt;

    // Density Integration
    vec3 cloudColor = vec3(0.1, 0.4, 1.0); // Blue
    if (l == 1) cloudColor = vec3(1.0, 0.4, 0.1); // P orbitals Orange
    if (l == 2) cloudColor = vec3(0.2, 1.0, 0.2); // D orbitals Green
    
    // Brightness compensation for high n (density spreads out)
    float brightness = pow(float(n), 3.0) * 10.0;
    
    for(int i=0; i<steps; i++) {
        vec3 pos = ro + rd * t;
        if(length(pos) > maxDist) break;
        
        float dens = getPsiSq(pos);
        
        // Intensity mapping
        float sampleDens = dens * brightness;
        
        if(sampleDens > 0.001) {
            float alpha = sampleDens * dt; // Beer's Law approx for small alpha
            // Better: alpha = 1.0 - exp(-sampleDens * dt);
            
            // Accumulate
            // Front-to-back compositing
            // col = col + T * alpha * color
            // T = T * (1 - alpha)
             
            // Using additive-mix for "glowing" look
             col += cloudColor * sampleDens * dt * T;
             
             T *= (1.0 - alpha * 2.0); // Occulusion
             if (T < 0.01) break;
        }
        
        t += dt;
    }
    
    // Background
    col += vec3(0.02, 0.02, 0.05) * T;
    
    // Tone mapping
    col = col / (col + vec3(1.0));
    col = pow(col, vec3(1.0/2.2));
    
    FragColor = vec4(col, 1.0);
}
