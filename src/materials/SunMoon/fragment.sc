$input v_texcoord0, v_worldPos

#include <bgfx_shader.sh>

#ifndef INSTANCING
  #include <newb/config.h>
  #include <newb/functions/tonemap.h>

  uniform vec4 SunMoonColor;

  SAMPLER2D_AUTOREG(s_SunMoonTexture);
  #ifdef NL_SOLSTICE_CLOUDS
    #include <newb/functions/sky.h>
    uniform vec4 CameraPosition;
    uniform vec4 ViewPositionAndTime;
    SAMPLER2D_AUTOREG(s_SolsticeCloudNoise);
  #endif
#endif

void main() {
  #ifndef INSTANCING
    vec4 color = texture2D(s_SunMoonTexture, v_texcoord0);
    color.rgb *= SunMoonColor.rgb;
    color.rgb *= 4.4*color.rgb;
    float tr = 1.0 - SunMoonColor.a;
    color.a *= 1.0 - tr*tr;
    color.rgb = colorCorrection(color.rgb);
    #ifdef NL_SOLSTICE_CLOUDS
      float hj = fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
      color *= 1.0 - ssClouds(s_SolsticeCloudNoise, normalize(v_worldPos), CameraPosition.xyz, ViewPositionAndTime.w, vec3(0.0, 1.0, 0.0), vec3_splat(0.0), 0.0, hj).a;
    #endif
    gl_FragColor = color;
  #else
    gl_FragColor = vec4(0.0, 0.0, 0.0, 0.0);
  #endif
}
