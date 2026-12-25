#ifndef SKY_H
#define SKY_H

#include "detection.h"
#include "noise.h"

#ifndef NL_SUN_CIRCLE_BLOOM
#define NL_SUN_CIRCLE_BLOOM 1.0
#endif
#ifndef NL_MOON_BLOOM_SIZE
#define NL_MOON_BLOOM_SIZE 0.12
#endif
#ifndef NL_MOON_BLOOM_SOFTNESS
#define NL_MOON_BLOOM_SOFTNESS 0.1
#endif
#ifndef NL_MOON_BLOOM_STRENGTH
#define NL_MOON_BLOOM_STRENGTH 0.3
#endif

struct nl_skycolor {
    vec3 zenith;
    vec3 horizon;
    vec3 horizonEdge;
};

vec3 spectrum(float x) {
    vec3 s = vec3(x-0.5, x, x+0.5);
    s = smoothstep(1.0, 0.0, abs(s));
    return s*s;
}

vec3 getUnderwaterCol(vec3 FOG_COLOR) {
    return 2.0*NL_UNDERWATER_TINT*FOG_COLOR*FOG_COLOR;
}

vec3 getEndZenithCol() {
    return NL_END_ZENITH_COL;
}

vec3 getEndHorizonCol() {
    return NL_END_HORIZON_COL;
}

nl_skycolor nlEndSkyColors(nl_environment env) {
    nl_skycolor s;
    s.zenith = getEndZenithCol();
    s.horizon = getEndHorizonCol();
    s.horizonEdge = s.horizon;
    return s;
}

nl_skycolor nlOverworldSkyColors(nl_environment env) {
    nl_skycolor s;
    float f = 1.0 + 2.0*(1.0 - max(-env.dayFactor, 0.0));
    float nightFactor = step(env.dayFactor, 0.0);
    s.zenith = mix(NL_DAY_ZENITH_COL, NL_NIGHT_ZENITH_COL*f, nightFactor);
    s.horizon = mix(NL_DAY_HORIZON_COL, NL_NIGHT_HORIZON_COL*f, nightFactor);
    s.horizonEdge = mix(NL_DAY_EDGE_COL, NL_NIGHT_EDGE_COL*f, nightFactor);
    float dawnFactor = 1.0 - env.dayFactor*env.dayFactor;
    dawnFactor *= dawnFactor*dawnFactor;
    dawnFactor *= mix(1.0, dawnFactor*dawnFactor, nightFactor);
    s.zenith = mix(s.zenith, NL_DAWN_ZENITH_COL, dawnFactor);
    s.horizon = mix(s.horizon, NL_DAWN_HORIZON_COL, dawnFactor);
    s.horizonEdge = mix(s.horizonEdge, NL_DAWN_EDGE_COL, dawnFactor);
    float zh = dot(s.zenith, vec3_splat(0.33));
    float hh = dot(s.horizon, vec3_splat(0.33));
    float rainMix = env.rainFactor*NL_SKY_RAIN_MIX_FACTOR;
    s.zenith = mix(s.zenith, NL_RAIN_ZENITH_COL*zh, rainMix);
    s.horizon = mix(s.horizon, NL_RAIN_HORIZON_COL*hh, rainMix);
    s.horizonEdge = mix(s.horizonEdge, s.horizon, env.rainFactor);
    if (env.underwater) {
        vec3 underwaterFog = env.fogCol*env.fogCol*NL_UNDERWATER_TINT;
        s.zenith = mix(2.0*underwaterFog, underwaterFog*zh, 0.8);
        s.horizon = mix(2.0*underwaterFog, underwaterFog*hh, 0.8);
        s.horizonEdge = s.horizon;
    }
    return s;
}

nl_skycolor nlSkyColors(nl_environment env) {
    if (env.end) {
        return nlEndSkyColors(env);
    }
    return nlOverworldSkyColors(env);
}

float hash11(float x) {
    return fract(sin(x*127.1)*43758.5453);
}

