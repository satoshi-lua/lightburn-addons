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
  const pieces = input.single ? { lid: 3.5, ring: 10, base: 13.5 } : { lid: 14, ring: 9.6, base: 20 };
  const dualReference = { height: 108, upper: 61, lower: 24, bottom: 70, curve: .49 };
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

  function vesselScale(fullHeight) {
    return Math.max(176, fullHeight * 1.04, input.top, input.bottom);
  }

  function measurementMesh() {
    const positions = [], faces = [], parts = [];
    const sides = 112, levels = 56;
    const { height, top, bottom } = input;
    const firstY = -pieces.ring - pieces.lid, lastY = height + pieces.base;
    const center = (firstY + lastY) / 2, size = vesselScale(lastY - firstY);
    const crown = top / 2, foot = bottom / 2;
    const endOfShoulder = Math.min(8, height * .2);
    const crest = Math.min(.04, endOfShoulder / 4);
    function radius(y) {
      const taper = diameterAt(y) / 2;
      if (!input.single || y >= endOfShoulder) return taper;
      if (y <= crest) return crown + shoulderOverhang * y / crest;
      return blend(crown + shoulderOverhang, taper, (y - crest) / (endOfShoulder - crest));
    }
    const series = (from, to, segments) =>
      Array.from({ length: segments + 1 }, (_, index) => from + (to - from) * index / segments);
    function strip(rings, material, capNormal = 0) {
      const first = faces.length, vertex = positions.length / 8;
      for (let j = 0; j < rings.length; j++) {
        const [y, r] = rings[j];
        const [low, inner] = rings[Math.max(0, j - 1)], [high, outer] = rings[Math.min(rings.length - 1, j + 1)];
        const slope = capNormal ? 0 : (outer - inner) / (high - low);
        const normal = 1 / Math.hypot(1, slope);
        for (let i = 0; i <= sides; i++) {
          const angle = 2 * Math.PI * i / sides;
          const x = Math.sin(angle), z = Math.cos(angle);
          positions.push(...[
            r * x / size, (center - y) / size, r * z / size,
            capNormal ? 0 : x * normal, capNormal || slope * normal, capNormal ? 0 : z * normal,
            (i / sides - .5) / 2, (y / height - .5) / 2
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
    const joins = input.single ? [crest, endOfShoulder] : [input.upper, height - input.lower];
    const rows = Array.from(new Set([...series(0, height, levels), ...joins])).sort((a, b) => a - b);
    strip(rows.map(y => [y, radius(y)]), 0);
    strip([[-pieces.ring, crown], [0, crown]], 1);
    const lip = Math.min(.8, crown / 12);
    strip([[firstY, crown - lip], [firstY + pieces.lid * .24, crown], [-pieces.ring, crown]], 4);
    strip([[firstY, 0], [firstY, crown - lip]], 4, 1);
    const baseRadius = input.single ? foot : Math.max(foot - .25, foot * .9);
    const bevel = Math.min(1.4, baseRadius / 8);
    strip([[height, foot], [height + pieces.base * .15, baseRadius],
      [lastY - pieces.base * .15, baseRadius], [lastY, baseRadius - bevel]], 1);
    strip([[lastY, baseRadius - bevel], [lastY, 0]], 1, -1);
    return { vertices: new Int16Array(positions), indices: new Uint16Array(faces), parts };
  }

  const unit = 32767;
  const blend = (first, last, t) => first + (last - first) * t;
  const pack = value => Math.round(clamp(value, -1, 1) * unit);
  const collarLipDepth = .15;
  const shoulderOverhang = .1;

  function decodeReference(model) {
    const bytes = text => Uint8Array.from(atob(text), char => char.charCodeAt(0));
    const vertices = new Int16Array(bytes(model.vertices).buffer);
    const indices = new Uint16Array(bytes(model.indices).buffer);
    const countVertices = vertices.length / 8;
    if (!Number.isInteger(countVertices) || countVertices < 3 ||
        (!input.single && countVertices + 127 * 97 > 65536) || indices.some(index => index >= countVertices) ||
        !model.parts.every(([start, count]) => Number.isInteger(start) && start >= 0 &&
          Number.isInteger(count) && count > 0 && start + count <= indices.length)) {
      throw new Error("Invalid reference mesh");
    }
    const [start, count] = model.parts.find(part => part[2] === 0);
    const outer = new Map();
    for (let face = start; face < start + count; face++) {
      const vertex = indices[face] * 8;
      const height = vertices[vertex + 1];
      const radius = Math.hypot(vertices[vertex], vertices[vertex + 2]);
      outer.set(height, Math.max(outer.get(height) ?? 0, radius));
    }
    const outline = Array.from(outer).sort((a, b) => b[0] - a[0]);
    if (outline.length < 2) throw new Error("Reference mesh has no paintable body");
    const crown = outline[0][0];
    const height = input.single ? 143 : dualReference.height;
    const factor = height / (crown - outline.at(-1)[0]);
    const toY = word => (crown - word) * factor;
    const rings = outline.map(([y, radius]) => [toY(y), radius * factor]);
    let first = Infinity, last = -Infinity;
    for (let i = 1; i < vertices.length; i += 8) {
      const y = toY(vertices[i]);
      first = Math.min(first, y);
      last = Math.max(last, y);
    }
    let ringTop = 0, collarLipRadius = 0;
    const trim = new Uint8Array(vertices.length / 8);
    const trimRadius = [0, 0, 0];
    if (input.single) {
      for (const [start, count, material] of model.parts) {
        const piece = material === 1 ? 1 : material === 4 ? 2 : 0;
        if (!piece) continue;
        for (let face = start; face < start + count; face++) {
          const index = indices[face], at = index * 8;
          const y = toY(vertices[at + 1]);
          if (y > 0) continue;
          const radius = factor * Math.hypot(vertices[at], vertices[at + 2]);
          trim[index] = piece;
          trimRadius[piece] = Math.max(trimRadius[piece], radius);
          if (piece === 1) {
            ringTop = Math.min(ringTop, y);
            if (y >= -collarLipDepth) collarLipRadius = Math.max(collarLipRadius, radius);
          }
        }
      }
    }
    if ((input.single && ringTop >= 0) || rings[0][1] <= 0 || rings.at(-1)[1] <= 0 ||
        (!input.single && rings[0][1] <= rings.at(-1)[1])) throw new Error("Invalid reference vessel dimensions");
    return { vertices, indices, parts: model.parts, rings, height, factor, toY, first, last,
      ringTop, trim, trimRadius, collarLipRadius };
  }

  function radiusAt(rings, y) {
    const end = rings.findIndex(ring => ring[0] >= y);
    if (end === 0) return rings[0][1];
    if (end < 0) return rings.at(-1)[1];
    const [y0, r0] = rings[end - 1], [y1, r1] = rings[end];
    return blend(r0, r1, (y - y0) / (y1 - y0));
  }

  function shapeMapping(reference) {
    const { height, top, bottom, upper, lower, curve } = input;
    const refHeight = reference.height;
    const topRadius = reference.rings[0][1], bottomRadius = reference.rings.at(-1)[1];
    if (input.single) {
      function outputY(y) {
        if (y < reference.ringTop) {
          const fraction = (y - reference.first) / (reference.ringTop - reference.first);
          return blend(-pieces.ring - pieces.lid, -pieces.ring, fraction);
        }
        if (y <= 0) return y * pieces.ring / -reference.ringTop;
        if (y <= refHeight) return y * height / refHeight;
        return height + pieces.base * (y - refHeight) / (reference.last - refHeight);
      }
      function radialScale(y) {
        const fullScale = blend(top / (2 * topRadius), bottom / (2 * bottomRadius), clamp(y / refHeight, 0, 1));
        const distance = outputY(y);
        const end = Math.min(height * .2, 22);
        if (distance <= 0 || distance >= end) return fullScale;
        const t = clamp((distance - 8) / (end - 8), 0, 1);
        const currentRadius = radiusAt(reference.rings, y);
        const limited = Math.min(fullScale, (top / 2 + shoulderOverhang) / currentRadius);
        return blend(limited, fullScale, t * t * (3 - 2 * t));
      }
      return { outputY, radialScale };
    }

    const baseline = dualReference;
    const refStart = baseline.upper, refEnd = refHeight - baseline.lower;
    const transition = height - upper - lower;
    function outputY(y) {
      if (y <= 0) return y;
      if (y <= refStart) return upper * y / refStart;
      if (y <= refEnd) return upper + transition * (y - refStart) / (refEnd - refStart);
      if (y <= refHeight) return height - lower + lower * (y - refEnd) / (refHeight - refEnd);
      return y + height - refHeight;
    }
    function outerRadius(y) {
      const t = clamp((y - upper) / transition, 0, 1);
      const refY = blend(refStart, refEnd, t);
      const fromScan = clamp((topRadius - radiusAt(reference.rings, refY)) / (topRadius - bottomRadius), 0, 1);
      const smooth = t ** 3 * (t * (6 * t - 15) + 10);
      const calibration = baseline.curve;
      const progress = curve <= calibration ? blend(t, fromScan, curve / calibration)
        : blend(fromScan, smooth, (curve - calibration) / (1 - calibration));
      return blend(top / 2, bottom / 2, progress);
    }
    function radialScale(y) {
      if (y <= 0) return top / (2 * topRadius);
      if (y > refHeight) return (bottom - .5) / (baseline.bottom - .5);
      return outerRadius(outputY(y)) / radiusAt(reference.rings, y);
    }
    return { outputY, radialScale, outerRadius };
  }

  function calibratedMesh(reference) {
    const { outputY, radialScale, outerRadius } = shapeMapping(reference);
    const first = outputY(reference.first), last = outputY(reference.last);
    const center = (first + last) / 2;
    const scale = vesselScale(last - first);
    const vertices = [];
    const indices = Array.from(reference.indices);
    const parts = reference.parts.slice();
    const transforms = new Map();
    const step = .007;
    const referenceTop = reference.rings[0][1];
    const shoulder = referenceTop * .94;
    const compressionFor = radius => radius > referenceTop
      ? 1 / (referenceTop - shoulder) - 1 / (radius - shoulder) : 0;
    const trimCompression = reference.trimRadius.map(compressionFor);
    const lipCompression = compressionFor(reference.collarLipRadius);

    for (let i = 0; i < reference.vertices.length; i += 8) {
      const v = reference.vertices;
      let x = v[i] * reference.factor, z = v[i + 2] * reference.factor;
      let sourceX = v[i + 3], sourceZ = v[i + 5];
      const oldY = reference.toY(v[i + 1]);
      const trim = input.single ? reference.trim[i / 8] : 0;
      const lipBlend = trim === 1 ? clamp((oldY + .85) / (.85 - collarLipDepth), 0, 1) : 0;
      const compression = blend(trimCompression[trim], lipCompression, lipBlend);
      if (compression) {
        const radius = Math.hypot(x, z);
        if (radius > shoulder) {
          // Fit the outside edge to the common diameter while preserving the inset and its details.
          const offset = radius - shoulder;
          const denominator = 1 + compression * offset;
          const angularScale = Math.min(referenceTop, shoulder + offset / denominator) / radius;
          const dx = x / radius, dz = z / radius;
          const radialNormal = (sourceX * dx + sourceZ * dz) * denominator ** 2;
          const angularNormal = (sourceZ * dx - sourceX * dz) / angularScale;
          sourceX = radialNormal * dx - angularNormal * dz;
          sourceZ = radialNormal * dz + angularNormal * dx;
          x *= angularScale;
          z *= angularScale;
        }
      }
      if (!transforms.has(oldY)) {
        const y = outputY(oldY);
        const radial = radialScale(oldY);
        const radialSlope = (radialScale(oldY + step) - radialScale(oldY - step)) / (2 * step);
        const vertical = Math.max(.025, (outputY(oldY + step) - outputY(oldY - step)) / (2 * step));
        transforms.set(oldY, { y, radial, radialSlope, vertical });
      }
      const { y, radial, radialSlope, vertical } = transforms.get(oldY);
      // Inverse transpose of the axis/radius mapping keeps the original molded details lit correctly.
      const nx = sourceX / radial;
      const nz = sourceZ / radial;
      const ny = (v[i + 4] + radialSlope * (x * nx + z * nz)) / vertical;
      const magnitude = Math.hypot(nx, ny, nz) || 1;
      vertices.push(pack(x * radial / scale), pack((center - y) / scale), pack(z * radial / scale),
        pack(nx / magnitude), pack(ny / magnitude), pack(nz / magnitude), v[i + 6],
        pack((y / input.height - .5) / 2));
    }

    // Resample only the painted Dual surface so either join can move independently.
    // Its reference radius curve comes from the original mesh. The lid, steel and interior keep their original faces.
    if (outerRadius) {
      const sides = 96;
      const seams = [0, input.upper, input.height - input.lower, input.height];
      const rows = [0];
      for (let section = 1; section < seams.length; section++) {
        if (seams[section] <= seams[section - 1]) continue;
        for (let j = 1; j <= 42; j++) rows.push(blend(seams[section - 1], seams[section], j / 42));
      }
      const vertex = vertices.length / 8, firstFace = indices.length;
      for (let row = 0; row < rows.length; row++) {
        const y = rows[row], radius = outerRadius(y);
        const slope = (outerRadius(y + .15) - outerRadius(y - .15)) / .3;
        const normal = 1 / Math.hypot(1, slope);
        for (let side = 0; side <= sides; side++) {
          const fraction = side / sides, theta = 2 * Math.PI * fraction;
          const x = Math.sin(theta), z = Math.cos(theta);
          vertices.push(pack(radius * x / scale), pack((center - y) / scale), pack(radius * z / scale),
            pack(x * normal), pack(slope * normal), pack(z * normal), pack((fraction - .5) / 2),
            pack((y / input.height - .5) / 2));
          if (row > 0 && side < sides) {
            const a = vertex + (row - 1) * (sides + 1) + side, b = a + sides + 1;
            indices.push(a, b, a + 1, a + 1, b, b + 1);
          }
        }
      }
      parts[parts.findIndex(part => part[2] === 0)] = [firstFace, indices.length - firstFace, 0];
    }
    return { vertices: new Int16Array(vertices), indices: new Uint16Array(indices), parts };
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
    "    vec3 coat = vec3(0.047,0.049,0.052);",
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
    let reference;
    if (model) {
      try { reference = decodeReference(model); }
      catch (error) { console.warn("3D reference mesh:", error); }
    }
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

      const nextMeshKey = [input.top, input.bottom, input.height, input.upper, input.lower, input.curve].join(",");
      if (meshKey !== nextMeshKey) {
        mesh = reference ? calibratedMesh(reference) : measurementMesh();
        const ground = meshWithShadow(mesh.vertices);
        shadowStart = ground.shadowStart;
        gl.bufferData(gl.ARRAY_BUFFER, ground.combined, gl.STATIC_DRAW);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, mesh.indices, gl.STATIC_DRAW);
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
