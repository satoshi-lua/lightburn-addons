"use strict";

const vesselStudio = (() => {

  const fragment = `
  precision highp float;
  uniform sampler2D uArtwork, uEnvironment, uReflection;
  uniform vec3 uRight, uUp, uEye, uCoat;
  uniform float uDistance, uFoot, uGround, uMirror, uSeam;
  uniform vec2 uViewport;
  uniform bool uDual;
  uniform int uMaterial;
  varying vec3 vPosition, vNormal;
  varying vec2 vUv;
  const float pi = 3.14159265;

  vec3 decodeSRGB(vec3 value) {
    return mix(value/12.92,pow((value+.055)/1.055,vec3(2.4)),step(vec3(.04045),value));
  }
  vec3 displayColor(vec3 linear) {
    float peak = max(max(linear.r,linear.g),linear.b);
    if(peak>.74) {
      float ceiling = 1.0-.26*.26/(peak-.74+.26);
      linear = mix(linear*(ceiling/peak),vec3(ceiling),min(.22,(peak-ceiling)*.12));
    }
    return mix(linear*12.92,1.055*pow(linear,vec3(1.0/2.4))-.055,step(vec3(.0031308),linear));
  }
  vec3 band(vec2 uv,float level) {
    vec2 pixel = vec2(1.0+uv.x*190.0,.5+uv.y*95.0+level*96.0);
    vec3 encoded = texture2D(uEnvironment,pixel/vec2(192.0,576.0)).rgb;
    return encoded*encoded*5.0;
  }
  vec3 radiance(vec3 ray,float roughness) {
    vec2 uv=vec2(fract(atan(ray.x,ray.z)/(2.0*pi)+.5),asin(clamp(ray.y,-1.0,1.0))/pi+.5);
    float bandIndex=roughness<.22 ? (roughness-.10)/.12 :
                     roughness<.33 ? 1.0+(roughness-.22)/.11 :
                     roughness<.48 ? 2.0+(roughness-.33)/.15 :
                     roughness<.64 ? 3.0+(roughness-.48)/.16 : 4.0+(roughness-.64)/.22;
    bandIndex=clamp(bandIndex,0.0,5.0);
    return mix(band(uv,floor(bandIndex)),band(uv,min(floor(bandIndex)+1.0,5.0)),fract(bandIndex));
  }
  float noise(vec2 p) {
    return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);
  }
  vec3 fresnel(vec3 base,float facing) {
    return base+(1.0-base)*pow(1.0-facing,5.0);
  }
  void main() {
    vec3 key = vec3(-.56,.34,.76);
    if(uMaterial==5) {
      // The inner lobe follows the actual footprint. The large lobe recedes away from the key.
      vec2 at=vPosition.xz/max(uFoot,.01);
      vec2 line=normalize(-key.xz);
      vec2 tangent=vec2(-line.y,line.x);
      vec2 along=vec2(dot(at,line),dot(at,tangent));
      float contact=1.0-smoothstep(.82,1.23,length(at));
      float bounceOcclusion=exp(-1.75*dot(at,at));
      vec2 penumbra=vec2((along.x-.58)/1.40,along.y/.83);
      float projectedShadow=exp(-1.35*dot(penumbra,penumbra));
      float alpha=(.39*contact+.18*bounceOcclusion+.19*projectedShadow)*
                  (1.0-smoothstep(2.1,2.6,length(at)));
      vec2 uv=gl_FragCoord.xy/uViewport;
      vec2 blur=vec2(1.0,1.4)*mix(1.6,5.5,smoothstep(.5,2.4,length(at)))/uViewport;
      vec4 reflected=.28*texture2D(uReflection,uv);
      reflected+=.14*(texture2D(uReflection,uv+blur*vec2(1.0,0.0))+texture2D(uReflection,uv-blur*vec2(1.0,0.0)));
      reflected+=.10*(texture2D(uReflection,uv+blur*vec2(0.0,1.0))+texture2D(uReflection,uv-blur*vec2(0.0,1.0)));
      reflected+=.12*(texture2D(uReflection,uv+blur*vec2(1.0,1.0))+texture2D(uReflection,uv-blur*vec2(1.0,1.0)));
      float reflectivity= .18*(1.0-smoothstep(.76,2.55,length(at)));
      gl_FragColor=vec4(vec3(.08,.088,.098)*alpha,alpha)+(1.0-alpha)*reflectivity*reflected;
      return;
    }

    vec3 n=normalize(vNormal);
    vec3 observer=uDistance*uEye;
    observer.y=mix(observer.y,2.0*uGround-observer.y,uMirror);
    vec3 view=normalize(observer-vPosition);
    float facing=max(dot(n,view),0.0);
    float fine=noise(floor(vUv*vec2(1150.0,735.0)))-.5;
    float bandGrain=.64*sin(vPosition.y*1263.0+vUv.x*9.0)+.36*sin(vPosition.y*1867.0);
    float bodyShade=.50+.83*max(dot(n,key),0.0)+.12*max(n.y,0.0);
    vec3 r=reflect(-view,n);
    vec3 grainAxis=normalize(vec3(.0,1.0,.0)+n*.001);
    vec3 brushedR=normalize(r+grainAxis*(.0065*bandGrain));
    vec3 broad=radiance(n,.82);
    float ambient=dot(broad,vec3(.24,.65,.11));
    vec3 silverBase=vec3(.56,.575,.588);
    vec3 satin=fresnel(silverBase,facing)*radiance(brushedR,.40);
    satin=(.11+(.012*bandGrain))*vec3(.97,.98,1.0)+satin*(.72+.10*max(n.y,0.0));
    vec3 color;
    if(uMaterial==0) {
      vec3 coat=decodeSRGB(uCoat);
      float joint=.85+.15*smoothstep(.0,.051,min(vUv.y,1.0-vUv.y));
      // The rough coat scatters light broadly. The laser mask exposes the smoother conductor below.
      vec3 paint=(coat+vec3(.0082))*bodyShade*(.95+.12*fine)+
                 radiance(r,.68)*fresnel(vec3(.026),facing)*(.17+.057*(1.0-facing));
      vec3 engraving = .12*vec3(.99,.98,.955)+vec3(.122)*bodyShade+
        radiance(brushedR,.275)*fresnel(vec3(.54,.536,.517),facing)*.75;
      engraving *= 1.0+.024*bandGrain;
      float mask=texture2D(uArtwork,vUv).r;
      color=mix(paint,engraving,mask)*joint;
    } else if(uMaterial==1||(uMaterial==3&&uDual)) {
      color=satin;
    } else if(uMaterial==2) {
      color=satin*(.55+.29*ambient);
    } else if(uMaterial==4) {
      float mold=fine*.021;
      vec3 cap=uDual?vec3(.179,.186,.194):vec3(.025,.031,.039);
      color=cap*(.64+.48*bodyShade+mold)+radiance(r,uDual?.50:.36)*fresnel(vec3(.046),facing)*.63;
    } else {
      color=vec3(.023,.025,.028)*bodyShade + radiance(r,.51)*fresnel(vec3(.03),facing)*.54;
    }
    vec3 display=displayColor(max(color,vec3(0.0)));
    if(uMaterial==0&&uSeam>0.0) {
      float around=fract(vUv.x+.5);
      float guide=(1.0-smoothstep(.0012,.0027,min(around,1.0-around)))*step(.34,fract(vUv.y*26.0));
      display=mix(display,vec3(.26,.71,1.0),uSeam*guide);
    }
    gl_FragColor=vec4(display,1.0);
  }`;

  function createScenery(gl, compile) {
    const vertex=compile(gl.VERTEX_SHADER,`
      precision highp float;
      attribute vec2 aScreen;
      varying vec2 screen;
      void main() {
        screen=aScreen;
        gl_Position=vec4(aScreen,0.0,1.0);
      }`);
    const fragment=compile(gl.FRAGMENT_SHADER,`
      precision highp float;
      varying vec2 screen;
      uniform vec3 uRight,uUp,uEye;
      uniform vec2 uFocal;
      uniform float uDistance,uFloor,uStage,uVignette;

      float sweep(vec3 p) {
        float height=p.y-uFloor, wall=4.10-length(p.xz);
        float fillet=max(.0,.94-abs(height-wall))/.94;
        return min(height,wall)-.235*fillet*fillet;
      }
      float grain(vec2 p) {
        return fract(sin(dot(p,vec2(91.71,47.15)))*43758.5453);
      }
      void main() {
        vec3 origin=uEye*uDistance;
        vec3 ray=normalize(uRight*screen.x/uFocal.x+uUp*screen.y/uFocal.y-uEye);
        float travel=0.0;
        vec3 p=origin;
        float floorDistance=(origin.y-uFloor)/max(-ray.y,.0001);
        vec3 floorHit=origin+ray*floorDistance;
        if(ray.y<-.0001&&floorDistance>0.0&&length(floorHit.xz)<3.13) {
          travel=floorDistance;
          p=floorHit;
        } else {
          for(int i=0;i<42;i++) {
            p=origin+ray*travel;
            float stepSize=sweep(p);
            if(stepSize<.0018||travel>13.0)break;
            travel+=stepSize;
          }
        }
        float footDistance=length(p.xz);
        float onFloor=1.0-smoothstep(.006,.48,p.y-uFloor);
        vec2 aperture=vec2(screen.x*.84,screen.y+.038);
        float distanceFromCenter=length(aperture);
        float vignette=smoothstep(.31,1.28,distanceFromCenter)*uVignette;
        float pool=exp(-.35*(footDistance*footDistance));
        float falloff=smoothstep(.0,3.8,travel);
        float noise=(grain(gl_FragCoord.xy)-.5)*.007;
        vec3 color;
        if(uStage<.5) {
          // An open, cool screen-space gradient with a continuous floor underneath.
          float tint=smoothstep(.14,1.14,distanceFromCenter);
          color=mix(vec3(.934,.974,.979),vec3(.64,.716,.796),tint*.78);
          color+=vec3(.026,.027,.026)*pool*onFloor;
          color=color*(1.0-.39*vignette);
        } else if(uStage<1.5) {
          // The warm sweep is lit off-axis. Floor and wall meet through a rounded corner.
          float strip=exp(-1.45*pow(screen.x+.38+.26*screen.y,2.0));
          float wash=(.14+.19*strip)*mix(.65,1.0,onFloor);
          color=mix(vec3(.796,.751,.683),vec3(.944,.914,.855),.30+.49*strip);
          color+=vec3(.072,.067,.062)*pool*onFloor;
          color-=vec3(.12,.115,.11)*falloff*(1.0-pool)*.52;
          color+=vec3(wash*.12);
          color=color*(1.0-.22*vignette);
          noise+=onFloor*(grain(floor(p.xz*850.0))-.5)*.009;
        } else {
          // Keep the graphite sweep continuous below the product.
          float spotlight=exp(-2.0*dot(aperture,aperture));
          color=mix(vec3(.114,.143,.179),vec3(.34,.398,.459),spotlight*.79);
          color+=vec3(.064,.075,.090)*onFloor*pool;
          color=color*(1.0-.31*vignette);
        }
        gl_FragColor=vec4(clamp(color+noise,0.0,1.0),1.0);
      }`);
    const program=gl.createProgram();
    gl.attachShader(program,vertex);
    gl.attachShader(program,fragment);
    gl.linkProgram(program);
    if(!gl.getProgramParameter(program,gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
    gl.deleteShader(vertex);
    gl.deleteShader(fragment);
    const uniforms=Object.fromEntries(["uRight","uUp","uEye","uFocal","uDistance","uFloor","uStage","uVignette"]
      .map(name=>[name,gl.getUniformLocation(program,name)]));
    const screenBuffer=gl.createBuffer(), attribute=gl.getAttribLocation(program,"aScreen");
    gl.bindBuffer(gl.ARRAY_BUFFER,screenBuffer);
    gl.bufferData(gl.ARRAY_BUFFER,new Float32Array([-1,-1,3,-1,-1,3]),gl.STATIC_DRAW);
    return ({right,up,eye,focal,distance,floor,stage,vignette})=>{
      gl.disable(gl.DEPTH_TEST);
      gl.useProgram(program);
      gl.bindBuffer(gl.ARRAY_BUFFER,screenBuffer);
      gl.enableVertexAttribArray(attribute);
      gl.vertexAttribPointer(attribute,2,gl.FLOAT,false,0,0);
      gl.uniform3f(uniforms.uRight,...right);
      gl.uniform3f(uniforms.uUp,...up);
      gl.uniform3f(uniforms.uEye,...eye);
      gl.uniform2f(uniforms.uFocal,...focal);
      gl.uniform1f(uniforms.uDistance,distance);
      gl.uniform1f(uniforms.uFloor,floor);
      gl.uniform1f(uniforms.uStage,stage);
      gl.uniform1f(uniforms.uVignette,vignette);
      gl.drawArrays(gl.TRIANGLES,0,3);
      gl.disableVertexAttribArray(attribute);
      gl.enable(gl.DEPTH_TEST);
    };
  }

  function createEnvironment(gl) {
    const texture = gl.createTexture();
    const encoded = atob(vesselStudioRadiance);
    const pixels = Uint8Array.from(encoded, char => char.charCodeAt(0));
    if (pixels.length !== 192 * 576 * 3) throw new Error("Incomplete studio radiance data.");
    gl.activeTexture(gl.TEXTURE1);
    gl.bindTexture(gl.TEXTURE_2D, texture);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB, 192, 576, 0, gl.RGB, gl.UNSIGNED_BYTE, pixels);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.activeTexture(gl.TEXTURE0);
    return texture;
  }

  function createFloorReflection(gl, environment) {
    const texture = gl.createTexture(), buffer = gl.createFramebuffer(), depth = gl.createRenderbuffer();
    let savedWidth = 0, savedHeight = 0;
    return (width, height, drawMirrored) => {
      // The floor deliberately blurs the reflected image, so it can use a smaller target.
      const reflectedWidth = Math.ceil(width * .57), reflectedHeight = Math.ceil(height * .57);
      gl.activeTexture(gl.TEXTURE2);
      gl.bindFramebuffer(gl.FRAMEBUFFER, buffer);
      try {
        if (savedWidth !== reflectedWidth || savedHeight !== reflectedHeight) {
          gl.bindTexture(gl.TEXTURE_2D, texture);
          gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, reflectedWidth, reflectedHeight, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
          gl.bindRenderbuffer(gl.RENDERBUFFER, depth);
          gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT16, reflectedWidth, reflectedHeight);
          gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, texture, 0);
          gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, depth);
          if (gl.checkFramebufferStatus(gl.FRAMEBUFFER) !== gl.FRAMEBUFFER_COMPLETE)
            throw new Error("Could not create the studio reflection buffer.");
          savedWidth = reflectedWidth;
          savedHeight = reflectedHeight;
        }
        // Avoid binding the active framebuffer's texture as a sampler during the reflection pass.
        gl.bindTexture(gl.TEXTURE_2D, environment);
        gl.viewport(0, 0, reflectedWidth, reflectedHeight);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        drawMirrored();
      } finally {
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        gl.viewport(0, 0, width, height);
        gl.bindTexture(gl.TEXTURE_2D, texture);
        gl.activeTexture(gl.TEXTURE0);
      }
    };
  }

  return { fragment, createScenery, createEnvironment, createFloorReflection };
})();