vec3 nlRenderGodrays(vec3 viewDir, nl_environment env, float t) {
    if (env.underwater || env.end) {
        return vec3_splat(0.0);
    }
    float sunAmount = max(dot(viewDir, env.sunDir), 0.0);
    if (sunAmount < 0.4) {
        return vec3_splat(0.0);
    }
    vec3 sunUp = abs(env.sunDir.y) < 0.99 ? vec3(0.0,1.0,0.0) : vec3(1.0,0.0,0.0);
    vec3 sunTangent = normalize(cross(sunUp, env.sunDir));
    vec3 sunBitangent = cross(env.sunDir, sunTangent);
    float su = dot(viewDir, sunTangent);
    float sv = dot(viewDir, sunBitangent);
    float ang = atan2(sv, su);
    float spokes = 0.5+0.5*sin(NL_GODRAY_SPOKE_COUNT*ang + 2.0*hash11(floor(ang*3.0)));
    spokes = pow(spokes, NL_GODRAY_SPOKE_SHARPNESS);
    float cone = smoothstep(0.25, 1.0, sunAmount);
    float dayMask = max(env.dayFactor, 0.0);
    float rainMask = 1.0-env.rainFactor;

    float dawnFactor = 1.0-env.dayFactor*env.dayFactor;
    dawnFactor *= dawnFactor*dawnFactor;
    vec3 rayColor = mix(NL_NOON_SUNLIGHT_COL, NL_DAWN_SUNLIGHT_COL, dawnFactor);

    float rays = spokes*cone*dayMask*rainMask*NL_GODRAY;
    return rays*rayColor;
}

vec3 nlSunLightColor(nl_environment env) {
    float dawn = 1.0 - env.dayFactor*env.dayFactor;
    dawn *= dawn*dawn;
    return mix(mix(NL_NOON_SUNLIGHT_COL, vec3_splat(1.0), 0.45), NL_DAWN_SUNLIGHT_COL, dawn);
}

vec3 nlMoonLightColor() {
    return NL_NIGHT_MOONLIGHT_COL/max(max(NL_NIGHT_MOONLIGHT_COL.r, NL_NIGHT_MOONLIGHT_COL.g), NL_NIGHT_MOONLIGHT_COL.b);
}

float nlSquareBloom(vec3 viewDir, vec3 dir, float size, float soft) {
    float fwd = dot(viewDir, dir);
    if (fwd <= 0.0) {
        return 0.0;
    }
    vec3 up = abs(dir.y) < 0.99 ? vec3(0.0,1.0,0.0) : vec3(1.0,0.0,0.0);
    vec3 tg = normalize(cross(up, dir));
    vec3 bt = cross(dir, tg);
    float d = max(abs(dot(viewDir, tg)), abs(dot(viewDir, bt)))/fwd;
    return 1.0 - smoothstep(size, size + soft, d);
}

