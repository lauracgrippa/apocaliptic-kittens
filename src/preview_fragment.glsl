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
// Material Blinn-Phong do objeto: ks (intensidade especular) e q (expoente de brilho).
uniform float uKs;
uniform float uShininess;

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

    if (uSmoke == 4) {
        // Ceu apocaliptico estilo DOOM: horizonte sangue-ferrugem, nuvens tempestuosas e sol baixo.
        vec3 dir = normalize(vWorldPos - uCameraPosition);
        float h = clamp(dir.y, -0.08, 1.0);
        vec3 horizonCol = vec3(0.46, 0.14, 0.06);
        vec3 midCol     = vec3(0.20, 0.07, 0.06);
        vec3 zenithCol  = vec3(0.05, 0.03, 0.05);
        vec3 sky = mix(horizonCol, midCol, smoothstep(-0.02, 0.28, h));
        sky = mix(sky, zenithCol, smoothstep(0.22, 0.85, h));
        // Nuvens tempestuosas procedurais em movimento lento (paleta DOOM).
        float az = atan(dir.z, dir.x);
        float c1 = sin(az * 5.0 + uTime * 0.06 + dir.y * 9.0);
        float c2 = cos(az * 9.0 - uTime * 0.04 + dir.y * 14.0);
        float clouds = smoothstep(-0.15, 0.75, 0.5 * (c1 + c2)) * (1.0 - smoothstep(0.45, 0.95, h));
        sky = mix(sky, vec3(0.32, 0.10, 0.06), clouds * 0.48);
        // Halo solar apocaliptico na direcao do sol.
        float sunAmt = max(dot(dir, normalize(uSunDirection)), 0.0);
        sky += vec3(0.85, 0.36, 0.12) * pow(sunAmt, 36.0) + vec3(0.30, 0.09, 0.04) * pow(sunAmt, 6.0);
        sky = floor(sky * 26.0) / 26.0;
        FragColor = vec4(pow(max(sky, vec3(0.0)), vec3(1.0 / 2.2)), 1.0);
        return;
    }

    vec3 n=normalize(vWorldNormal);
    vec3 l=normalize(uSunDirection);
    vec3 v=normalize(uCameraPosition-vWorldPos);
    vec2 uv=(uBoxUV?boxUV():vUV)*uTile;
    // Every object samples a 2D texture (its own image, a color atlas or data/detalhe.png).
    vec4 texel=texture(uTexture,uv);
    if (uSmoke == 3 && texel.a < 0.5) discard;
    vec3 tex=texel.rgb;

    // Blinn-Phong com iluminacao apocaliptica quente (paleta DOOM de alto contraste).
    vec3 ambient=vec3(.24,.19,.18);
    float diffuse=(uSmoke == 3) ? abs(dot(n,l)) : max(dot(n,l),0.0);
    vec3 h=normalize(l+v);
    float specular=(uSmoke != 3 && diffuse>0.0)?pow(max(dot(n,h),0.0),uShininess):0.0;
    vec3 light=ambient+vec3(.70,.56,.44)*diffuse;
    // Reflexos avermelhados discretos nas galerias do Campus em ruinas.
    float redLamp=(.5+.5*cos(vWorldPos.z*.55))*exp(-abs(abs(vWorldPos.x)-6.5)*.30);
    light+=vec3(.20,.035,.018)*redLamp;
    // Cor especular = cor quente da luz (1,.79,.61) escalada pelo ks do material.
    vec3 result=uColor*tex*light+uKs*vec3(1.0,.79,.61)*specular;

    float d=length(vWorldPos-uCameraPosition);
    // Sem neblina na 3a camera ortografica top-down (y > 20 m) para manter o minimapa nitido.
    float fog=(uCameraPosition.y>20.0)?0.0:clamp((d-16.0)/56.0,0.0,.78);
    result=mix(result,vec3(.20,.085,.065),fog);
    result=floor(result*26.0)/26.0;
    FragColor=vec4(pow(max(result,vec3(0.0)),vec3(1.0/2.2)),uAlpha);
}
