#version 330 core
// FONTE: Modelo de iluminacao Blinn-Phong baseado nas aulas de INF01047 (INF/UFRGS).
in vec3 vWorldPos;
in vec3 vWorldNormal;
in vec2 vUV;
in vec3 vObjectPos;
in vec3 vObjectNormal;
out vec4 FragColor;
uniform vec3 uColor;
uniform vec3 uSunDirection;
uniform vec3 uCameraPosition;
uniform sampler2D uTexture;
uniform float uTile;
// Caixas texturizadas: uTile e repeticoes por metro e o UV vem do tamanho da face.
uniform bool uBoxUV;
uniform vec3 uObjectScale;

vec2 boxUV() {
    // Projecao planar pela face: coordenadas do objeto escaladas pelo tamanho real
    // da caixa, para a imagem manter a proporcao em qualquer face.
    vec3 p = vObjectPos * uObjectScale;
    vec3 a = abs(vObjectNormal);
    if (a.y > .6) return p.xz;
    if (a.z > .6) return p.xy;
    return p.zy;
}

uniform int uSmoke;
uniform float uAlpha;
uniform float uTime;

void main() {
    if (uSmoke == 1) {
        vec2 uv = vUV;
        float wave = sin(uv.y * 10.0 - uTime * 4.5) * 0.055 * (0.3 + uv.y);
        uv.x = clamp(uv.x + wave, 0.0, 1.0);
        vec4 texel = texture(uTexture, uv);
        if (texel.a < 0.5) discard;
        FragColor = vec4(texel.rgb * uColor, uAlpha);
        return;
    }
    if (uSmoke == 2) {
        // Aura Chad: disco horizontal de radar (raio 5 m), ondas nascendo no eixo (r=0) ate r=1.
        vec2 p = vUV * 2.0 - 1.0;
        float r = length(p);
        if (r > 1.0) discard;
        float centerFade = smoothstep(0.02, 0.09, r);
        // 5 ondas concentricas expandindo continuamente do eixo do Chad ate a borda de 5 m.
        float wavePhase = fract(r * 5.0 - uTime * 0.95);
        float ring = smoothstep(0.76, 0.93, wavePhase) * (1.0 - smoothstep(0.95, 1.0, wavePhase));
        float trail = pow(wavePhase, 4.5) * 0.35;
        // Borda externa nitida delimitando exatamente os 5 metros.
        float outerBorder = smoothstep(0.965, 0.988, r);
        float texMod = 0.88 + 0.12 * texture(uTexture, vUV * 6.0).r;
        float baseFill = 0.10 * (1.0 - r * 0.35);
        float glow = clamp((baseFill + (ring * 0.92 + trail) * centerFade + outerBorder * 0.95) * texMod, 0.0, 1.0);
        vec3 col = mix(uColor, vec3(0.78, 1.0, 0.78), clamp(ring * 0.65 + outerBorder * 0.75, 0.0, 1.0));
        float alpha = clamp(uAlpha * (0.14 + glow * 0.86), 0.0, 0.78);
        FragColor = vec4(col, alpha);
        return;
    }

    vec3 n=normalize(vWorldNormal);
    vec3 l=normalize(uSunDirection);
    vec3 v=normalize(uCameraPosition-vWorldPos);
    vec2 uv=(uBoxUV?boxUV():vUV)*uTile;
    // Every object samples a 2D texture (its own image, a color atlas or data/detalhe.png).
    vec3 tex=texture(uTexture,uv).rgb;

    // Blinn-Phong: ambiente + difusa (Lambert) + especular com o half-vector.
    vec3 ambient=vec3(.23,.26,.32);
    float diffuse=max(dot(n,l),0.0);
    vec3 h=normalize(l+v);
    float specular=diffuse>0.0?pow(max(dot(n,h),0.0),24.0):0.0;
    vec3 light=ambient+vec3(.58,.58,.50)*diffuse;
    // Local emergency lamp pools, giving the concrete/brick passage a sci-fi look.
    float redLamp=(.5+.5*cos(vWorldPos.z*1.22))*exp(-abs(abs(vWorldPos.x)-8.6)*.40);
    light+=vec3(.29,.025,.018)*redLamp;
    vec3 result=uColor*tex*light+vec3(.30,.29,.25)*specular;

    float d=length(vWorldPos-uCameraPosition);
    float fog=clamp((d-10.0)/40.0,0.0,.83);
    result=mix(result,vec3(.080,.098,.123),fog);
    result=floor(result*26.0)/26.0;
    FragColor=vec4(pow(max(result,vec3(0.0)),vec3(1.0/2.2)),uAlpha);
}