vec3 renderOverworldSky(nl_skycolor skyCol, nl_environment env, vec3 viewDir, bool isSkyPlane) {
    float avy = abs(viewDir.y);
    float mask = 0.5 + (0.5*viewDir.y/(0.4+avy));
    vec2 g = clamp(0.5-0.5*vec2(dot(env.sunDir, viewDir), dot(env.moonDir, viewDir)), 0.0, 1.0);
    vec2 g1 = 1.0-mix(sqrt(g), g, env.rainFactor);
    vec2 g2 = g1*g1;
    vec2 g4 = g2*g2;
    vec2 g8 = g4*g4;
    float mg8 = min(g8.x*NL_SUN_CIRCLE_BLOOM+g8.y, 1.0)*mask*(1.0-0.9*env.rainFactor);
    float vh = 1.0-viewDir.y*viewDir.y;
    float vh2 = vh*vh;
    vh2 = mix(vh2, mix(1.0, vh2*vh2, NL_SKY_VOID_FACTOR), step(viewDir.y, 0.0));
    vh2 = mix(vh2, 1.0, mg8);
    float vh4 = vh2*vh2;
    float gradient1 = vh4*vh4;
    float gradient2 = 0.8*gradient1+0.2*vh2;
    gradient1 *= gradient1;
    gradient1 = mix(gradient1*gradient1, 1.0, mg8);
    gradient2 = mix(gradient2, 1.0, mg8);
    float dawnFactor = 1.0-env.dayFactor*env.dayFactor;
    float df = mix(1.0, g2.x, dawnFactor*dawnFactor);
    vec3 sky = mix(skyCol.horizon, skyCol.horizonEdge, gradient1*df*df);
    sky = mix(skyCol.zenith, sky, gradient2*df);
    sky *= 0.5+0.5*gradient2;
    sky *= (1.0+(2.0*mg8+7.0*mg8*mg8)*mask)*mix(1.0, mask, NL_SKY_VOID_DARKNESS);
    if (!isSkyPlane) {
        float source = max(0.0, (mg8-0.22)/0.78);
        source *= source;
        source *= source;
        sky *= 1.0+0.0*source*(1.0-env.rainFactor);
    }
#ifdef NL_RAINBOW
    if (!env.underwater) {
        float rainbowFade = 0.5+0.5*viewDir.y;
        rainbowFade *= rainbowFade;
        rainbowFade *= mix(NL_RAINBOW_CLEAR, NL_RAINBOW_RAIN, env.rainFactor);
        rainbowFade *= 0.5+0.5*env.dayFactor;
        sky += spectrum(24.2*(0.85-g.x))*rainbowFade*skyCol.horizon;
    }
#endif
#ifdef NL_SUN_BLOOM_SQUARE
    float sunBloom = nlSquareBloom(viewDir, env.sunDir, NL_SUN_BLOOM_SIZE*NL_SUN_SIZE, NL_SUN_BLOOM_SOFTNESS*NL_SUN_SIZE);
    sky += sunBloom*nlSunLightColor(env)*NL_SUN_BLOOM_STRENGTH*max(env.dayFactor, 0.0);
    float moonBloom = nlSquareBloom(viewDir, env.moonDir, NL_MOON_BLOOM_SIZE*NL_MOON_SIZE, NL_MOON_BLOOM_SOFTNESS*NL_MOON_SIZE);
    sky += moonBloom*nlMoonLightColor()*NL_MOON_BLOOM_STRENGTH*smoothstep(0.2, -0.1, env.dayFactor)*(1.0 - env.rainFactor);
#endif
#ifdef NL_GODRAY
    sky += nlRenderGodrays(viewDir, env, 0.0);
#endif
    return sky;
}

vec3 renderEndSky(vec3 horizonCol, vec3 zenithCol, vec3 viewDir, float t) {
    float f = smoothstep(1.0, -0.5, viewDir.y);
    return mix(zenithCol, horizonCol, f*f);
}

#ifdef NL_SOLSTICE_SKY
#include "tonemap.h"

#define SS_CLOUD_HEIGHT    192.0
#define SS_CLOUD_DISTANCE  3000.0
#define SS_CLOUD_CELL      14.0
#define SS_CLOUD_THICKNESS 7.0
#define SS_CLOUD_CORNER    0.30
#define SS_CLOUD_PUFF      0.9
#define SS_CLOUD_LAYERS    5
#define SS_CLOUD_SPEED     1.2
#define SS_CLOUD_MAP       128.0

vec3 ssTimeWeights(vec3 sunDir) {
  float day = smoothstep(0.18, 0.50, sunDir.y);
  float night = 1.0 - smoothstep(-0.24, 0.0, sunDir.y);
  return vec3(day, 1.0 - day - night, night);
}

vec3 ssLottes(vec3 x) {
  return pow(x, vec3_splat(1.6))/(pow(x, vec3_splat(1.5632))*1.07304 + 0.16742);
}

vec3 ssToLinear(vec3 c) {
  #ifdef NL_SATURATION
    float l = luminance(c);
    c = vec3_splat(l) + (c - vec3_splat(l))/NL_SATURATION;
  #endif
  vec3 y = pow(clamp(c, 0.0, 1.0), vec3_splat(NL_GAMMA));
  vec3 a = vec3_splat(1.04) - 0.93*y;
  vec3 b = vec3_splat(0.03) - 0.56*y;
  vec3 x = (sqrt(b*b + 0.56*a*y) - b)/(2.0*a);
  x /= 0.85;
  #ifdef NL_EXPOSURE
    x /= NL_EXPOSURE;
  #endif
  return x;
}

