"use strict";
(() => {
  const input = window.taperWarpPreview;
  const get = id => document.getElementById(id);
  const tr = (en, es) => input.english ? en : es;
  const clamp = (value, low, high) => Math.max(low, Math.min(value, high));
  const radians = degrees => degrees * Math.PI / 180;
  const wrapAngle = degrees => ((degrees + 180) % 360 + 360) % 360 - 180;
  const tool = input.single ? "Taper Warp v2" : "Dual Taper Warp";
  const model = window.taperWarpModels?.[input.single ? "single" : "dual"];
  const azimuth = get("angle"), canvas = get("vessel"), status = get("status");
  const seam = get("seam"), showCompensation = get("show-compensation");
  showCompensation.checked = input.compensate !== false;
  const pointStride = input.pointStride ?? 4;
  let artworkRevision = 0;
  const levelPitch = 0;
  let elevation = levelPitch, distance = 2.8, drag = null;

  if (!input.english) {
    document.documentElement.lang = "es";
    document.querySelectorAll("[data-es]").forEach(item => { item.textContent = item.dataset.es; });
  }
  document.title = "LightBurn Addons · " + tool;
  canvas.setAttribute("aria-label", tr("Rotate the vessel with the arrow keys. Zoom with plus and minus.",
    "Gira el recipiente con las flechas. Acerca o aleja con más y menos."));

  function diameterAt(y) {
    let t = clamp(y / input.height, 0, 1);
    if (!input.single) {
      t = clamp((y - input.upper) / (input.height - input.upper - input.lower), 0, 1);
      const smooth = t ** 3 * (t * (6 * t - 15) + 10);
      t += input.curve * (smooth - t);
    }
    return input.top + (input.bottom - input.top) * t;
  }

  function compensationAt(y) {
    if (input.single) {
      const t = clamp(y / input.height, 0, 1);
      return 1 + input.strength * t * (input.top / input.bottom - 1);
    }
    return 1 + input.strength * (input.top / diameterAt(y) - 1);
  }

  // Installations without the optional reference meshes still have a scaled vessel.
  function measurementMesh() {
    const positions = [], faces = [], parts = [];
    const sides = 112, levels = 56;
    const size = Math.max(input.top, input.bottom, input.height);
    const radius = y => diameterAt(y) / 2;
    const series = (from, to, segments) =>
      Array.from({ length: segments + 1 }, (_, index) => from + (to - from) * index / segments);
    const wall = Math.min(2.1, Math.min(input.top, input.bottom) / 12);
    const rim = Math.min(1.4, .02 * input.height);
    const well = .7 * input.height;
    const pack = value => Math.round(clamp(value, -1, 1) * 32767);
    const radial = (y, angle, sign) => {
      const low = Math.max(0, y - .02), high = Math.min(input.height, y + .02);
      const slope = (radius(high) - radius(low)) / (high - low);
      const length = Math.hypot(1, slope);
      return [sign * Math.sin(angle) / length, sign * slope / length, sign * Math.cos(angle) / length];
    };
    function strip(rings, material, normal) {
      const first = faces.length, vertex = positions.length / 8;
      for (const [y, r] of rings) {
        for (let i = 0; i <= sides; i++) {
          const angle = 2 * Math.PI * i / sides;
          positions.push(...[
            r * Math.sin(angle) / size, (input.height / 2 - y) / size, r * Math.cos(angle) / size,
            ...normal(y, angle), (i / sides - .5) / 2, (y / input.height - .5) / 2
          ].map(pack));
        }
      }
      for (let j = 1; j < rings.length; j++) {
        for (let i = 0; i < sides; i++) {
          const a = vertex + (j - 1) * (sides + 1) + i, b = a + sides + 1;
          faces.push(a, b, a + 1, a + 1, b, b + 1);
        }
      }
      parts.push([first, faces.length - first, material]);
    }
    const levelsAt = series(rim, input.height, levels);
    if (!input.single) {
      for (const split of [input.upper, input.height - input.lower]) {
        if (split > rim && split < input.height && !levelsAt.includes(split)) levelsAt.push(split);
      }
      levelsAt.sort((a, b) => a - b);
    }
    strip(levelsAt.map(y => [y, radius(y)]), 0, (y, angle) => radial(y, angle, 1));
    strip([[0, radius(0)], [rim, radius(rim)]], 1, (y, angle) => radial(y, angle, 1));
    strip([[0, radius(0) - wall], [0, radius(0)]], 1, () => [0, 1, 0]);
    strip(series(0, well, 24).map(y => [y, radius(y) - wall]), 2, (y, angle) => radial(y, angle, -1));
    strip([[well, 0], [well, radius(well) - wall]], 2, () => [0, 1, 0]);
    strip([[input.height, 0], [input.height, radius(input.height)]], 3, () => [0, -1, 0]);
    return { vertices: new Int16Array(positions), indices: new Uint16Array(faces), parts };
  }

  function paintArtwork(textureCanvas, compensated) {
    const { width, height } = textureCanvas;
    const ctx = textureCanvas.getContext("2d");
    ctx.fillStyle = "#000";
    ctx.fillRect(0, 0, width, height);
    ctx.lineWidth = 2.2;
    ctx.lineJoin = ctx.lineCap = "round";
    ctx.fillStyle = ctx.strokeStyle = "#fff";
    const circumference = Math.PI * Math.max(input.top, input.bottom);
    const layers = new Map();
    let left = Infinity, right = -Infinity, skippedOpen = false;
    for (const { layer, fill, stroke, points } of input.paths) {
      if (!layers.has(layer)) layers.set(layer, { filled: new Path2D(), outlined: new Path2D() });
      const { filled, outlined } = layers.get(layer);
      for (let start = 0, end; start < points.length; start = end) {
        end = start + pointStride;
        while (end < points.length && points[end] !== 0) end += pointStride;
        if (end - start < 2 * pointStride) continue;
        const last = end - pointStride;
        const closed = last >= start + 3 * pointStride && points[start + 1] === points[last + 1] &&
          points[start + 2] === points[last + 2];
        if (!stroke && !closed) {
          skippedOpen = true;
          continue;
        }
        const contour = new Path2D();
        for (let i = start; i < end; i += pointStride) {
          const y = points[i + 2] + input.offset;
          const x = points[i + 1] * (compensated ? compensationAt(y) : 1);
          left = Math.min(left, x);
          right = Math.max(right, x);
          const u = x / circumference * width;
          const v = y / input.height * height;
          if (i === start) contour.moveTo(u, v);
          else contour.lineTo(u, v);
        }
        if (closed) contour.closePath();
        if (fill && closed) filled.addPath(contour);
        if (stroke) outlined.addPath(contour);
      }
    }
    const messages = [];
    if (right - left > circumference) {
      messages.push(tr("The design is wider than one revolution. The preview shows one turn around the vessel.",
        "El diseño supera una vuelta. La vista muestra una vuelta alrededor del recipiente."));
    }
    if (skippedOpen) {
      messages.push(tr("Fill requires closed contours. Open paths on fill-only layers are omitted.",
        "El relleno requiere contornos cerrados. Los trazados abiertos de esas capas se omiten."));
    }
    status.textContent = messages.join(" ");
    for (const tile of [-1, 0, 1]) {
      ctx.setTransform(1, 0, 0, 1, tile * width, 0);
      for (const { filled, outlined } of layers.values()) {
        ctx.fill(filled, "evenodd");
        ctx.stroke(outlined);
      }
    }
    ctx.resetTransform();
  }

  const VESSEL_VERTEX = [
    "precision mediump float;",
    "attribute vec3 aPosition;",
    "attribute vec3 aNormal;",
    "attribute vec2 aUv;",
    "uniform vec3 uRight, uUp, uEye;",
    "uniform float uDistance, uAspect;",
    "varying vec3 vPosition, vNormal;",
    "varying vec2 vUv;",
    "void main() {",
    "  vPosition = aPosition; vNormal = aNormal; vUv = aUv * 2.0 + 0.5;",
    "  float depth = uDistance - dot(uEye, aPosition);",
    "  float focal = 4.15 * min(uAspect, 1.0);",
    "  gl_Position = vec4(focal * dot(uRight, aPosition) / uAspect,",
    "                     focal * dot(uUp, aPosition), 1.01835 * depth - 0.20183, depth);",
    "}"
  ].join("\n");
  const VESSEL_FRAGMENT = [
    "precision mediump float;",
    "uniform sampler2D uArtwork;",
    "uniform vec3 uRight, uUp, uEye;",
    "uniform float uDistance, uSeam;",
    "uniform bool uDual;",
    "uniform int uMaterial;",
    "varying vec3 vPosition, vNormal;",
    "varying vec2 vUv;",
    "float panelLight(vec3 reflected, vec3 axis, float edge, float softness) {",
    "  return exp2(-softness * abs(dot(reflected, axis) - edge));",
    "}",
    "vec3 satinSteel(float highlight, float softLight, vec3 reflected, float rim) {",
    "  float sky = smoothstep(-0.58, 0.68, reflected.y);",
    "  float brushed = 0.005*sin(vPosition.y*425.0) + 0.003*sin(vPosition.y*983.0 + vUv.x*5.0);",
    "  float chrome = clamp(0.30 + 0.34*sky + 0.30*highlight + 0.17*softLight + rim + brushed, 0.0, 1.0);",
    "  return mix(vec3(0.15, 0.20, 0.24), vec3(0.85, 0.87, 0.89), chrome);",
    "}",
    "void main() {",
    "  if (uMaterial == 5) {",
    "    vec2 p = vUv * 2.0 - 1.0;",
    "    float radius = dot(p,p);",
    "    float opacity = 0.33 * exp2(-7.0*radius) * (1.0-smoothstep(0.46,0.96,radius));",
    "    opacity *= smoothstep(0.0,0.24,uEye.y);",
    "    gl_FragColor = vec4(vec3(0.17,0.25,0.34) * opacity,opacity);",
    "    return;",
    "  }",
    "  vec3 n = normalize(vNormal);",
    "  vec3 light = normalize(vec3(-0.59,0.65,0.66));",
    "  vec3 fill = normalize(0.60*uEye + 0.74*uRight + 0.39*uUp);",
    "  vec3 view = normalize(uDistance*uEye - vPosition);",
    "  vec3 reflected = reflect(-view, n);",
    "  float diffuse = max(dot(n, light), 0.0);",
    "  float bounce = max(dot(n, fill), 0.0);",
    "  float edge = pow(1.0 - clamp(dot(n, view), 0.0, 1.0), 3.0);",
    "  float highlight = panelLight(reflected,vec3(1.0,0.0,0.0),-0.53,16.0) * smoothstep(-0.32,0.64,reflected.z);",
    "  float softLight = panelLight(reflected,uRight,0.51,6.0) * smoothstep(-0.65,0.81,dot(reflected,uEye));",
    "  vec3 steel = satinSteel(highlight,softLight,reflected,0.09*edge);",
    "  vec3 color;",
    "  if (uMaterial == 0) {",
    "    vec3 coat = uDual ? vec3(0.047,0.049,0.052) : vec3(0.15,0.17,0.20);",
    "    float lightLevel = 0.65 + 0.44*diffuse + 0.23*bounce;",
    "    float seamShade = 0.87 + 0.13*smoothstep(0.0,0.055,min(vUv.y,1.0-vUv.y));",
    "    vec3 painted = seamShade * (coat*lightLevel + vec3(0.69,0.84,0.93)*(0.024*highlight + 0.089*softLight + 0.093*edge));",
    "    float engravingHighlight = panelLight(reflected,uRight,-0.34,12.0) * smoothstep(-0.45,0.50,dot(reflected,uEye));",
    "    vec3 etched = steel * vec3(0.90,0.92,0.93) + vec3(0.031 + 0.17*engravingHighlight);",
    "    color = mix(painted, etched, texture2D(uArtwork, vUv).r);",
    "    float angle = fract(vUv.x + 0.5);",
    "    float edgeDistance = min(angle, 1.0-angle);",
    "    float guide = (1.0 - smoothstep(0.0012, 0.0027, edgeDistance)) * step(0.34, fract(vUv.y*26.0));",
    "    color = mix(color, vec3(0.26, 0.71, 1.0), guide*uSeam);",
    "  } else if (uMaterial == 1 || (uMaterial == 3 && uDual)) {",
    "    color = steel * (0.92 + 0.08*diffuse);",
    "  } else if (uMaterial == 2) {",
    "    color = steel * (0.49 + 0.24*diffuse + 0.09*bounce);",
    "  } else if (uMaterial == 4) {",
    "    vec3 lid = uDual ? vec3(0.56,0.61,0.64) : vec3(0.16,0.19,0.22);",
    "    color = lid*(0.66 + 0.34*diffuse + 0.14*bounce) + vec3(0.12*highlight + 0.09*softLight + 0.14*edge);",
    "  } else {",
    "    color = vec3(0.14, 0.16, 0.18) + vec3(0.15*diffuse + 0.12*bounce);",
    "  }",
    "  gl_FragColor = vec4(clamp(color,0.0,1.0), 1.0);",
    "}"
  ].join("\n");

  function meshWithShadow(vertices) {
    const wordsPerVertex = 8;
    const packed = new Int16Array(vertices.buffer, vertices.byteOffset, vertices.byteLength / 2);
    let bottom = 0;
    for (let i = 1; i < packed.length; i += wordsPerVertex) bottom = Math.min(bottom, packed[i]);
    let foot = 0;
    for (let i = 0; i < packed.length; i += wordsPerVertex) {
      if (packed[i + 1] <= bottom + 1150) foot = Math.max(foot, Math.hypot(packed[i], packed[i + 2]));
    }
    const halfSize = Math.round(clamp(foot * 2.7, 4800, 32767));
    const combined = new Int16Array(packed.length + 4 * wordsPerVertex);
    combined.set(packed);
    let i = packed.length;
    for (const [x, z] of [[-1,-1], [1,-1], [-1,1], [1,1]]) {
      combined.set([x * halfSize, bottom - 48, z * halfSize, 0, 32767, 0, x * 8192, z * 8192], i);
      i += wordsPerVertex;
    }
    return { combined, shadowStart: packed.length / wordsPerVertex };
  }

  function createRenderer() {
    const gl = canvas.getContext("webgl", { antialias: true, alpha: true, depth: true });
    if (!gl) throw new Error("WebGL unavailable");
    function compile(type, source) {
      const shader = gl.createShader(type);
      gl.shaderSource(shader, source);
      gl.compileShader(shader);
      if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
      return shader;
    }
    const program = gl.createProgram();
    const vertex = compile(gl.VERTEX_SHADER, VESSEL_VERTEX);
    const fragment = compile(gl.FRAGMENT_SHADER, VESSEL_FRAGMENT);
    gl.attachShader(program, vertex);
    gl.attachShader(program, fragment);
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
    gl.deleteShader(vertex);
    gl.deleteShader(fragment);
    gl.useProgram(program);

    const uniforms = Object.fromEntries(
      ["uRight", "uUp", "uEye", "uDistance", "uAspect", "uArtwork", "uSeam", "uDual", "uMaterial"]
        .map(name => [name, gl.getUniformLocation(program, name)])
    );
    const bytes = data => typeof data === "string" ? Uint8Array.from(atob(data), char => char.charCodeAt(0)) : data;
    const vertices = gl.createBuffer(), indices = gl.createBuffer();
    gl.bindBuffer(gl.ARRAY_BUFFER, vertices);
    gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, indices);
    for (const [name, size, offset] of [["aPosition", 3, 0], ["aNormal", 3, 6], ["aUv", 2, 12]]) {
      const location = gl.getAttribLocation(program, name);
      gl.enableVertexAttribArray(location);
      gl.vertexAttribPointer(location, size, gl.SHORT, true, 16, offset);
    }

    const textureCanvas = document.createElement("canvas");
    const textureLimit = gl.getParameter(gl.MAX_TEXTURE_SIZE);
    textureCanvas.width = Math.min(4096, textureLimit);
    textureCanvas.height = Math.min(2048, textureLimit);
    gl.activeTexture(gl.TEXTURE0);
    gl.bindTexture(gl.TEXTURE_2D, gl.createTexture());
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.REPEAT);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    gl.enable(gl.DEPTH_TEST);
    gl.clearColor(0, 0, 0, 0);
    gl.uniform1i(uniforms.uDual, input.single ? 0 : 1);
    let painted = null, paintedRevision = -1, meshKey = null, mesh, shadowStart;

    return () => {
      const ratio = Math.min(window.devicePixelRatio || 1, 2);
      const width = Math.max(1, Math.round(canvas.clientWidth * ratio));
      const height = Math.max(1, Math.round(canvas.clientHeight * ratio));
      if (canvas.width !== width) canvas.width = width;
      if (canvas.height !== height) canvas.height = height;
      gl.viewport(0, 0, width, height);
      gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

      const nextMeshKey = model ? "reference" :
        [input.top, input.bottom, input.height, input.upper, input.lower, input.curve].join(",");
      if (meshKey !== nextMeshKey) {
        mesh = model ?? measurementMesh();
        const ground = meshWithShadow(bytes(mesh.vertices));
        shadowStart = ground.shadowStart;
        gl.bufferData(gl.ARRAY_BUFFER, ground.combined, gl.STATIC_DRAW);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, bytes(mesh.indices), gl.STATIC_DRAW);
        meshKey = nextMeshKey;
      }

      const compensated = showCompensation.checked;
      if (painted !== compensated || paintedRevision !== artworkRevision) {
        paintArtwork(textureCanvas, compensated);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, textureCanvas);
        gl.generateMipmap(gl.TEXTURE_2D);
        painted = compensated;
        paintedRevision = artworkRevision;
      }

      const pitch = radians(elevation), yaw = radians(azimuth.valueAsNumber);
      const pitchSin = Math.sin(pitch), pitchCos = Math.cos(pitch);
      const yawSin = Math.sin(yaw), yawCos = Math.cos(yaw);
      gl.uniform3f(uniforms.uRight, yawCos, 0, -yawSin);
      gl.uniform3f(uniforms.uUp, -yawSin * pitchSin, pitchCos, -yawCos * pitchSin);
      gl.uniform3f(uniforms.uEye, yawSin * pitchCos, pitchSin, yawCos * pitchCos);
      gl.uniform1f(uniforms.uDistance, distance);
      gl.uniform1f(uniforms.uAspect, width / height);
      gl.uniform1i(uniforms.uArtwork, 0);
      gl.uniform1f(uniforms.uSeam, seam.checked ? 1 : 0);
      if (elevation > 0) {
        gl.uniform1i(uniforms.uMaterial, 5);
        gl.drawArrays(gl.TRIANGLE_STRIP, shadowStart, 4);
      }
      for (const [first, count, material] of mesh.parts) {
        gl.uniform1i(uniforms.uMaterial, material);
        gl.drawElements(gl.TRIANGLES, count, gl.UNSIGNED_SHORT, first * 2);
      }
    };
  }

  let draw = null, frame = null, frameAnnounced = false;
  function rendererFailed(error) {
    draw = null;
    status.textContent = tr("The 3D preview could not render.", "No se pudo dibujar la vista 3D.");
    document.title = "LightBurn Addons · 3D failed";
    console.warn("3D preview:", error);
  }
  function scheduleDraw() {
    if (frame !== null) return;
    frame = requestAnimationFrame(() => {
      frame = null;
      get("degrees").textContent = azimuth.value + "°";
      if (!draw || !canvas.clientWidth || !canvas.clientHeight) return;
      const render = draw;
      try {
        render();
      } catch (error) {
        rendererFailed(error);
        return;
      }
      if (!frameAnnounced) {
        // The host can uncover the view after WebEngine presents the rendered frame.
        requestAnimationFrame(() => {
          if (frameAnnounced || draw !== render) return;
          document.title = "LightBurn Addons · 3D ready";
          frameAnnounced = true;
        });
      }
    });
  }
  window.updateTaperWarpPreview = parameters => {
    if (parameters.compensate !== input.compensate) showCompensation.checked = parameters.compensate;
    Object.assign(input, parameters);
    artworkRevision++;
    scheduleDraw();
  };
  function startRenderer() {
    try {
      draw = createRenderer();
      scheduleDraw();
    } catch (error) {
      rendererFailed(error);
    }
  }
  function setCamera(degrees, pitch) {
    azimuth.value = Math.round(degrees);
    elevation = clamp(pitch, -70, 79);
    scheduleDraw();
  }
  function zoom(delta) {
    distance = clamp(distance * Math.exp(delta * .0013), 1.9, 5.4);
    scheduleDraw();
  }
  azimuth.addEventListener("input", scheduleDraw);
  seam.addEventListener("change", scheduleDraw);
  showCompensation.addEventListener("change", scheduleDraw);
  get("front").addEventListener("click", () => setCamera(0, levelPitch));
  get("back").addEventListener("click", () => setCamera(180, levelPitch));
  canvas.addEventListener("pointerdown", event => {
    if (event.button !== 0 || drag) return;
    canvas.setPointerCapture(event.pointerId);
    drag = { id: event.pointerId, x: event.clientX, y: event.clientY, angle: azimuth.valueAsNumber, elevation };
  });
  canvas.addEventListener("pointermove", event => {
    if (drag?.id !== event.pointerId) return;
    setCamera(wrapAngle(drag.angle - (event.clientX - drag.x) * .8),
      drag.elevation + (event.clientY - drag.y) * .58);
  });
  for (const type of ["pointerup", "pointercancel", "lostpointercapture"]) {
    canvas.addEventListener(type, event => { if (drag?.id === event.pointerId) drag = null; });
  }
  canvas.addEventListener("wheel", event => {
    event.preventDefault();
    zoom(event.deltaY * ([1, 16, canvas.clientHeight][event.deltaMode] ?? 1));
  }, { passive: false });
  const steps = new Map([["ArrowLeft", [-8, 0]], ["ArrowRight", [8, 0]], ["ArrowUp", [0, 5]], ["ArrowDown", [0, -5]]]);
  canvas.addEventListener("keydown", event => {
    const step = steps.get(event.key);
    if (step) {
      event.preventDefault();
      setCamera(wrapAngle(azimuth.valueAsNumber + step[0]), elevation + step[1]);
    } else if (["+", "=", "-"].includes(event.key)) {
      event.preventDefault();
      zoom(event.key === "-" ? 145 : -145);
    }
  });
  canvas.addEventListener("webglcontextlost", event => {
    event.preventDefault();
    draw = null;
    status.textContent = tr("Restoring the 3D preview…", "Recuperando la vista 3D…");
  });
  canvas.addEventListener("webglcontextrestored", startRenderer);
  document.addEventListener("visibilitychange", () => { if (!document.hidden) scheduleDraw(); });
  new ResizeObserver(scheduleDraw).observe(canvas);
  startRenderer();
})();
