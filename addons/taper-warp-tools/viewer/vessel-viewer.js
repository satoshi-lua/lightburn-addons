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
  const scenePicker = get("scene"), vignette = get("vignette");
  const studioScenes = ["mist", "gallery", "graphite"];
  const colorPicker = get("vessel-color"), exportButton = get("export-png"), exportViewsButton = get("export-views");
  const exportFacesButton = get("export-faces"), facePanel = get("faces"), swapFaces = get("face-swap"), alignFaces = get("face-align");
  const exportVideoButton = get("export-video"), cancelVideoButton = get("cancel-video");
  const videoProgress = get("video-progress");
  const exportStatus = get("export-status");
  colorPicker.value = /^#[0-9a-f]{6}$/i.test(input.color ?? "") ? input.color : "#0c0d0d";
  scenePicker.value = studioScenes.includes(input.scene) ? input.scene : "mist";
  vignette.checked = input.vignette !== false;
  const readyTitle = "LightBurn Addons · 3D ready";
  const focal = 4.15;
  const exportSize = 1600;
  showCompensation.checked = input.compensate !== false;
  const pointStride = input.pointStride ?? 4;
  const designs = (input.designs ?? []).map(design => ({ ...design, paths: input.paths.slice(design.start, design.end) }));
  const faceControls = ["front", "back"].map(name => ({
    button: get("face-" + name), thumb: get(name + "-thumb"), offset: get(name + "-offset"), value: get(name + "-value")
  }));
  const unitScale = input.unitScale || 1;
  const displayUnit = Math.abs(unitScale - 1) < .0001 ? "mm" : "in";
  const numberFormat = new Intl.NumberFormat(input.english ? "en" : "es", { maximumFractionDigits: displayUnit === "mm" ? 2 : 4 });
  const angleOfFace = [0, 180];
  const orbitFaceButtons = [get("front"), get("back")];
  let frontDesign = 0;
  const designOffsets = [null, null];
  let artworkRevision = 0;
  const levelPitch = 0;
  let elevation = levelPitch, distance = 2.8, drag = null;

  if (!input.english) {
    document.documentElement.lang = "es";
    document.querySelectorAll("[data-es]").forEach(item => { item.textContent = item.dataset.es; });
    videoProgress.setAttribute("aria-label", "Progreso de la exportación de video");
    facePanel.setAttribute("aria-label", "Frente y reverso");
    faceControls[0].button.title = "Ver frente";
    faceControls[1].button.title = "Ver reverso";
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


  function traceArtwork(paths, project) {
    const layers = new Map();
    let skippedOpen = false;
    for (const { layer, fill, stroke, points } of paths) {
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
          const [u, v] = project(points[i + 1], points[i + 2]);
          if (i === start) contour.moveTo(u, v);
          else contour.lineTo(u, v);
        }
        if (closed) contour.closePath();
        if (fill && closed) filled.addPath(contour);
        if (stroke) outlined.addPath(contour);
      }
    }
    return { layers, skippedOpen };
  }

  function fillArtwork(ctx, layers) {
    for (const { filled, outlined } of layers.values()) {
      ctx.fill(filled, "evenodd");
      ctx.stroke(outlined);
    }
  }

  const pairActive = () => input.pair && designs.length === 2;
  const indexOnFace = face => face ? 1 - frontDesign : frontDesign;

  function paintArtwork(textureCanvas, compensated) {
    const { width, height } = textureCanvas;
    const ctx = textureCanvas.getContext("2d");
    ctx.fillStyle = "#000";
    ctx.fillRect(0, 0, width, height);
    ctx.lineWidth = 2.2;
    ctx.lineJoin = ctx.lineCap = "round";
    ctx.fillStyle = ctx.strokeStyle = "#fff";
    const circumference = Math.PI * Math.max(input.top, input.bottom);
    const placements = pairActive() ? angleOfFace.map((angle, face) => {
      const index = indexOnFace(face);
      return { ...designs[index], offset: designOffsets[index], around: angle / 360 * circumference };
    }) : [{ paths: input.paths, center: 0, top: 0, offset: input.offset, around: 0 }];
    const artwork = placements.map(placement => {
      let left = Infinity, right = -Infinity;
      const traced = traceArtwork(placement.paths, (sourceX, sourceY) => {
        const y = sourceY - placement.top + placement.offset;
        const x = (sourceX - placement.center) * (compensated ? compensationAt(y) : 1);
        left = Math.min(left, x);
        right = Math.max(right, x);
        return [(x + placement.around) / circumference * width, y / input.height * height];
      });
      return { ...traced, left, right };
    });
    const messages = [];
    if (artwork.some(art => art.right - art.left > circumference)) {
      messages.push(tr("The design is wider than one revolution. The preview shows one turn around the vessel.",
        "El diseño supera una vuelta. La vista muestra una vuelta alrededor del recipiente."));
    }
    if (placements.length === 2) {
      const [front, back] = placements;
      const [frontSpan, backSpan] = artwork;
      const sameHeight = front.offset < back.offset + back.height && back.offset < front.offset + front.height;
      if (sameHeight && Math.max(frontSpan.right - backSpan.left, backSpan.right - frontSpan.left) > circumference / 2) {
        messages.push(tr("The designs may overlap around the vessel.", "Los diseños podrían superponerse alrededor del termo."));
      }
    }
    if (artwork.some(art => art.skippedOpen)) {
      messages.push(tr("Fill requires closed contours. Open paths on fill-only layers are omitted.",
        "El relleno requiere contornos cerrados. Los trazados abiertos de esas capas se omiten."));
    }
    status.textContent = messages.join(" ");
    for (const tile of [-1, 0, 1]) {
      ctx.setTransform(1, 0, 0, 1, tile * width, 0);
      for (const face of artwork) fillArtwork(ctx, face.layers);
    }
    ctx.resetTransform();
  }

  function paintThumbnail(canvas, design) {
    const ctx = canvas.getContext("2d");
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.fillStyle = ctx.strokeStyle = "#263f56";
    ctx.lineWidth = 2;
    ctx.lineJoin = ctx.lineCap = "round";
    const scale = Math.min((canvas.width - 10) / design.width, (canvas.height - 10) / design.height);
    const { layers } = traceArtwork(design.paths, (x, y) => [
      canvas.width / 2 + (x - design.center) * scale,
      canvas.height / 2 + (y - design.top - design.height / 2) * scale
    ]);
    fillArtwork(ctx, layers);
  }

  function refreshFaces(redrawThumbnails = false) {
    const pair = pairActive();
    facePanel.hidden = exportFacesButton.hidden = !pair;
    orbitFaceButtons.forEach(button => { button.hidden = pair; });
    if (!pair) return;
    faceControls.forEach((control, face) => {
      const index = indexOnFace(face);
      const design = designs[index], maximum = Math.max(0, input.height - design.height);
      designOffsets[index] = clamp(designOffsets[index] ?? maximum / 2, 0, maximum);
      control.offset.max = maximum;
      control.offset.value = designOffsets[index];
      control.value.value = numberFormat.format(designOffsets[index] * unitScale) + " " + displayUnit;
      if (redrawThumbnails) {
        const dimensions = [design.width, design.height].map(value => numberFormat.format(value * unitScale));
        const name = face ? tr("View back", "Ver reverso") : tr("View front", "Ver frente");
        control.button.title = name + " · " + dimensions.join(" × ") + " " + displayUnit;
        paintThumbnail(control.thumb, design);
      }
    });
  }

  function changeFaceLayout(redrawThumbnails = false) {
    refreshFaces(redrawThumbnails);
    artworkRevision++;
    scheduleDraw();
  }

  const VESSEL_VERTEX = `
    precision highp float;
    attribute vec3 aPosition, aNormal;
    attribute vec2 aUv;
    uniform vec3 uRight, uUp, uEye;
    uniform float uDistance, uAspect, uGround, uMirror;
    varying vec3 vPosition, vNormal;
    varying vec2 vUv;
    void main() {
      vPosition = aPosition;
      vNormal = aNormal;
      vUv = aUv * 2.0 + 0.5;
      vec3 world = aPosition;
      world.y = mix(world.y, 2.0 * uGround - world.y, uMirror);
      float depth = uDistance - dot(uEye, world);
      float lens = ${focal.toFixed(2)} * min(uAspect, 1.0);
      gl_Position = vec4(lens * dot(uRight, world) / uAspect,
                         lens * dot(uUp, world), 1.01835 * depth - 0.20183, depth);
    }
  `;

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
    return { combined, shadowStart: packed.length / wordsPerVertex, foot: foot / unit, floor: (bottom - 48) / unit };
  }

  function camera(angle, pitchDegrees = elevation) {
    const pitch = radians(pitchDegrees), yaw = radians(angle);
    const pitchSin = Math.sin(pitch), pitchCos = Math.cos(pitch);
    const yawSin = Math.sin(yaw), yawCos = Math.cos(yaw);
    return { right: [yawCos, 0, -yawSin], up: [-yawSin * pitchSin, pitchCos, -yawCos * pitchSin],
      eye: [yawSin * pitchCos, pitchSin, yawCos * pitchCos] };
  }

  function exportDistance(vertices, angles, pitch) {
    // Fit all projected vertices with a small guard band. Use the same scale for every image in the set.
    let required = .25;
    const guard = .94;
    for (const angle of angles) {
      const { right, up, eye } = camera(angle, pitch);
      for (let i = 0; i < vertices.length; i += 8) {
        const x = vertices[i] / unit, y = vertices[i + 1] / unit, z = vertices[i + 2] / unit;
        const horizontal = Math.abs(x * right[0] + y * right[1] + z * right[2]);
        const vertical = Math.abs(x * up[0] + y * up[1] + z * up[2]);
        const depth = x * eye[0] + y * eye[1] + z * eye[2];
        required = Math.max(required, depth + Math.max(.25, focal * Math.max(horizontal, vertical) / guard));
      }
    }
    return required;
  }

  function videoDistance(vertices, aspect) {
    // Fit a level camera through a full turn. Use one distance to avoid zooming as the vessel rotates.
    const guard = .82;
    const horizontalFit = Math.hypot(1, focal / guard);
    let required = .25;
    for (let i = 0; i < vertices.length; i += 8) {
      const radius = Math.hypot(vertices[i], vertices[i + 2]) / unit;
      const height = Math.abs(vertices[i + 1]) / unit;
      required = Math.max(required, radius * horizontalFit, radius + Math.max(.25, focal * aspect * height / guard));
    }
    return required;
  }

  function liveDistance(vertices, cameraAxes, focalX, focalY) {
    const { right, up, eye } = cameraAxes;
    let required = 3.15;
    for (let i = 0; i < vertices.length; i += 8) {
      const x = vertices[i] / unit, y = vertices[i + 1] / unit, z = vertices[i + 2] / unit;
      const horizontal = Math.abs(x * right[0] + y * right[1] + z * right[2]) * focalX;
      const vertical = Math.abs(x * up[0] + y * up[1] + z * up[2]) * focalY;
      const depth = x * eye[0] + y * eye[1] + z * eye[2];
      required = Math.max(required, depth + Math.max(.25, horizontal / .83, vertical / .82));
    }
    return required * distance / 2.8;
  }

  function cropExport() {
    const copy = document.createElement("canvas");
    copy.width = canvas.width;
    copy.height = canvas.height;
    const ctx = copy.getContext("2d");
    ctx.drawImage(canvas, 0, 0);
    const { data } = ctx.getImageData(0, 0, copy.width, copy.height);
    let left = copy.width, top = copy.height, right = -1, bottom = -1;
    for (let y = 0; y < copy.height; y++) {
      for (let x = 0, alpha = (y * copy.width) * 4 + 3; x < copy.width; x++, alpha += 4) {
        if (!data[alpha]) continue;
        left = Math.min(left, x);
        top = Math.min(top, y);
        right = Math.max(right, x);
        bottom = y;
      }
    }
    if (right < left) throw new Error("The rendered vessel is empty.");
    const cropped = document.createElement("canvas");
    cropped.width = right - left + 1;
    cropped.height = bottom - top + 1;
    cropped.getContext("2d").drawImage(copy, left, top, cropped.width, cropped.height, 0, 0, cropped.width, cropped.height);
    const prefix = "data:image/png;base64,";
    const png = cropped.toDataURL("image/png");
    if (!png.startsWith(prefix)) throw new Error("Could not encode the exported PNG.");
    return png.slice(prefix.length);
  }

  function createRenderer() {
    const gl = canvas.getContext("webgl", { antialias: true, alpha: true, depth: true });
    if (!gl) throw new Error("WebGL unavailable");
    const highPrecision = gl.getShaderPrecisionFormat(gl.FRAGMENT_SHADER, gl.HIGH_FLOAT).precision > 0;
    function compile(type, source) {
      const shader = gl.createShader(type);
      gl.shaderSource(shader, highPrecision ? source : source.replace("precision highp float;", "precision mediump float;"));
      gl.compileShader(shader);
      if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(shader));
      return shader;
    }
    const program = gl.createProgram();
    const vertex = compile(gl.VERTEX_SHADER, VESSEL_VERTEX);
    const fragment = compile(gl.FRAGMENT_SHADER, vesselStudio.fragment);
    gl.attachShader(program, vertex);
    gl.attachShader(program, fragment);
    gl.linkProgram(program);
    if (!gl.getProgramParameter(program, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(program));
    gl.deleteShader(vertex);
    gl.deleteShader(fragment);
    gl.useProgram(program);

    const uniforms = Object.fromEntries(
      ["uRight", "uUp", "uEye", "uDistance", "uAspect", "uArtwork", "uSeam", "uDual", "uMaterial", "uCoat",
        "uEnvironment", "uFoot", "uGround", "uMirror", "uReflection", "uViewport"]
        .map(name => [name, gl.getUniformLocation(program, name)])
    );
    const drawScenery = vesselStudio.createScenery(gl, compile);
    const drawReflection = vesselStudio.createFloorReflection(gl, vesselStudio.createEnvironment(gl));
    gl.uniform1i(uniforms.uEnvironment, 1);
    gl.uniform1i(uniforms.uReflection, 2);
    let reference;
    if (model) {
      try { reference = decodeReference(model); }
      catch (error) { console.warn("3D reference mesh:", error); }
    }
    const vertices = gl.createBuffer(), indices = gl.createBuffer();
    const attributes = [["aPosition", 3, 0], ["aNormal", 3, 6], ["aUv", 2, 12]]
      .map(([name, size, offset]) => [gl.getAttribLocation(program, name), size, offset]);
    function bindMesh() {
      gl.bindBuffer(gl.ARRAY_BUFFER, vertices);
      gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, indices);
      for (const [location, size, offset] of attributes) {
        gl.enableVertexAttribArray(location);
        gl.vertexAttribPointer(location, size, gl.SHORT, true, 16, offset);
      }
    }
    bindMesh();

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
    const anisotropic = gl.getExtension("EXT_texture_filter_anisotropic");
    if (anisotropic) {
      const maximum = gl.getParameter(anisotropic.MAX_TEXTURE_MAX_ANISOTROPY_EXT);
      gl.texParameterf(gl.TEXTURE_2D, anisotropic.TEXTURE_MAX_ANISOTROPY_EXT, Math.min(8, maximum));
    }
    gl.enable(gl.DEPTH_TEST);
    gl.clearColor(0, 0, 0, 0);
    gl.uniform1i(uniforms.uDual, input.single ? 0 : 1);
    let painted = null, paintedRevision = -1, meshKey = null, mesh, shadowStart, floor;

    function drawVessel() {
      for (const [first, count, material] of mesh.parts) {
        gl.uniform1i(uniforms.uMaterial, material);
        gl.drawElements(gl.TRIANGLES, count, gl.UNSIGNED_SHORT, first * 2);
      }
    }

    return (preview = null) => {
      const cssWidth = Math.max(1, canvas.clientWidth), cssHeight = Math.max(1, canvas.clientHeight);
      const ratio = Math.min(Math.max(1.75, Math.min(window.devicePixelRatio || 1, 2)),
        Math.sqrt(3600000 / (cssWidth * cssHeight)), textureLimit / Math.max(cssWidth, cssHeight));
      const width = preview?.width ?? (preview ? exportSize : Math.max(1, Math.round(cssWidth * ratio)));
      const height = preview?.height ?? (preview ? exportSize : Math.max(1, Math.round(cssHeight * ratio)));
      if (canvas.width !== width) canvas.width = width;
      if (canvas.height !== height) canvas.height = height;
      gl.viewport(0, 0, width, height);
      gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);

      const nextMeshKey = [input.top, input.bottom, input.height, input.upper, input.lower, input.curve].join(",");
      if (meshKey !== nextMeshKey) {
        mesh = reference ? calibratedMesh(reference) : measurementMesh();
        const ground = meshWithShadow(mesh.vertices);
        shadowStart = ground.shadowStart;
        floor = ground.floor;
        gl.uniform1f(uniforms.uGround, floor);
        gl.uniform1f(uniforms.uFoot, ground.foot);
        gl.bufferData(gl.ARRAY_BUFFER, ground.combined, gl.STATIC_DRAW);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, mesh.indices, gl.STATIC_DRAW);
        meshKey = nextMeshKey;
      }

      const video = preview?.video;
      const compensated = video ? video.compensated : showCompensation.checked;
      if (painted !== compensated || paintedRevision !== artworkRevision) {
        paintArtwork(textureCanvas, compensated);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, textureCanvas);
        gl.generateMipmap(gl.TEXTURE_2D);
        painted = compensated;
        paintedRevision = artworkRevision;
      }

      const pitch = video ? levelPitch : preview?.pitch ?? elevation;
      const axes = camera(preview ? preview.angle : azimuth.valueAsNumber, pitch);
      const { right, up, eye } = axes;
      gl.uniform3f(uniforms.uRight, ...right);
      gl.uniform3f(uniforms.uUp, ...up);
      gl.uniform3f(uniforms.uEye, ...eye);
      const color = video ? video.color : colorPicker.value;
      gl.uniform3f(uniforms.uCoat, ...[1, 3, 5].map(i => parseInt(color.slice(i, i + 2), 16) / 255));
      const aspect = width / height;
      const focalY = focal * Math.min(aspect, 1), focalX = focalY / aspect;
      let viewDistance;
      if (video) {
        video.distance ??= videoDistance(mesh.vertices, aspect);
        viewDistance = video.distance;
      } else if (preview) {
        viewDistance = exportDistance(mesh.vertices, preview.angles, pitch);
      } else {
        viewDistance = liveDistance(mesh.vertices, axes, focalX, focalY);
      }
      gl.uniform1f(uniforms.uDistance, viewDistance);
      gl.uniform1f(uniforms.uAspect, aspect);
      gl.uniform1i(uniforms.uArtwork, 0);
      gl.uniform1f(uniforms.uSeam, !preview && seam.checked ? 1 : 0);
      if (!preview || video) {
        const showFloor = eye[1] * viewDistance > floor + .015;
        if (showFloor) {
          drawReflection(width, height, () => {
            gl.uniform1f(uniforms.uMirror, 1);
            try { drawVessel(); }
            finally { gl.uniform1f(uniforms.uMirror, 0); }
          });
        }
        drawScenery({ ...axes, focal: [focalX, focalY], distance: viewDistance, floor,
          stage: studioScenes.indexOf(video?.scene ?? scenePicker.value), vignette: Number(video?.vignette ?? vignette.checked) });
        gl.useProgram(program);
        bindMesh();
        if (showFloor) {
          gl.uniform2f(uniforms.uViewport, width, height);
          gl.enable(gl.BLEND);
          gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
          gl.uniform1i(uniforms.uMaterial, 5);
          gl.drawArrays(gl.TRIANGLE_STRIP, shadowStart, 4);
          gl.disable(gl.BLEND);
        }
      }
      drawVessel();
    };
  }

  let draw = null, frame = null, frameAnnounced = false;
  let exportFrames = null, exporting = false, videoExport = null;
  function refreshExportControls() {
    const disabled = !frameAnnounced || !input.exportAvailable || exporting;
    exportButton.disabled = disabled;
    exportViewsButton.disabled = disabled;
    exportFacesButton.disabled = disabled || !pairActive();
    exportVideoButton.disabled = disabled;
    colorPicker.disabled = exporting;
    scenePicker.disabled = exporting;
    vignette.disabled = exporting;
    showCompensation.disabled = Boolean(videoExport);
    swapFaces.disabled = alignFaces.disabled = exporting;
    faceControls.forEach(control => { control.offset.disabled = exporting; });
  }
  window.vesselExportPart = (index, offset, count) => {
    const image = videoExport?.index === index ? videoExport.frame : exportFrames?.[index];
    if (!image) return "";
    return count ? image.slice(offset, offset + count) : String(image.length);
  };
  window.finishVesselExport = result => {
    const previousVideo = videoExport;
    videoExport = null;
    exportFrames = null;
    exporting = false;
    cancelVideoButton.hidden = true;
    videoProgress.hidden = true;
    if (previousVideo?.pending) window.updateTaperWarpPreview(previousVideo.pending);
    if (frameAnnounced) document.title = readyTitle;
    exportStatus.textContent = {
      saved: previousVideo ? tr("MP4 saved.", "Video MP4 guardado.") : tr("PNG export saved.", "Exportación PNG guardada."),
      error: previousVideo ? tr("Could not export the MP4 video.", "No se pudo exportar el video MP4.") :
        tr("Could not export the PNG preview.", "No se pudo exportar la vista PNG.")
    }[result] ?? "";
    refreshExportControls();
  };
  function exportPreviews(kind) {
    if (!draw || !frameAnnounced || !input.exportAvailable || exporting) return;
    if (kind === "faces" && !pairActive()) return;
    exporting = true;
    exportStatus.textContent = tr("Preparing export…", "Preparando exportación…");
    refreshExportControls();
    const angles = kind === "faces" ? angleOfFace : kind === "multiple" ? [0, 90, 180, 270] : [azimuth.valueAsNumber];
    const pitch = kind === "faces" ? levelPitch : elevation;
    try {
      try {
        exportFrames = angles.map(angle => {
          draw({ angle, angles, pitch });
          return cropExport();
        });
      } finally {
        draw();
      }
      document.title = {
        faces: "LightBurn Addons · Export both faces",
        multiple: "LightBurn Addons · Export multiple previews",
        single: "LightBurn Addons · Export preview"
      }[kind];
    } catch (error) {
      window.finishVesselExport("error");
      console.warn("PNG export:", error);
    }
  }
  function startVideoExport() {
    if (!draw || !frameAnnounced || !input.exportAvailable || exporting) return;
    const copy = document.createElement("canvas");
    videoExport = { color: colorPicker.value, compensated: showCompensation.checked,
      scene: scenePicker.value, vignette: vignette.checked, copy, index: -1, frame: "" };
    exporting = true;
    cancelVideoButton.disabled = false;
    exportStatus.textContent = tr("Preparing video…", "Preparando video…");
    refreshExportControls();
    document.title = "LightBurn Addons · Export 360 video";
  }
  window.renderVesselVideoFrame = (index, count, width, height) => {
    const video = videoExport;
    if (!draw || !video) return "";
    try {
      const { copy } = video;
      if (index === 0) {
        copy.width = width;
        copy.height = height;
        cancelVideoButton.hidden = false;
        videoProgress.max = count;
        videoProgress.hidden = false;
        exportStatus.textContent = tr("Exporting video…", "Exportando video…");
      }
      const ctx = copy.getContext("2d");
      ctx.imageSmoothingQuality = "high";
      try {
        const scale = 4 / 3;
        draw({ angle: index * 360 / count, width: Math.round(width * scale), height: Math.round(height * scale), video });
        ctx.drawImage(canvas, 0, 0, width, height);
      } finally {
        draw();
      }
      const prefix = "data:image/jpeg;base64,";
      const jpeg = copy.toDataURL("image/jpeg", .94);
      if (!jpeg.startsWith(prefix)) throw new Error("Could not encode the video frame.");
      video.frame = jpeg.slice(prefix.length);
      video.index = index;
      videoProgress.value = index + 1;
      return String(video.frame.length);
    } catch (error) {
      console.warn("Video export:", error);
      return "";
    }
  };
  function rendererFailed(error) {
    draw = null;
    frameAnnounced = false;
    refreshExportControls();
    status.textContent = tr("The 3D preview could not render.", "No se pudo dibujar la vista 3D.");
    document.title = "LightBurn Addons · 3D failed";
    console.warn("3D preview:", error);
  }
  function scheduleDraw() {
    if (frame !== null) return;
    frame = requestAnimationFrame(() => {
      frame = null;
      get("degrees").textContent = azimuth.value + "°";
      for (const [face, control] of faceControls.entries()) {
        control.button.setAttribute("aria-pressed", String(angleOfFace[face] === Math.abs(azimuth.valueAsNumber)));
      }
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
          frameAnnounced = true;
          refreshExportControls();
          document.title = readyTitle;
        });
      }
    });
  }
  window.updateTaperWarpPreview = parameters => {
    if (videoExport) {
      videoExport.pending = parameters;
      return;
    }
    if (parameters.compensate !== input.compensate) showCompensation.checked = parameters.compensate;
    const modeChanged = parameters.pair !== undefined && parameters.pair !== input.pair;
    Object.assign(input, parameters);
    refreshFaces(modeChanged);
    refreshExportControls();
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
  colorPicker.addEventListener("input", scheduleDraw);
  colorPicker.addEventListener("change", () => {
    scheduleDraw();
    document.title = "LightBurn Addons · Vessel color " + colorPicker.value;
  });
  function saveStudio() {
    scheduleDraw();
    document.title = "LightBurn Addons · Vessel studio " + scenePicker.value + ":" + Number(vignette.checked);
  }
  scenePicker.addEventListener("change", saveStudio);
  vignette.addEventListener("change", saveStudio);
  exportButton.addEventListener("click", () => exportPreviews("single"));
  exportViewsButton.addEventListener("click", () => exportPreviews("multiple"));
  exportFacesButton.addEventListener("click", () => exportPreviews("faces"));
  exportVideoButton.addEventListener("click", startVideoExport);
  cancelVideoButton.addEventListener("click", () => {
    cancelVideoButton.disabled = true;
    document.title = "LightBurn Addons · Cancel video export";
  });
  get("front").addEventListener("click", () => setCamera(0, levelPitch));
  get("back").addEventListener("click", () => setCamera(180, levelPitch));
  faceControls.forEach((control, face) => {
    control.button.addEventListener("click", () => setCamera(angleOfFace[face], levelPitch));
    control.offset.addEventListener("input", () => {
      if (exporting) return;
      designOffsets[indexOnFace(face)] = control.offset.valueAsNumber;
      changeFaceLayout();
      setCamera(angleOfFace[face], levelPitch);
    });
  });
  swapFaces.addEventListener("click", () => {
    if (exporting) return;
    frontDesign = 1 - frontDesign;
    changeFaceLayout(true);
    setCamera(0, levelPitch);
  });
  alignFaces.addEventListener("click", () => {
    if (exporting) return;
    const half = Math.max(designs[0].height, designs[1].height) / 2;
    const frontCenter = designOffsets[frontDesign] + designs[frontDesign].height / 2;
    const center = clamp(frontCenter, half, input.height - half);
    designs.forEach((design, index) => { designOffsets[index] = center - design.height / 2; });
    changeFaceLayout();
  });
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
    frameAnnounced = false;
    refreshExportControls();
    status.textContent = tr("Restoring the 3D preview…", "Recuperando la vista 3D…");
  });
  canvas.addEventListener("webglcontextrestored", startRenderer);
  document.addEventListener("visibilitychange", () => { if (!document.hidden) scheduleDraw(); });
  new ResizeObserver(scheduleDraw).observe(canvas);
  refreshFaces(true);
  startRenderer();
})();