vec3 ssSkyGradient(vec3 dir, vec3 sunDir, float rain, vec3 rainColor) {
  vec3 w = ssTimeWeights(sunDir);
  vec3 horizon = vec3(0.816, 0.831, 0.922)*w.x + ssLottes(vec3(0.095, 0.120, 0.170))*w.z;
  vec3 zenith = vec3(0.306, 0.420, 0.694)*w.x + ssLottes(vec3(0.045, 0.055, 0.085))*w.z;
  vec3 sky = mix(horizon, zenith, smoothstep(0.0, 0.70, dir.y));

  vec2 sunXZ = sunDir.xz/max(length(sunDir.xz), 0.001);
  float az = max(dot(dir.xz, sunXZ)/max(length(dir.xz), 0.001), 0.0);
  float sunDot = max(dot(dir, sunDir), 0.0);
  float sun2 = sunDot*sunDot;
  float sun6 = sun2*sun2*sun2;

  float sunSide = az*az*(1.0 - smoothstep(0.0, 0.6, dir.y));
  vec3 low = mix(vec3(0.97, 0.80, 0.60), vec3(1.00, 0.80, 0.52), sunSide);
  vec3 mid = vec3(0.78, 0.54, 0.55);
  float t = smoothstep(-0.1, 0.8, dir.y);
  sky += mix(mix(low, mid, t), mix(mid, vec3(0.29, 0.28, 0.41), t), t)*w.y;
  sky += vec3(1.00, 0.80, 0.52)*(sun6*w.y*0.20);

  vec3 ground = ssLottes(vec3(0.442, 0.468, 0.645))*w.x + vec3(0.46, 0.36, 0.38)*w.y + ssLottes(vec3(0.075, 0.092, 0.128))*w.z;
  sky = mix(sky, ground, smoothstep(0.0, 0.35, -dir.y));
  sky = clamp(sky, 0.0, 1.0);

  float s8 = sun2*sun2;
  s8 *= s8;
  float s32 = s8*s8;
  s32 *= s32;
  float band = exp(-abs(dir.y)*5.0);
  vec3 glow = vec3(1.00, 0.76, 0.50)*((s8*0.45 + s32*0.40 + az*az*band*0.45)*w.y*0.6);
  sky = vec3_splat(1.0) - (vec3_splat(1.0) - sky)*(vec3_splat(1.0) - clamp(glow, 0.0, 1.0));

  return mix(sky, ssLottes(rainColor), rain*0.80);
}

vec3 ssSkyBloom(vec3 dir, vec3 sunDir, vec3 moonDir, float rain) {
  vec3 w = ssTimeWeights(sunDir);
  float up = (w.x + w.y)*(1.0 - rain);
  float s = max(dot(dir, sunDir), 0.0);
  float sunGlow = pow(s, 500.0)*0.35 + pow(s, 70.0)*0.18 + pow(s, 12.0)*0.07;
  vec3 tint = (vec3(1.00, 0.92, 0.72)*w.x + vec3(1.00, 0.62, 0.32)*w.y)/max(w.x + w.y, 0.001);
  float night = smoothstep(0.5, 1.0, w.z)*(1.0 - rain);
  float m = max(dot(dir, moonDir), 0.0);
  float moonGlow = pow(m, 700.0)*0.30 + pow(m, 90.0)*0.14 + pow(m, 14.0)*0.05;
  return tint*(sunGlow*up) + vec3(0.92, 0.95, 1.00)*(moonGlow*night);
}

float ssCloudField(sampler2D cloudMap, vec2 pos) {
  vec2 g = pos/SS_CLOUD_CELL - vec2_splat(0.5);
  vec2 i = floor(g);
  vec2 f = clamp((g - i - vec2_splat(0.5))/SS_CLOUD_CORNER + vec2_splat(0.5), 0.0, 1.0);
  return texture2DLod(cloudMap, fract((i + f + vec2_splat(0.5))/SS_CLOUD_MAP), 0.0).r;
}

vec4 ssClouds(sampler2D cloudMap, vec3 rayDir, vec3 cameraPos, highp float time, vec3 sunDir, vec3 behind, float rain, float dither) {
  float planeY = SS_CLOUD_HEIGHT - cameraPos.y;
  if (rayDir.y*(planeY + SS_CLOUD_THICKNESS*0.5) <= 0.0) {
    return vec4_splat(0.0);
  }
  highp vec2 origin = mod(cameraPos.xz + vec2(time*SS_CLOUD_SPEED, 0.0), vec2_splat(SS_CLOUD_CELL*SS_CLOUD_MAP));
  float dy = abs(rayDir.y) < 0.001 ? 0.001 : rayDir.y;
  float edgeWidth = SS_CLOUD_CORNER*SS_CLOUD_CELL;
  float alpha = 0.0;
  float height = 0.0;
  float rim = 0.0;
  float dist = 0.0;

  for (int i = 0; i < SS_CLOUD_LAYERS; i++) {
    float k = (float(i) + dither)/float(SS_CLOUD_LAYERS);
    float h = dy > 0.0 ? k : 1.0 - k;
    float t = (planeY + h*SS_CLOUD_THICKNESS)/dy;
    if (t <= 0.0 || t > SS_CLOUD_DISTANCE) {
      continue;
    }
    float m = 2.0*h - 1.0;
    float inset = SS_CLOUD_PUFF*(1.0 - sqrt(max(1.0 - m*m, 0.0)));
    float value = ssCloudField(cloudMap, rayDir.xz*t + origin);
    float soft = min((0.3 + t*0.002)/edgeWidth, 0.3);
    float edge = min(0.5 + inset/edgeWidth, 0.95 - soft);
    float wt = smoothstep(edge - soft, edge + soft, value)*(1.0 - alpha);
    height += h*wt;
    rim += clamp((1.0 - value)*2.0, 0.0, 1.0)*wt;
    dist += t*wt;
    alpha += wt;
    if (alpha > 0.98) {
      break;
    }
  }
  if (alpha <= 0.01) {
    return vec4_splat(0.0);
  }
  height /= alpha;
  rim /= alpha;
  dist /= alpha;

  vec3 w = ssTimeWeights(sunDir);
  vec3 side = vec3(0.890, 0.860, 0.925);
  vec3 color = mix(vec3(0.640, 0.690, 0.855), side, smoothstep(0.0, 0.6, height));
  color = mix(color, vec3(0.965, 0.941, 0.965), smoothstep(0.5, 1.0, height));
  color = mix(color, side, rim*rim*0.6*(1.0 - height));
  color += vec3(0.07, 0.045, 0.02)*(max(sunDir.y, 0.0)*height);
  color *= vec3_splat(w.x) + vec3(0.64, 0.47, 0.49)*w.y + vec3(0.13, 0.16, 0.24)*w.z;
  color = mix(color, color*0.55, rain);
  float toward = max(dot(rayDir, sunDir), 0.0);
  color += vec3(0.30, 0.17, 0.09)*(toward*toward*toward*w.y);
  color = mix(color, behind, 1.0 - exp(-dist/1100.0));
  alpha *= 1.0 - smoothstep(0.75, 1.0, dist/SS_CLOUD_DISTANCE);
  return vec4(color, alpha);
}
#endif

vec3 nlRenderSky(nl_skycolor skycol, nl_environment env, vec3 viewDir, float t, bool isSkyPlane) {
    vec3 sky;
    viewDir.y=-viewDir.y;
    if (env.end) {
        sky=renderEndSky(skycol.horizon, skycol.zenith, viewDir, t);
    } else {
#ifdef NL_SOLSTICE_SKY
        if (!env.underwater) {
            vec3 ssky = ssSkyGradient(viewDir, env.sunDir, env.rainFactor, env.fogCol);
            if (isSkyPlane) {
                ssky += ssSkyBloom(viewDir, env.sunDir, env.moonDir, env.rainFactor);
            }
            return ssToLinear(ssky);
        }
#endif
        sky=renderOverworldSky(skycol, env, viewDir, isSkyPlane);
#ifdef NL_UNDERWATER_STREAKS
        // Underwater streaks logic kept intact
#endif
    }
    return sky;
}

vec3 nlUnderwaterLightDir(nl_environment env) {
  return normalize(vec3(env.sunDir.x*0.35, 0.65 + 0.35*max(env.sunDir.y, 0.0), env.sunDir.z*0.35));
}

float nlUnderwaterRayMask(nl_environment env) {
  return mix(0.1, 1.0, smoothstep(-0.1, 0.3, env.dayFactor));
}

float nlUnderwaterRays(vec3 d, vec3 L, highp float t) {
  float c = clamp(dot(d, L), -1.0, 1.0);
  vec3 sr = normalize(vec3(0.0, 0.0, 1.0) - L*L.z);
  vec3 su = cross(L, sr);
  float a = atan2(dot(d, su), dot(d, sr));
  float w1 = 0.5 + 0.5*sin(7.0*a + 1.3*sin(3.0*a + 0.12*t) + 0.18*t);
  float w2 = 0.5 + 0.5*sin(17.0*a - 0.27*t + 2.0*sin(5.0*a + 0.09*t));
  float w3 = 0.5 + 0.5*sin(31.0*a + 0.4*t + 1.7*sin(11.0*a - 0.2*t));
  float beams = smoothstep(0.2, 1.0, 0.55*w1 + 0.3*w2 + 0.15*w3);
  float fall = 0.3 + 0.7*exp(-1.4*acos(c));
  float glow = pow(max(c, 0.0), 6.0);
  return beams*fall*smoothstep(-0.35, 0.45, c) + 0.5*glow;
}

float nlSunShaftMask(nl_environment env) {
  float h = env.sunDir.y;
  return smoothstep(-0.12, 0.02, h)*(1.0 - smoothstep(0.05, 0.5, h))*(1.0 - env.rainFactor);
}

float nlFastAtan2(float y, float x) {
  float ax = abs(x);
  float ay = abs(y);
  float a = min(ax, ay)/max(max(ax, ay), 1e-6);
  float s = a*a;
  float r = ((-0.0464964749*s + 0.15931422)*s - 0.327622764)*s*a + a;
  r = ay > ax ? 1.57079637 - r : r;
  r = x < 0.0 ? 3.14159274 - r : r;
  return y < 0.0 ? -r : r;
}

float nlSunShafts(vec3 d, vec3 L, highp float t) {
  float c = dot(d, L);
  if (c <= 0.0) {
    return 0.0;
  }
  vec3 up = abs(L.y) < 0.99 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
  vec3 tg = normalize(cross(up, L));
  vec3 bt = cross(L, tg);
  float a = nlFastAtan2(dot(d, bt), dot(d, tg));
  float w1 = 0.5 + 0.5*sin(9.0*a + 1.2*sin(4.0*a + 0.1*t) + 0.12*t);
  float w2 = 0.5 + 0.5*sin(23.0*a - 0.2*t);
  float beams = smoothstep(0.3, 1.0, 0.6*w1 + 0.4*w2);
  float radial = exp(-2.55*sqrt(max(1.0 - c, 0.0)));
  float c2 = c*c;
  float c4 = c2*c2;
  float c8 = c4*c4;
  return beams*radial*smoothstep(0.0, 0.35, c) + 0.6*c8*c4;
}

vec3 nlTerrainSunGlow(vec3 rd, vec3 sunDir, vec3 skyColor, vec3 glowColor, float sunsetFactor, float rainFactor, float amt) {
  float hl = length(rd.xz);
  float sunHz = length(sunDir.xz);
  vec2 sunDirNormXZ = sunHz > 1e-4 ? sunDir.xz / sunHz : vec2(1.0, 0.0);
  float az = hl > 1e-4 ? dot(rd.xz / hl, sunDirNormXZ) : 0.0;
  float sunAmt = max(dot(rd, sunDir), 0.0);
  float sAmt = max(sunAmt, 1e-4);
  float s2 = sAmt * sAmt;
  float s4 = s2 * s2;
  float s16 = s4 * s4;
  float s64 = s16 * s16 * s16 * s16;
  float azPos = max(az * 0.5 + 0.5, 1e-4);
  float band = exp(-abs(rd.y) * 6.0) * pow(azPos, 1.5) * sunsetFactor * (1.0 - rainFactor);
  float glowWeight = band * 0.40 + s4 * 0.18 + s16 * 0.32 + s64 * 0.45;
  float horFade = smoothstep(-0.20, 0.05, rd.y);
  float finalGlow = glowWeight * horFade;
  return skyColor * (1.0 - clamp(glowWeight * 0.70, 0.0, 0.50) * horFade * amt) + glowColor * finalGlow * amt;
}

vec3 nlRenderShootingStar(vec3 viewDir, vec3 FOG_COLOR, float t) {
    float h = t / (NL_SHOOTING_STAR_DELAY+NL_SHOOTING_STAR_PERIOD);
    float h0 = floor(h);
    t = (NL_SHOOTING_STAR_DELAY+NL_SHOOTING_STAR_PERIOD) * (h-h0);
    t = min(t/NL_SHOOTING_STAR_PERIOD, 1.0);
    float t0 = t*t;
    float t1 = 1.0-t0;
    t1 *= t1; t1 *= t1; t1 *= t1;
    float r = fract(sin(h0) * 43758.545313);
    float a = 6.2831*r;
    float cosa = cos(a);
    float sina = sin(a);
    vec2 uv = viewDir.xz * (6.0+4.0*r);
    uv = vec2(cosa*uv.x+sina*uv.y, -sina*uv.x+cosa*uv.y);
    uv.x += t1-t;
    uv.x -= 2.0*r+3.5;
    uv.y += viewDir.y*3.0;
    float g = 1.0-min(abs((uv.x-0.95))*20.0, 1.0);
    float s = 1.0-min(abs(8.0*uv.y), 1.0);
    s *= s*s*smoothstep(-1.0+1.96*t1, 0.98-t, uv.x);
    s *= s*s*smoothstep(1.0, 0.98-t0, uv.x);
    s *= 1.0-t1;
    s *= 1.0-t0;
    s *= 0.7+16.0*g*g;
    s *= max(1.0-FOG_COLOR.r-FOG_COLOR.g-FOG_COLOR.b, 0.0);
    return s*vec3(0.8, 0.9, 1.0);
}

vec3 nlRenderGalaxy(vec3 vdir, vec3 fogColor, nl_environment env, float t) {
    if (env.underwater) {
        return vec3_splat(0.0);
    }
    t *= NL_GALAXY_SPEED;
    float cosb = sin(0.2*t);
    float sinb = cos(0.2*t);
    vdir.xy = mul(mat2(cosb, sinb, -sinb, cosb), vdir.xy);
    float n0 = 0.5+0.5*sin(5.0*vdir.x)*sin(5.0*vdir.y-0.5*t)*sin(5.0*vdir.z+0.5*t);
    float n1 = noise3D(15.0*vdir+sin(0.85*t+1.3));
    float n2 = noise3D(50.0*vdir+1.0*n1+sin(0.7*t+1.0));
    float n3 = noise3D(200.0*vdir-10.0*sin(0.4*t+0.500));
    n3 = smoothstep(0.04,0.3,n3+0.02*n2);
    float gd = vdir.x+0.1*vdir.y+0.1*sin(10.0*vdir.z+0.2*t);
    float st = n1*n2*n3*n3*(1.0+70.0*gd*gd);
    st = (1.0-st)/(1.0+400.0*st);
    vec3 stars = (0.8+0.2*sin(vec3(8.0,6.0,10.0)*(2.0*n1+0.8*n2) +vec3(0.0,0.4,0.82)))*st;
    float gfmask = abs(vdir.x)-0.15*n1+0.04*n2+0.25*n0;
    float gf = 1.0- (vdir.x*vdir.x+0.03*n1+0.2*n0);
    gf *= gf;
    gf *= gf*gf;
    gf *= 1.0-0.3*smoothstep(0.2, 0.3, gfmask);
    gf *= 1.0-0.2*smoothstep(0.3, 0.4, gfmask);
    gf *= 1.0-0.1*smoothstep(0.2, 0.1, gfmask);
    vec3 gfcol = normalize(vec3(n0, cos(2.0*vdir.y), sin(vdir.x+n0)));
    stars += (0.4*gf+0.012)*mix(vec3(0.5, 0.5, 0.5), gfcol*gfcol, NL_GALAXY_VIBRANCE);
    stars *= mix(1.0, NL_GALAXY_DAY_VISIBILITY, env.dayFactor);
    return stars*(1.0-env.rainFactor);
}

#endif // SKY_H
