/*
 * stonebreak.dev — Real-Time 3D SDF Raymarcher (WebGPU WGSL, RGBA16F Linear Light)
 * 1:1 parity with shaders/stonebreak_hero.frag (UE5-caliber PBR, real SDF AO + soft shadows,
 * procedural HDR IBL, 3D micro-chipped basalt silhouette, charred magma & refractive glacial ice).
 * Note: IuiShaderUbo + @group(0) @binding(0) var<uniform> ubo are prepended by ignite_host.js.
 */

const MAT_NONE: f32   = 0.0;
const MAT_BASALT: f32 = 1.0;
const MAT_MAGMA: f32  = 2.0;
const MAT_ICE: f32    = 3.0;
const MAT_LAVA: f32   = 4.0;

fn sd_rbox(p: vec2<f32>, b: vec2<f32>, r: vec4<f32>) -> f32 {
  var rad = select(select(r.x, r.w, p.y > 0.0), select(r.y, r.z, p.y > 0.0), p.x > 0.0);
  rad = min(rad, min(b.x, b.y));
  let q = abs(p) - b + vec2<f32>(rad);
  return min(max(q.x, q.y), 0.0) + length(max(q, vec2<f32>(0.0))) - rad;
}

fn hash12(p: vec2<f32>) -> f32 {
  var p3 = fract(vec3<f32>(p.x, p.y, p.x) * 0.1031);
  p3 = p3 + vec3<f32>(dot(p3, vec3<f32>(p3.y, p3.z, p3.x) + vec3<f32>(33.33)));
  return fract((p3.x + p3.y) * p3.z);
}

fn hash13(p3_in: vec3<f32>) -> f32 {
  var p3 = fract(p3_in * 0.1031);
  p3 = p3 + vec3<f32>(dot(p3, vec3<f32>(p3.z, p3.y, p3.x) + vec3<f32>(31.32)));
  return fract((p3.x + p3.y) * p3.z);
}

fn vnoise3_grad(x: vec3<f32>) -> vec4<f32> {
  let i = floor(x);
  let f = fract(x);
  let u  = f * f * f * (f * (f * 6.0 - vec3<f32>(15.0)) + vec3<f32>(10.0));
  let du = 30.0 * f * f * (f * (f - vec3<f32>(2.0)) + vec3<f32>(1.0));

  let a  = hash13(i + vec3<f32>(0.0, 0.0, 0.0));
  let b  = hash13(i + vec3<f32>(1.0, 0.0, 0.0));
  let c  = hash13(i + vec3<f32>(0.0, 1.0, 0.0));
  let d  = hash13(i + vec3<f32>(1.0, 1.0, 0.0));
  let e  = hash13(i + vec3<f32>(0.0, 0.0, 1.0));
  let f1 = hash13(i + vec3<f32>(1.0, 0.0, 1.0));
  let g  = hash13(i + vec3<f32>(0.0, 1.0, 1.0));
  let h  = hash13(i + vec3<f32>(1.0, 1.0, 1.0));

  let k0 = a;
  let k1 = b - a;
  let k2 = c - a;
  let k3 = e - a;
  let k4 = a - b - c + d;
  let k5 = a - c - e + g;
  let k6 = a - b - e + f1;
  let k7 = -a + b + c - d + e - f1 - g + h;

  let val = k0 + k1 * u.x + k2 * u.y + k3 * u.z
          + k4 * u.x * u.y + k5 * u.y * u.z + k6 * u.z * u.x + k7 * u.x * u.y * u.z;
  let grad = du * vec3<f32>(
    k1 + k4 * u.y + k6 * u.z + k7 * u.y * u.z,
    k2 + k5 * u.z + k4 * u.x + k7 * u.z * u.x,
    k3 + k6 * u.x + k5 * u.y + k7 * u.x * u.y
  );
  return vec4<f32>(val, grad);
}

fn pow5(x: f32) -> f32 {
  let x2 = x * x;
  return x2 * x2 * x;
}

fn fbm_rock_grad(p: vec3<f32>, gpu_tier: f32) -> vec4<f32> {
  let n0 = vnoise3_grad(p * 3.8);
  let pw = p + (n0.yzw * 0.045);

  var h = 0.0;
  var g = vec3<f32>(0.0);
  var ofs = vec3<f32>(1.7, 5.2, 3.1);

  let octs = select(2, 3, gpu_tier >= 1.5);
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var o = zero; o < octs; o = o + 1) {
    let freq = select(select(40.0, 16.0, o == 1), 6.5, o == 0);
    let amp  = select(select(0.20, 0.32, o == 1), 0.48, o == 0);
    let ni = vnoise3_grad(pw * freq + ofs);
    if (o < 2) {
      let s = select(2.0, -2.0, ni.x >= 0.5);
      let r = 1.0 - abs(ni.x * 2.0 - 1.0);
      h += r * r * amp;
      g += ni.yzw * (s * freq * 2.0 * r * amp);
    } else {
      h += ni.x * amp;
      g += ni.yzw * (freq * amp);
    }
    ofs += vec3<f32>(6.6, 3.8, 3.3);
  }
  return vec4<f32>(h, g);
}

fn magma_fissure_field(p: vec3<f32>) -> vec4<f32> {
  let w1 = vnoise3_grad(p * 2.8 + vec3<f32>(1.2, 4.5, 2.3));
  let q  = p + w1.yzw * 0.18;

  var vein = 0.0;
  var crust_g = vec3<f32>(0.0);
  var freq = 4.4;
  var ofs  = vec3<f32>(5.1, 2.7, 8.3);

  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var o = zero; o < 3; o = o + 1) {
    let ni = vnoise3_grad(q * freq + ofs);
    if (o == 0) {
      vein = 1.0 - smoothstep(0.0, 0.145, abs(ni.x - 0.50));
      crust_g += ni.yzw * 0.35;
    } else if (o == 1) {
      let c2 = 1.0 - smoothstep(0.0, 0.115, abs(ni.x - 0.50));
      vein = clamp(vein * 0.92 + c2 * 0.55 * (0.45 + 0.55 * vein), 0.0, 1.0);
      crust_g += ni.yzw * 0.45;
    } else {
      crust_g += ni.yzw * 0.55;
    }
    freq *= 2.35;
    ofs  += vec3<f32>(4.3, 3.5, 5.7);
  }
  return vec4<f32>(vein, crust_g);
}

fn blue_dither(p: vec2<f32>) -> f32 {
  return fract(52.9829189 * fract(dot(p, vec2<f32>(0.06711056, 0.00583715)))) - 0.5;
}

fn blackbody_lin(T: f32) -> vec3<f32> {
  let x = clamp((T - 920.0) / 2500.0, 0.0, 1.25);
  let c_deep   = vec3<f32>(0.22, 0.003, 0.0005);
  let c_red    = vec3<f32>(1.15, 0.065, 0.002);
  let c_orange = vec3<f32>(2.85, 0.48,  0.018);
  let c_gold   = vec3<f32>(5.60, 2.25,  0.35);
  let c_white  = vec3<f32>(8.50, 6.20,  2.85);
  var col: vec3<f32>;
  if (x < 0.28) {
    col = mix(c_deep, c_red, smoothstep(0.0, 0.28, x));
  } else if (x < 0.58) {
    col = mix(c_red, c_orange, smoothstep(0.28, 0.58, x));
  } else if (x < 0.88) {
    col = mix(c_orange, c_gold, smoothstep(0.58, 0.88, x));
  } else {
    col = mix(c_gold, c_white, smoothstep(0.88, 1.22, x));
  }
  return col * smoothstep(880.0, 1080.0, T);
}

fn agx_tonemap(col_in: vec3<f32>) -> vec3<f32> {
  let col = max(col_in, vec3<f32>(0.0));
  let v = vec3<f32>(
    0.842479 * col.x + 0.078434 * col.y + 0.079224 * col.z,
    0.042328 * col.x + 0.878469 * col.y + 0.079166 * col.z,
    0.042376 * col.x + 0.078434 * col.y + 0.879143 * col.z
  );
  let a = v * (v * 2.51 + vec3<f32>(0.03));
  let b = v * (v * 2.43 + vec3<f32>(0.59)) + vec3<f32>(0.14);
  let m = clamp(a / max(b, vec3<f32>(1e-5)), vec3<f32>(0.0), vec3<f32>(1.0));
  let out_c = vec3<f32>(
     1.196879 * m.x - 0.098021 * m.y - 0.099030 * m.z,
    -0.052897 * m.x + 1.151903 * m.y - 0.098961 * m.z,
    -0.052972 * m.x - 0.098043 * m.y + 1.151074 * m.z
  );
  return clamp(out_c, vec3<f32>(0.0), vec3<f32>(1.0));
}

fn rot2v(v: vec2<f32>, a: f32) -> vec2<f32> {
  let c = cos(a);
  let s = sin(a);
  return vec2<f32>(c * v.x + s * v.y, -s * v.x + c * v.y);
}

fn rot2_cs(v: vec2<f32>, cs: vec2<f32>) -> vec2<f32> {
  return vec2<f32>(cs.x * v.x + cs.y * v.y, -cs.y * v.x + cs.x * v.y);
}

fn isect_aabb(ro: vec3<f32>, inv_rd: vec3<f32>, center: vec3<f32>, half_ext: vec3<f32>) -> vec2<f32> {
  let t0 = (center - half_ext - ro) * inv_rd;
  let t1 = (center + half_ext - ro) * inv_rd;
  let tmin = min(t0, t1);
  let tmax = max(t0, t1);
  return vec2<f32>(max(max(tmin.x, tmin.y), tmin.z), min(min(tmax.x, tmax.y), tmax.z));
}

fn isect_sphere(ro: vec3<f32>, rd: vec3<f32>, center: vec3<f32>, radius: f32) -> vec2<f32> {
  let oc = ro - center;
  let b = dot(oc, rd);
  let c = dot(oc, oc) - radius * radius;
  let h = b * b - c;
  if (h < 0.0) { return vec2<f32>(1e6, -1e6); }
  let sh = sqrt(h);
  return vec2<f32>(-b - sh, -b + sh);
}

fn rock_chip_3d(p: vec3<f32>) -> f32 {
  let q = p * 5.8;
  let d1 = dot(sin(q), cos(vec3<f32>(q.y, q.z, q.x) * 1.37));
  let d2 = dot(sin(q * 2.15 + vec3<f32>(d1 * 1.1)), cos(vec3<f32>(q.z, q.x, q.y) * 2.45));
  return d1 * 0.0085 + d2 * 0.0038;
}

fn sd_tri2(p: vec2<f32>, p0: vec2<f32>, p1: vec2<f32>, p2: vec2<f32>) -> f32 {
  let e0 = p1 - p0; let e1 = p2 - p1; let e2 = p0 - p2;
  let v0 = p - p0;  let v1 = p - p1;  let v2 = p - p2;
  let pq0 = v0 - e0 * clamp(dot(v0, e0) / dot(e0, e0), 0.0, 1.0);
  let pq1 = v1 - e1 * clamp(dot(v1, e1) / dot(e1, e1), 0.0, 1.0);
  let pq2 = v2 - e2 * clamp(dot(v2, e2) / dot(e2, e2), 0.0, 1.0);
  let d = min(min(dot(pq0, pq0), dot(pq1, pq1)), dot(pq2, pq2));
  let s = max(max(v0.x * e0.y - v0.y * e0.x,
                  v1.x * e1.y - v1.y * e1.x),
                  v2.x * e2.y - v2.y * e2.x);
  return select(1.0, -1.0, s < 0.0) * sqrt(d);
}

fn sd_quad2(p: vec2<f32>, p0: vec2<f32>, p1: vec2<f32>, p2: vec2<f32>, p3: vec2<f32>) -> f32 {
  let e0 = p1 - p0; let e1 = p2 - p1; let e2 = p3 - p2; let e3 = p0 - p3;
  let v0 = p - p0;  let v1 = p - p1;  let v2 = p - p2;  let v3 = p - p3;
  let pq0 = v0 - e0 * clamp(dot(v0, e0) / dot(e0, e0), 0.0, 1.0);
  let pq1 = v1 - e1 * clamp(dot(v1, e1) / dot(e1, e1), 0.0, 1.0);
  let pq2 = v2 - e2 * clamp(dot(v2, e2) / dot(e2, e2), 0.0, 1.0);
  let pq3 = v3 - e3 * clamp(dot(v3, e3) / dot(e3, e3), 0.0, 1.0);
  let d = min(min(dot(pq0, pq0), dot(pq1, pq1)), min(dot(pq2, pq2), dot(pq3, pq3)));
  let s = max(max(v0.x * e0.y - v0.y * e0.x, v1.x * e1.y - v1.y * e1.x),
              max(v2.x * e2.y - v2.y * e2.x, v3.x * e3.y - v3.y * e3.x));
  return select(1.0, -1.0, s < 0.0) * sqrt(d);
}

fn op_extrude_bevel(d2: f32, z: f32, hz: f32, ch: f32) -> f32 {
  let w = vec2<f32>(d2, abs(z) - hz);
  let box_d = min(max(w.x, w.y), 0.0) + length(max(w, vec2<f32>(0.0)));
  let bev_d = (w.x + w.y + ch) * 0.70710678;
  return max(box_d, bev_d) - 0.004;
}

fn sd_beveled_cube(p: vec3<f32>, b: vec3<f32>, ch: f32) -> f32 {
  let q = abs(p) - b;
  let box_d = length(max(q, vec3<f32>(0.0))) + min(max(q.x, max(q.y, q.z)), 0.0);
  let e_xy = (q.x + q.y + ch) * 0.70710678;
  let e_yz = (q.y + q.z + ch) * 0.70710678;
  let e_zx = (q.z + q.x + ch) * 0.70710678;
  return max(box_d, max(e_xy, max(e_yz, e_zx))) - 0.004;
}

fn sd_magma_blade_2d(p: vec2<f32>) -> f32 {
  let d0 = sd_tri2 (p, vec2<f32>(-0.38,  1.15), vec2<f32>(-0.22,  0.78), vec2<f32>(-0.07,  0.85));
  let d1 = sd_quad2(p, vec2<f32>(-0.22,  0.78), vec2<f32>(-0.25,  0.32), vec2<f32>(-0.07,  0.27), vec2<f32>(-0.07,  0.85));
  let d2 = sd_quad2(p, vec2<f32>(-0.25,  0.32), vec2<f32>(-0.44,  0.04), vec2<f32>(-0.23,  0.05), vec2<f32>(-0.07,  0.27));
  let d3 = sd_quad2(p, vec2<f32>(-0.44,  0.04), vec2<f32>(-0.20, -0.25), vec2<f32>(-0.06, -0.18), vec2<f32>(-0.23,  0.05));
  let d4 = sd_tri2 (p, vec2<f32>(-0.20, -0.25), vec2<f32>(-0.06, -0.88), vec2<f32>(-0.06, -0.18));
  return min(min(min(d0, d1), min(d2, d3)), d4);
}

fn sd_ice_blades_2d(p: vec2<f32>) -> f32 {
  let u0 = sd_tri2 (p, vec2<f32>( 0.38,  1.15), vec2<f32>( 0.07,  0.85), vec2<f32>( 0.22,  0.78));
  let u1 = sd_quad2(p, vec2<f32>( 0.07,  0.85), vec2<f32>( 0.07,  0.34), vec2<f32>( 0.24,  0.32), vec2<f32>( 0.22,  0.78));
  let u2 = sd_quad2(p, vec2<f32>( 0.07,  0.34), vec2<f32>(-0.11,  0.06), vec2<f32>(-0.01, -0.04), vec2<f32>( 0.24,  0.32));
  let du = min(min(u0, u1), u2);
  let l0 = sd_quad2(p, vec2<f32>( 0.31,  0.20), vec2<f32>( 0.06, -0.17), vec2<f32>( 0.20, -0.25), vec2<f32>( 0.43,  0.05));
  let l1 = sd_tri2 (p, vec2<f32>( 0.06, -0.17), vec2<f32>( 0.06, -0.88), vec2<f32>( 0.20, -0.25));
  return min(du, min(l0, l1));
}

fn sd_basalt_half(p: vec3<f32>, side: f32, shatter_t: f32) -> f32 {
  let q = vec3<f32>(p.x * side, p.y, p.z);
  var c = q - vec3<f32>(0.0, -0.02, 0.0);
  let cyz = rot2_cs(c.yz, vec2<f32>(0.78260816, 0.62251464));
  c = vec3<f32>(c.x, cyz.x, cyz.y);
  let cxz = rot2_cs(c.xz, vec2<f32>(0.70710678, 0.70710678));
  c = vec3<f32>(cxz.x, c.y, cxz.y);

  let d_cube = sd_beveled_cube(c, vec3<f32>(0.48, 0.48, 0.48), 0.024);
  var d = d_cube - 0.015;
  if (d_cube < 0.055) {
    d = d_cube + rock_chip_3d(p) * (0.62 + 0.45 * shatter_t);
  }

  if (shatter_t > 0.01 && d < 0.045 && q.x > 0.02) {
    let w1 = 0.032 * shatter_t;
    let f1 = abs(dot(q - vec3<f32>(0.30, 0.17, 0.04), vec3<f32>(0.42228, 0.85461, 0.30163))
           + sin(q.x * 11.0 + q.z * 8.0) * 0.024);
    let c1 = max(w1 - f1, -(q.x - 0.06));

    let w2 = 0.028 * shatter_t;
    let f2 = abs(dot(q - vec3<f32>(0.26, -0.21, -0.05), vec3<f32>(-0.34115, 0.90305, -0.26088))
           + sin(q.x * 13.0 - q.z * 9.0) * 0.020);
    let c2 = max(w2 - f2, -(q.x - 0.04));

    let w3 = 0.024 * shatter_t;
    let f3 = abs(dot(q - vec3<f32>(0.18, 0.01, 0.16), vec3<f32>(0.27972, -0.67932, 0.67932))
           + sin(q.y * 14.0 + q.x * 10.0) * 0.016);
    let c3 = max(w3 - f3, -(q.x - 0.03));

    d = max(d, max(max(c1, c2), c3) * 0.80);
  }

  if (q.x >= 0.42) { return d; }

  let z_off = (abs(fract(q.y * 1.45) - 0.5) - 0.25) * 0.14
            + sin(q.y * 9.5 + q.z * 6.5) * 0.020
            + sin(q.y * 19.0 - q.z * 14.0) * 0.009;

  var cliff_3d = 0.0;
  if (shatter_t > 0.01) {
    let dc = q.yz - vec2<f32>(-0.02, 0.04);
    let blast_hollow = exp(-dot(dc, dc) * 3.6) * 0.145;
    let sh_coord = q.y * 4.2 + sin(q.z * 5.2 + side * 1.1) * 0.45;
    let sh_id    = floor(sh_coord);
    let sh_f     = fract(sh_coord);
    let sh_a     = (fract(sin(sh_id * 91.7 + side * 13.3) * 43758.5453) - 0.5) * 0.088;
    let sh_b     = (fract(sin((sh_id + 1.0) * 91.7 + side * 13.3) * 43758.5453) - 0.5) * 0.088;
    let shelves  = mix(sh_a, sh_b, smoothstep(0.52, 0.98, sh_f));
    let macro_teeth = (abs(fract(q.y * 1.90 + q.z * 1.30 + side * 0.21) - 0.5) - 0.25) * 0.24;
    let mid_teeth   = (abs(fract(q.y * 4.10 - q.z * 3.25 + side * 0.37) - 0.5) - 0.25) * 0.13;
    let fine_jags   = (abs(sin(q.y * 11.0 + q.z * 8.8 + side * 1.7)) - 0.5) * 0.032
                    + (abs(sin(q.y * 21.0 - q.z * 16.5 + side * 0.9)) - 0.5) * 0.013;
    cliff_3d = (blast_hollow + shelves + macro_teeth + mid_teeth + fine_jags) * shatter_t;
  }

  let seam_cut = -(q.x - 0.002 - z_off * side - cliff_3d) * mix(0.88, 0.56, shatter_t);
  return max(d, seam_cut);
}

fn sd_basalt_half_coarse(p: vec3<f32>, side: f32, shatter_t: f32) -> f32 {
  let q = vec3<f32>(p.x * side, p.y, p.z);
  var c = q - vec3<f32>(0.0, -0.02, 0.0);
  let cyz = rot2_cs(c.yz, vec2<f32>(0.78260816, 0.62251464));
  c = vec3<f32>(c.x, cyz.x, cyz.y);
  let cxz = rot2_cs(c.xz, vec2<f32>(0.70710678, 0.70710678));
  c = vec3<f32>(cxz.x, c.y, cxz.y);
  let d = sd_beveled_cube(c, vec3<f32>(0.48, 0.48, 0.48), 0.024);
  let z_off = (abs(fract(q.y * 1.45) - 0.5) - 0.25) * 0.14;
  let macro_cliff = select(0.0, (abs(fract(q.y * 1.90 + q.z * 1.30 + side * 0.21) - 0.5) - 0.25) * 0.24 * shatter_t, shatter_t > 0.01);
  let seam_cut = -(q.x - 0.002 - z_off * side - macro_cliff) * 0.82;
  return max(d, seam_cut);
}

fn sd_rock_shard(p: vec3<f32>, r_s: f32, id_f: f32) -> f32 {
  let b = vec3<f32>(r_s * (0.98 + 0.28 * sin(id_f * 2.1)),
                    r_s * (0.56 + 0.24 * cos(id_f * 3.3)),
                    r_s * (0.78 + 0.20 * sin(id_f * 4.7)));
  var d = sd_beveled_cube(p, b, r_s * 0.16);
  let cut1 = dot(p, vec3<f32>(0.61963, 0.54967, 0.55966)) - r_s * 0.60;
  let cut2 = dot(p, vec3<f32>(-0.51974, -0.67966, 0.51974)) - r_s * 0.56;
  d = max(d, max(cut1, cut2));
  if (d < 0.045) {
    return d + rock_chip_3d(p * 3.2 + vec3<f32>(id_f * 1.7)) * 0.68;
  }
  return d - 0.012;
}

fn smin(a: f32, b: f32, k: f32) -> f32 {
  let h = max(k - abs(a - b), 0.0) / k;
  return min(a, b) - h * h * k * 0.25;
}

fn sd_lava_crescent(p: vec3<f32>, ignite: f32) -> f32 {
  let q = p - vec3<f32>(0.0, 0.0, 0.02);
  let d_out = length(q.xy - vec2<f32>(0.0, 0.080)) - 1.220;
  let r_in  = mix(1.78, 1.540, ignite);
  let d_in  = r_in - length(q.xy - vec2<f32>(0.0, 0.620));
  let d2    = max(d_out, d_in);

  let tip_fade = 1.0 - smoothstep(0.36, 1.06, abs(q.x));
  let crag = (sin(q.x * 13.0 + q.y * 9.0) * 0.007 + sin(q.x * 27.0 + 1.4) * 0.0035) * tip_fade;

  let hz = mix(0.014, 0.054, ignite) * (0.28 + 0.72 * tip_fade);
  let ch = 0.030 * tip_fade;
  return op_extrude_bevel(d2 + crag, q.z, hz, ch);
}

fn sd_magma_drips(p: vec3<f32>, tm: f32, ignite: f32) -> f32 {
  if (ignite < 0.12) { return 100.0; }
  var best = 100.0;
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var i = zero; i < 4; i = i + 1) {
    var x0 = 0.0; var y0 = 0.0; var z0 = 0.0;
    var spd = 0.0; var ph = 0.0; var fall_h = 0.0;
    if (i == 0) {
      x0 = -0.15; y0 = -0.44; z0 = 0.05; spd = 0.38; ph = 0.584; fall_h = 0.50;
    } else if (i == 1) {
      x0 = -0.40; y0 = -1.03; z0 = 0.02; spd = 0.31; ph = 0.048; fall_h = 0.40;
    } else if (i == 2) {
      x0 =  0.02; y0 = -1.11; z0 = 0.03; spd = 0.27; ph = 0.036; fall_h = 0.42;
    } else {
      x0 =  0.38; y0 = -1.04; z0 = 0.02; spd = 0.34; ph = 0.992; fall_h = 0.38;
    }
    if (abs(p.x - x0) > 0.095) { continue; }
    let life = fract(tm * spd + ph);

    let hang_u = clamp(life / 0.46, 0.0, 1.0);
    let neck_len = (0.028 + 0.072 * hang_u) * (1.0 - smoothstep(0.43, 0.56, life));
    let pn = p - vec3<f32>(x0, y0 - neck_len * 0.5, z0);
    let rn = mix(0.024, 0.010, clamp((y0 - p.y) / max(neck_len, 0.01), 0.0, 1.0)) * ignite;
    let dn = length(vec3<f32>(pn.x, max(abs(pn.y) - neck_len * 0.5, 0.0), pn.z)) - rn;

    var drop_d = 100.0;
    if (life > 0.30) {
      let u = clamp((life - 0.30) / 0.70, 0.0, 1.0);
      let dy = 0.052 + fall_h * u * u;
      let r_drop = mix(0.028, 0.014, u * u) * ignite;
      var pd = p - vec3<f32>(x0 + sin(u * 5.5 + ph * 10.0) * 0.005, y0 - dy, z0);
      let tail = clamp(pd.y / max(r_drop * 2.5, 0.01), 0.0, 1.0);
      pd = vec3<f32>(pd.x * (1.0 + 0.85 * tail), pd.y * mix(0.64, 0.42, u), pd.z * (1.0 + 0.85 * tail));
      drop_d = length(pd) - r_drop;
    }
    best = min(best, smin(dn, drop_d, 0.018));
  }
  return best;
}

struct RayCtx {
  mask: u32,
  crest_y: f32,
  lava_ignite: f32,
  shatter_t: f32,
  tm: f32,
  lb_pos: vec3<f32>,
  lb_rxy: vec2<f32>,
  lb_rxz: vec2<f32>,
  rb_pos: vec3<f32>,
  rb_rxy: vec2<f32>,
  rb_rxz: vec2<f32>,
};

fn get_shard_param(i: i32) -> vec4<f32> {
  if (i < 6) { return ubo.u_params[5 + i]; }
  return ubo.u_params[12 + (i - 6)];
}

fn map_culled(p: vec3<f32>, rc: RayCtx) -> vec3<f32> {
  var best_d = 100.0;
  var best_m = MAT_NONE;
  var best_b = 0u;

  if ((rc.mask & 3u) != 0u) {
    let pc = p - vec3<f32>(0.0, rc.crest_y, 0.05);
    if ((rc.mask & 1u) != 0u) {
      var dm = op_extrude_bevel(sd_magma_blade_2d(pc.xy), pc.z, 0.088, 0.058);
      if (dm < 0.04) { dm += rock_chip_3d(pc * 1.8) * 0.35; }
      if (dm < best_d) { best_d = dm; best_m = MAT_MAGMA; best_b = 1u; }
    }
    if ((rc.mask & 2u) != 0u) {
      let di = op_extrude_bevel(sd_ice_blades_2d(pc.xy), pc.z, 0.088, 0.058);
      if (di < best_d) { best_d = di; best_m = MAT_ICE; best_b = 2u; }
    }
  }

  if ((rc.mask & 12u) != 0u) {
    let zero_h = min(i32(ubo.u_time_dpi.z), 0);
    for (var h = zero_h; h < 2; h = h + 1) {
      let hbit = select(8u, 4u, h == 0);
      if ((rc.mask & hbit) != 0u) {
        var pb = p - select(rc.rb_pos, rc.lb_pos, h == 0);
        let rxy = select(rc.rb_rxy, rc.lb_rxy, h == 0);
        let rxz = select(rc.rb_rxz, rc.lb_rxz, h == 0);
        let pbxy = rot2_cs(pb.xy, rxy);
        pb = vec3<f32>(pbxy.x, pbxy.y, pb.z);
        let pbxz = rot2_cs(pb.xz, rxz);
        pb = vec3<f32>(pbxz.x, pb.y, pbxz.y);
        let db = sd_basalt_half(pb, select(1.0, -1.0, h == 0), rc.shatter_t);
        if (db < best_d) { best_d = db; best_m = MAT_BASALT; best_b = hbit; }
      }
    }
  }

  if ((rc.mask & 16u) != 0u) {
    var dlav = sd_lava_crescent(p, rc.lava_ignite);
    if ((rc.mask & 32768u) != 0u) {
      let ddrip = sd_magma_drips(p, rc.tm, rc.lava_ignite);
      dlav = smin(dlav, ddrip, 0.032);
    }
    if (dlav < best_d) { best_d = dlav; best_m = MAT_LAVA; best_b = 16u; }
  } else if ((rc.mask & 32768u) != 0u) {
    let ddrip = sd_magma_drips(p, rc.tm, rc.lava_ignite);
    if (ddrip < best_d) { best_d = ddrip; best_m = MAT_LAVA; best_b = 32768u; }
  }

  if (((rc.mask >> 5u) & 1023u) != 0u) {
    let zero = min(i32(ubo.u_time_dpi.z), 0);
    for (var i = zero; i < 10; i = i + 1) {
      let sbit = 1u << u32(5 + i);
      if ((rc.mask & sbit) != 0u) {
        let sh = get_shard_param(i);
        var ps = p - sh.xyz;
        let r_s = select(0.072 + 0.022 * f32(i % 3), 0.118, i == 6 || i == 7);
        let psxy = rot2v(ps.xy, sh.w);
        ps = vec3<f32>(psxy.x, psxy.y, ps.z);
        let psxz = rot2v(ps.xz, sh.w * 0.7 + f32(i));
        ps = vec3<f32>(psxz.x, ps.y, psxz.y);
        let ds = sd_rock_shard(ps, r_s, f32(i));
        if (ds < best_d) { best_d = ds; best_m = MAT_BASALT; best_b = sbit; }
      }
    }
  }
  return vec3<f32>(best_d, best_m, f32(best_b));
}

fn map_shadow_ao(p: vec3<f32>, rc: RayCtx) -> f32 {
  var best_d = 100.0;
  let pc = p - vec3<f32>(0.0, rc.crest_y, 0.05);
  if (abs(pc.y) < 1.35 && abs(pc.z) < 0.35 && abs(pc.x) < 0.65) {
    if (pc.x < 0.05)  { best_d = min(best_d, op_extrude_bevel(sd_magma_blade_2d(pc.xy), pc.z, 0.088, 0.058)); }
    if (pc.x > -0.20) { best_d = min(best_d, op_extrude_bevel(sd_ice_blades_2d(pc.xy),  pc.z, 0.088, 0.058)); }
  }
  let zero_s = min(i32(ubo.u_time_dpi.z), 0);
  for (var h = zero_s; h < 2; h = h + 1) {
    var pb = p - select(rc.rb_pos, rc.lb_pos, h == 0);
    if (dot(pb, pb) < 0.84) {
      let pbxy = rot2_cs(pb.xy, select(rc.rb_rxy, rc.lb_rxy, h == 0));
      pb = vec3<f32>(pbxy.x, pbxy.y, pb.z);
      let pbxz = rot2_cs(pb.xz, select(rc.rb_rxz, rc.lb_rxz, h == 0));
      pb = vec3<f32>(pbxz.x, pb.y, pbxz.y);
      best_d = min(best_d, sd_basalt_half_coarse(pb, select(1.0, -1.0, h == 0), rc.shatter_t));
    }
  }
  return best_d;
}

fn calc_normal(p: vec3<f32>, eps: f32, rc: RayCtx) -> vec3<f32> {
  var n = vec3<f32>(0.0);
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var i = zero; i < 4; i = i + 1) {
    let e = 0.5773 * (2.0 * vec3<f32>(f32(((i + 3) >> 1) & 1), f32((i >> 1) & 1), f32(i & 1)) - vec3<f32>(1.0));
    n += e * map_culled(p + e * eps, rc).x;
  }
  return normalize(n);
}

fn calc_sdf_ao(p: vec3<f32>, n: vec3<f32>, gpu_tier: f32, rc: RayCtx) -> f32 {
  var occ = 0.0;
  var sca = 1.0;
  let taps = select(2, 3, gpu_tier >= 1.5);
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var i = zero; i < taps; i = i + 1) {
    let h = 0.032 + 0.115 * f32(i);
    let d = map_shadow_ao(p + n * h, rc);
    occ += (h - d) * sca;
    sca *= 0.62;
  }
  return clamp(1.0 - 2.65 * occ, 0.12, 1.0);
}

fn calc_soft_shadow(ro: vec3<f32>, rd: vec3<f32>, t_min: f32, t_max: f32, k: f32, gpu_tier: f32, rc: RayCtx) -> f32 {
  var res = 1.0;
  var t = t_min;
  let steps = select(5, 7, gpu_tier >= 1.5);
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var i = zero; i < steps; i = i + 1) {
    if (t > t_max) { break; }
    let h = map_shadow_ao(ro + rd * t, rc);
    res = min(res, clamp(k * h / t, 0.0, 1.0));
    if (res < 0.02) { return 0.02; }
    t += clamp(h, 0.055, 0.28);
  }
  return clamp(res, 0.02, 1.0);
}

fn eval_hdr_env(dir: vec3<f32>, rough: f32, lava_ignite: f32) -> vec3<f32> {
  let y = dir.y;
  let sky_dark   = vec3<f32>(0.012, 0.018, 0.028);
  let sky_zenith = vec3<f32>(0.11,  0.15,  0.22);
  var env = mix(sky_dark, sky_zenith, smoothstep(-0.15, 0.85, y));

  let r2 = rough * rough;
  let softbox_dir = vec3<f32>(-0.35088, 0.82205, 0.45113);
  let sb = pow(max(dot(dir, softbox_dir), 0.0), mix(42.0, 2.2, r2));
  env += vec3<f32>(0.95, 1.08, 1.28) * sb * mix(1.4, 0.28, rough);

  let cool_dir = vec3<f32>(0.75810, 0.28302, 0.58626);
  let cf = pow(max(dot(dir, cool_dir), 0.0), mix(18.0, 2.0, r2));
  env += vec3<f32>(0.12, 0.55, 0.98) * cf * mix(0.65, 0.16, rough);

  let warm_dir = vec3<f32>(-0.66997, -0.48627, 0.56191);
  let wf = pow(max(dot(dir, warm_dir), 0.0), mix(12.0, 1.8, r2));
  env += vec3<f32>(1.55, 0.36, 0.04) * wf * (0.08 + 0.55 * lava_ignite) * mix(0.95, 0.26, rough);

  let down = 1.0 - smoothstep(-0.78, 0.10, y);
  env += vec3<f32>(0.72, 0.16, 0.018) * down * lava_ignite * 0.45;
  return env;
}

fn pbr_rock_light_pre(n: vec3<f32>, v: vec3<f32>, l: vec3<f32>, albedo: vec3<f32>, rough: f32,
                      ndv: f32, fv_u5: f32, a2: f32, k: f32, gv: f32, light_col: vec3<f32>) -> vec3<f32> {
  let ndl = max(dot(n, l), 0.0);
  if (ndl <= 0.0) { return vec3<f32>(0.0); }
  let h   = normalize(v + l);
  let ndh = max(dot(n, h), 0.0);
  let vdh = max(dot(v, h), 0.0);

  let F    = 0.04 + 0.96 * pow5(1.0 - vdh);
  let fd90 = 0.5 + 2.0 * rough * vdh * vdh;
  let fl   = 1.0 + (fd90 - 1.0) * pow5(1.0 - ndl);
  let fv   = 1.0 + (fd90 - 1.0) * fv_u5;
  let diff = albedo * (0.31830989 * fl * fv * (1.0 - F));

  let dm = ndh * ndh * (a2 - 1.0) + 1.0;
  let D  = a2 / max(3.14159265 * dm * dm, 1e-5);
  let gl = ndl / (ndl * (1.0 - k) + k);
  let spec = (D * gv * gl * F) / max(4.0 * ndv * ndl, 0.001);

  return (diff + vec3<f32>(spec)) * light_col * ndl;
}

fn pbr_rock_light(n: vec3<f32>, v: vec3<f32>, l: vec3<f32>, albedo: vec3<f32>, rough: f32, light_col: vec3<f32>) -> vec3<f32> {
  let ndv   = max(dot(n, v), 0.001);
  let fv_u5 = pow5(1.0 - ndv);
  let a     = rough * rough;
  let a2    = a * a;
  let k     = (rough + 1.0) * (rough + 1.0) * 0.125;
  let gv    = ndv / (ndv * (1.0 - k) + k);
  return pbr_rock_light_pre(n, v, l, albedo, rough, ndv, fv_u5, a2, k, gv, light_col);
}

fn ggx_spec(n: vec3<f32>, v: vec3<f32>, l: vec3<f32>, rough: f32) -> f32 {
  let h = normalize(v + l);
  let ndh = max(dot(n, h), 0.0);
  let ndv = max(dot(n, v), 0.001);
  let ndl = max(dot(n, l), 0.0);
  let a = rough * rough;
  let a2 = a * a;
  let dm = ndh * ndh * (a2 - 1.0) + 1.0;
  let D = a2 / max(3.14159265 * dm * dm, 1e-5);
  let k = (rough + 1.0) * (rough + 1.0) * 0.125;
  let gv = ndv / (ndv * (1.0 - k) + k);
  let gl = ndl / (ndl * (1.0 - k) + k);
  return D * gv * gl / max(4.0 * ndv * ndl + 0.001, 1e-4);
}

fn shade_surface(p: vec3<f32>, n: vec3<f32>, rd: vec3<f32>, mat_id: f32, tm: f32, gpu_tier: f32, rc: RayCtx) -> vec3<f32> {
  let v = -rd;
  var ao = 1.0;
  if (mat_id < 3.5) {
    ao = calc_sdf_ao(p, n, gpu_tier, rc);
  }

  let l_key  = vec3<f32>(-0.46016, 0.74026,  0.49017);
  let l_rim  = vec3<f32>( 0.42077, 0.62114, -0.66121);
  let l_fill = vec3<f32>( 0.62317, 0.36184,  0.69353);

  var sh_key = 1.0;
  if (gpu_tier >= 1.0 && (mat_id < 1.5 || (mat_id >= 2.5 && mat_id < 3.5 && dot(n, l_key) > 0.0))) {
    sh_key = calc_soft_shadow(p + n * 0.012, l_key, 0.055, 2.0, 6.5, gpu_tier, rc);
  }

  let col_key_light   = vec3<f32>(1.55, 1.64, 1.82);
  let col_fill_light  = vec3<f32>(0.42, 0.54, 0.72);
  let col_rim_light   = vec3<f32>(0.88, 1.06, 1.38);

  if (mat_id < 1.5) {
    let col_lava_light  = vec3<f32>(4.5, 0.80, 0.06) * (0.015 + 1.35 * rc.lava_ignite);
    let col_magma_light = vec3<f32>(3.1, 0.56, 0.04);
    let col_ice_light   = vec3<f32>(0.16, 1.45, 2.75);
    let to_lava = vec3<f32>(0.0, -1.04, 0.08) - p;
    let d2_lava = dot(to_lava, to_lava) + 0.22;
    let l_lava  = to_lava * inverseSqrt(max(dot(to_lava, to_lava), 1e-6));
    let to_mag = vec3<f32>(-0.22, rc.crest_y + 0.10, 0.24) - p;
    let d2_mag = dot(to_mag, to_mag) + 0.18;
    let l_mag  = to_mag * inverseSqrt(max(dot(to_mag, to_mag), 1e-6));
    let to_ice = vec3<f32>( 0.22, rc.crest_y + 0.14, 0.24) - p;
    let d2_ice = dot(to_ice, to_ice) + 0.18;
    let l_ice  = to_ice * inverseSqrt(max(dot(to_ice, to_ice), 1e-6));

    var p_loc = p;
    var half_id = 0;
    let dpl = p - rc.lb_pos;
    let dpr = p - rc.rb_pos;
    if ((rc.mask & 4u) != 0u && dot(dpl, dpl) < 0.8836) {
      p_loc = dpl;
      let plxy = rot2_cs(p_loc.xy, rc.lb_rxy);
      p_loc = vec3<f32>(plxy.x, plxy.y, p_loc.z);
      let plxz = rot2_cs(p_loc.xz, rc.lb_rxz);
      p_loc = vec3<f32>(plxz.x, p_loc.y, plxz.y);
      half_id = -1;
    } else if ((rc.mask & 8u) != 0u && dot(dpr, dpr) < 0.8836) {
      p_loc = dpr;
      let prxy = rot2_cs(p_loc.xy, rc.rb_rxy);
      p_loc = vec3<f32>(prxy.x, prxy.y, p_loc.z);
      let prxz = rot2_cs(p_loc.xz, rc.rb_rxz);
      p_loc = vec3<f32>(prxz.x, p_loc.y, prxz.y);
      half_id = 1;
    }

    var n_loc = n;
    if (half_id < 0) {
      let nlxy = rot2_cs(n_loc.xy, rc.lb_rxy);
      n_loc = vec3<f32>(nlxy.x, nlxy.y, n_loc.z);
      let nlxz = rot2_cs(n_loc.xz, rc.lb_rxz);
      n_loc = vec3<f32>(nlxz.x, n_loc.y, nlxz.y);
    } else if (half_id > 0) {
      let nrxy = rot2_cs(n_loc.xy, rc.rb_rxy);
      n_loc = vec3<f32>(nrxy.x, nrxy.y, n_loc.z);
      let nrxz = rot2_cs(n_loc.xz, rc.rb_rxz);
      n_loc = vec3<f32>(nrxz.x, n_loc.y, nrxz.y);
    }
    let inner_face = select(0.0, 1.0 - smoothstep(-0.38, 0.10, n_loc.x * f32(half_id)), half_id != 0);
    let cleaved = select(0.0, (1.0 - smoothstep(0.05, 0.32, abs(p_loc.x))) * inner_face * rc.shatter_t, half_id != 0);

    let rock   = fbm_rock_grad(p_loc, gpu_tier);
    let pit_hi = vnoise3_grad(p_loc * 34.0 + rock.yzw * 0.015);
    let pit_cl = vnoise3_grad(p_loc * 9.5  + vec3<f32>(6.2, 1.9, 4.7));
    let crk_n  = vnoise3_grad(p_loc * 6.2  + pit_cl.yzw * 0.14 + vec3<f32>(2.4, 8.1, 3.7));
    let stress_crack = (1.0 - smoothstep(0.0, 0.048 + 0.024 * cleaved, abs(crk_n.x - 0.50))) * rc.shatter_t;
    let pore_mask = (1.0 - smoothstep(0.05, 0.28, pit_hi.x)) * smoothstep(0.26, 0.78, pit_cl.x);
    let micro_cav = 1.0 - smoothstep(0.08, 0.32 + 0.12 * cleaved, rock.x);
    let cavity    = clamp(max(max(pore_mask * 0.85, micro_cav * (0.65 + 0.32 * cleaved)), stress_crack * 0.98), 0.0, 1.0);
    let cav_ao    = 1.0 - mix(0.82, 0.92, cleaved) * cavity;

    let crk_sign = select(-1.0, 1.0, crk_n.x >= 0.50);
    let cliff_relief = 1.0 + 1.35 * cleaved;
    var g_w = rock.yzw * (0.018 * cliff_relief)
            - pit_hi.yzw * (pore_mask * (0.014 + 0.010 * cleaved))
            + crk_n.yzw * (crk_sign * stress_crack * (0.32 + 0.24 * cleaved));
    if (half_id < 0) {
      let gxz = rot2_cs(g_w.xz, vec2<f32>(rc.lb_rxz.x, -rc.lb_rxz.y));
      g_w = vec3<f32>(gxz.x, g_w.y, gxz.y);
      let gxy = rot2_cs(g_w.xy, vec2<f32>(rc.lb_rxy.x, -rc.lb_rxy.y));
      g_w = vec3<f32>(gxy.x, gxy.y, g_w.z);
    } else if (half_id > 0) {
      let gxz = rot2_cs(g_w.xz, vec2<f32>(rc.rb_rxz.x, -rc.rb_rxz.y));
      g_w = vec3<f32>(gxz.x, g_w.y, gxz.y);
      let gxy = rot2_cs(g_w.xy, vec2<f32>(rc.rb_rxy.x, -rc.rb_rxy.y));
      g_w = vec3<f32>(gxy.x, gxy.y, g_w.z);
    }
    let g_tan = g_w - n * dot(g_w, n);
    let nb = normalize(n - g_tan * mix(0.85, 1.48, cleaved));

    let dark_basalt = vec3<f32>(0.028, 0.031, 0.036);
    let mid_basalt  = vec3<f32>(0.072, 0.076, 0.082);
    let iron_ash    = vec3<f32>(0.095, 0.086, 0.078);
    let scorch_dark = vec3<f32>(0.010, 0.010, 0.012);
    let shear_ridge = vec3<f32>(0.118, 0.125, 0.136);
    var base_stone  = mix(dark_basalt, mid_basalt, smoothstep(0.18, 0.82, rock.x));
    base_stone = mix(base_stone, iron_ash, smoothstep(0.52, 0.88, pit_cl.x) * 0.35);
    let shear_fac  = smoothstep(0.46, 0.84, rock.x) * cleaved;
    let scorch_fac = (1.0 - smoothstep(0.16, 0.48, rock.x)) * cleaved;
    base_stone = mix(base_stone, scorch_dark, scorch_fac * 0.82);
    base_stone = mix(base_stone, shear_ridge, shear_fac * 0.72);

    let crystal_speck = smoothstep(0.80 - 0.08 * cleaved, 0.96, pit_hi.x) * (1.0 - cavity);
    let albedo = (base_stone + vec3<f32>(0.048, 0.052, 0.058) * crystal_speck) * (0.26 + 0.74 * cav_ao);
    let rough = clamp(0.86 - 0.24 * smoothstep(0.45, 0.88, rock.x) - 0.14 * shear_fac + 0.18 * cavity - 0.22 * crystal_speck, 0.42, 0.96);

    let ndv   = max(dot(nb, v), 0.001);
    let fv_u5 = pow5(1.0 - ndv);
    let a_r   = rough * rough;
    let a2_r  = a_r * a_r;
    let k_r   = (rough + 1.0) * (rough + 1.0) * 0.125;
    let gv_r  = ndv / (ndv * (1.0 - k_r) + k_r);

    var rad = vec3<f32>(0.0);
    let zero_l = min(i32(ubo.u_time_dpi.z), 0);
    for (var li = zero_l; li < 6; li = li + 1) {
      var l_dir = l_key;
      var l_col = col_key_light * sh_key;
      if (li == 1)      { l_dir = l_fill; l_col = col_fill_light; }
      else if (li == 2) { l_dir = l_rim;  l_col = col_rim_light * (0.45 + 0.55 * sh_key); }
      else if (li == 3) { l_dir = l_lava; l_col = col_lava_light / d2_lava; }
      else if (li == 4) { l_dir = l_mag;  l_col = col_magma_light / d2_mag; }
      else if (li == 5) { l_dir = l_ice;  l_col = col_ice_light / d2_ice; }
      rad += pbr_rock_light_pre(nb, v, l_dir, albedo, rough, ndv, fv_u5, a2_r, k_r, gv_r, l_col);
    }

    let refl_dir = reflect(-v, nb);
    let F_ibl = 0.04 + (max(1.0 - rough, 0.04) - 0.04) * fv_u5;
    let env_diff = eval_hdr_env(nb, 1.0, rc.lava_ignite);
    let env_spec = eval_hdr_env(refl_dir, rough, rc.lava_ignite);
    rad += (albedo * env_diff * (1.0 - F_ibl) + env_spec * F_ibl) * 0.95;
    rad *= ao * cav_ao;

    if (rc.lava_ignite > 0.02 && p.y < 0.05) {
      let d_lav = sd_lava_crescent(p, 1.0);
      let heat_prox = exp(-max(d_lav, 0.0) * 5.2) * rc.lava_ignite;
      let hot_crack = max(cavity * max(-nb.y * 0.70 + 0.30, 0.0), stress_crack * 0.95) * heat_prox;
      rad += blackbody_lin(1050.0 + 1950.0 * hot_crack) * hot_crack * 1.15;
    }

    if (cleaved > 0.01 && rc.lava_ignite > 0.05) {
      let bc = p_loc.yz - vec2<f32>(-0.10, 0.02);
      let blast_core = exp(-dot(bc, bc) * 2.6);
      let side_bias  = select(0.32, 0.95, half_id < 0);
      let hairline   = stress_crack * stress_crack;
      let ember_e    = clamp(hairline * cleaved * (0.28 + 0.72 * blast_core) * side_bias * rc.lava_ignite, 0.0, 1.0);
      rad += blackbody_lin(1050.0 + 1500.0 * ember_e) * ember_e * 0.85;
    }
    return rad;

  } else if (mat_id < 2.5) {
    let mf = magma_fissure_field(p + vec3<f32>(0.0, -tm * 0.08, tm * 0.02));
    let vein = mf.x;
    let bevel_edge = clamp(1.0 - abs(n.z), 0.0, 1.0);
    let tip_heat   = exp(-max(p.y + 0.82, 0.0) * 1.65);

    let g_tan = mf.yzw - n * dot(mf.yzw, n);
    let nb = normalize(n - g_tan * 0.28);

    let u_m = 1.0 - max(dot(nb, v), 0.0);
    let u_m2 = u_m * u_m;
    let crust_alb = vec3<f32>(0.018, 0.012, 0.011);
    let crust_rad = pbr_rock_light(nb, v, l_key, crust_alb, 0.56, col_key_light) * sh_key
                  + pbr_rock_light(nb, v, l_rim, crust_alb, 0.44, col_rim_light)
                  + eval_hdr_env(reflect(-v, nb), 0.46, rc.lava_ignite) * (0.05 + 0.20 * u_m2 * u_m2);

    let core_temp = clamp(vein * 1.02 + tip_heat * 0.52 + bevel_edge * 0.36, 0.0, 1.22);
    let molten = blackbody_lin(980.0 + 2300.0 * core_temp);
    let molten_mask = smoothstep(0.18, 0.72, vein + tip_heat * 0.45 + bevel_edge * 0.24);
    return mix(crust_rad * ao + molten * 0.12, molten * (0.80 + 0.20 * ao), molten_mask);

  } else if (mat_id < 3.5) {
    let refr = refract(rd, n, 1.0 / 1.31);
    let col_lava_light  = vec3<f32>(4.5, 0.80, 0.06) * (0.015 + 1.35 * rc.lava_ignite);
    let col_magma_light = vec3<f32>(3.1, 0.56, 0.04);
    let to_lava = vec3<f32>(0.0, -1.04, 0.08) - p;
    let d2_lava = dot(to_lava, to_lava) + 0.22;
    let l_lava  = to_lava * inverseSqrt(max(dot(to_lava, to_lava), 1e-6));
    let to_mag = vec3<f32>(-0.22, rc.crest_y + 0.10, 0.24) - p;
    let d2_mag = dot(to_mag, to_mag) + 0.18;
    let l_mag  = to_mag * inverseSqrt(max(dot(to_mag, to_mag), 1e-6));

    let n_surf = vnoise3_grad(p * 11.5);
    let g_tan  = n_surf.yzw - n * dot(n_surf.yzw, n);
    let ni     = normalize(n - g_tan * 0.065);

    let ndv = max(dot(ni, v), 0.0);
    let F0  = 0.018;
    let fresnel = F0 + (1.0 - F0) * pow5(1.0 - ndv);

    let p_in1 = p + refr * 0.08 + vec3<f32>(0.0, tm * 0.015, 0.0);
    let p_in2 = p + refr * 0.18 + vec3<f32>(2.3, tm * 0.008, 1.1);
    let f1 = vnoise3_grad(p_in1 * 7.5).x;
    let f2 = vnoise3_grad(p_in2 * 14.5).x;
    let sheet = (1.0 - smoothstep(0.0, 0.055, abs(f1 - 0.50))) * 0.55
              + (1.0 - smoothstep(0.0, 0.045, abs(f2 - 0.50))) * 0.35;
    let frost_cloud = smoothstep(0.42, 0.85, f1 * 0.65 + f2 * 0.35);

    let bevel_edge = clamp(1.0 - abs(n.z), 0.0, 1.0);
    let thickness  = mix(1.45, 0.32, bevel_edge) * mix(0.75, 1.35, 1.0 - ndv);
    let sigma_a    = vec3<f32>(3.85, 0.68, 0.14);
    let transmit   = exp(-sigma_a * thickness * 1.40);

    let env_refr   = eval_hdr_env(refr, 0.25, rc.lava_ignite);
    var ice_body   = (vec3<f32>(0.035, 0.42, 1.05) * (0.65 + 0.55 * frost_cloud) + env_refr * 0.55) * transmit * (0.45 + 0.55 * ao);
    let ice_sheets = vec3<f32>(0.58, 1.35, 2.05) * sheet * (0.45 + 0.55 * transmit);
    ice_body += vec3<f32>(0.18, 0.82, 1.48) * bevel_edge * 0.32;

    let env_refl = eval_hdr_env(reflect(-v, ni), 0.06, rc.lava_ignite) * 1.45;
    var spec_col = vec3<f32>(0.0);
    spec_col += vec3<f32>(1.25, 1.62, 2.15) * ggx_spec(ni, v, l_key, 0.045) * 1.65 * sh_key;
    spec_col += vec3<f32>(1.10, 1.50, 2.05) * ggx_spec(ni, v, l_rim, 0.040) * 2.10;
    spec_col += col_magma_light * ggx_spec(ni, v, l_mag, 0.085) * (0.34 / d2_mag);
    spec_col += col_lava_light  * ggx_spec(ni, v, l_lava, 0.110) * (0.24 / d2_lava);

    return mix(ice_body + ice_sheets, env_refl, clamp(fresnel * 1.35, 0.0, 0.92)) + spec_col;

  } else {
    let mf = magma_fissure_field(p * 1.22 + vec3<f32>(0.0, -tm * 0.09, tm * 0.05));
    let vein = mf.x;
    let ch_d = p.xy - vec2<f32>(0.0, -1.06);
    let center_hot = exp(-dot(ch_d, ch_d) * 8.5);
    var is_drip = 0.0;
    if ((rc.mask & 32768u) != 0u) {
      let d_cres_here = sd_lava_crescent(p, rc.lava_ignite);
      let d_drip_here = sd_magma_drips(p, tm, rc.lava_ignite);
      is_drip = 1.0 - smoothstep(-0.015, 0.025, d_drip_here - d_cres_here);
    }

    let g_tan = mf.yzw - n * dot(mf.yzw, n);
    let nb = normalize(n - g_tan * mix(0.36, 0.05, is_drip));
    let ndv_l = max(dot(nb, v), 0.0);

    let crust_alb = vec3<f32>(0.016, 0.011, 0.010);
    let crust_rad = pbr_rock_light(nb, v, l_key, crust_alb, 0.62, col_key_light)
                  + eval_hdr_env(reflect(-v, nb), mix(0.52, 0.10, is_drip), rc.lava_ignite) * mix(0.12, 0.55, is_drip);
    let drip_gloss = vec3<f32>(1.15, 0.72, 0.36) * (ggx_spec(nb, v, l_key, 0.08) * 0.50 + ggx_spec(nb, v, l_rim, 0.10) * 0.35) * is_drip;

    let drip_temp = clamp((0.14 + 0.62 * pow(ndv_l, 1.45) + vein * 0.16) * rc.lava_ignite, 0.0, 0.96);
    let drip_molten = blackbody_lin(960.0 + 2150.0 * drip_temp) * (0.30 + 0.62 * rc.lava_ignite) + drip_gloss;

    let temp = clamp((vein * 0.96 + center_hot * 0.48) * rc.lava_ignite, 0.0, 1.22);
    let molten = blackbody_lin(960.0 + 2320.0 * temp) * (0.34 + 0.88 * rc.lava_ignite);
    let molten_mask = smoothstep(0.18, 0.68, vein + center_hot * 0.36);
    let cres_col = mix(crust_rad + molten * 0.10, molten, molten_mask);
    return mix(cres_col, drip_molten + crust_rad * 0.35, is_drip);
  }
}

fn ember_hash24(p: vec2<f32>) -> vec4<f32> {
  let cp = p - 512.0 * floor(p * (1.0 / 512.0));
  var p4 = fract(vec4<f32>(cp.x, cp.y, cp.x, cp.y) * vec4<f32>(0.1031, 0.1030, 0.0973, 0.1099));
  p4 += vec4<f32>(dot(p4, p4.wzxy + vec4<f32>(33.33)));
  return fract((p4.xxyz + p4.yzzw) * p4.zywx);
}

fn eval_embers(uv_cam: vec2<f32>, tm: f32, lava_ignite: f32, gpu_tier: f32) -> vec3<f32> {
  if (lava_ignite < 0.05 || uv_cam.y < -0.52 || uv_cam.y > 0.72) { return vec3<f32>(0.0); }
  var acc = vec3<f32>(0.0);

  // Layer 1: Rising turbulent volcanic sparks + pinpoint right-side frost glints (cell = 0.22)
  let S1 = 0.22;
  let scroll1 = vec2<f32>(-0.08, 0.82) * tm;
  let p1 = uv_cam * (1.0 / S1) - scroll1;
  let base1 = floor(p1 - vec2<f32>(0.5));
  for (var oy = 0; oy < 2; oy = oy + 1) {
    for (var ox = 0; ox < 2; ox = ox + 1) {
      let c = base1 + vec2<f32>(f32(ox), f32(oy));
      let h = ember_hash24(c);
      let is_fire  = (h.w < 0.56);
      let is_frost = (!is_fire && h.w > 0.68);
      if (!is_fire && !is_frost) { continue; }

      let ph = tm * (1.8 + 1.4 * h.z) + h.y * 40.0;
      let loc = vec2<f32>(0.22 + 0.56 * h.x + 0.075 * sin(ph),
                          0.24 + 0.52 * h.y);
      let pos = (c + loc + scroll1) * S1;

      if (is_frost) {
        if (pos.x < 0.02 || pos.x > 0.44 || pos.y < -0.26 || pos.y > 0.62) { continue; }
      }
      let pa = uv_cam - pos;
      if (abs(pa.x) > 0.034 || abs(pa.y) > 0.038) { continue; }

      let env = (1.0 - smoothstep(0.16, 0.76, abs(pos.x)))
              * smoothstep(-0.48, -0.26, pos.y)
              * (1.0 - smoothstep(0.16, 0.68, pos.y));
      if (env < 0.01) { continue; }

      var vel = vec2<f32>(-0.08 + 0.075 * (1.8 + 1.4 * h.z) * cos(ph) + (h.x - 0.5) * 0.55, 0.82)
              * (S1 * (0.026 + 0.024 * h.z));
      if (is_frost) {
        vel = vec2<f32>(cos(ph) * 0.003, 0.0045);
      }
      let vl2 = max(dot(vel, vel), 1e-8);
      let t_s = clamp(dot(pa, -vel) / vl2, 0.0, 1.0);
      let d_v = pa + vel * t_s;
      let d2  = dot(d_v, d_v);

      let cool = clamp((pos.y + 0.42) * 0.92, 0.0, 1.0);
      let rad  = select(mix(0.00068, 0.00168, h.z * h.z) * (1.0 - 0.36 * cool), 0.00105, is_frost);
      let r2   = max(rad * rad, 1e-8);
      let core = exp(-d2 / r2);
      let glow = select(exp(-d2 / (r2 * 9.0)) * 0.14, 0.0, is_frost);

      let f0   = 0.5 + 0.5 * sin(tm * (11.0 + 13.0 * h.x) + h.y * 57.0);
      let flk  = select(0.38 + 0.62 * (f0 * f0), 0.55 + 0.45 * (f0 * f0), is_frost);

      var col = vec3<f32>(0.0);
      if (is_frost) {
        col = vec3<f32>(0.45, 1.55, 2.65) * 1.15;
      } else {
        let temp = mix(2920.0, 1080.0, cool) + (h.w - 0.28) * 620.0;
        col = blackbody_lin(temp) * 1.20;
      }
      acc += col * (core + glow) * env * flk * lava_ignite;
    }
  }

  // Layer 2: Fast hairline diagonal ballistic forge sparks (cell = 0.29, full GPU tier)
  if (gpu_tier >= 1.5) {
    let S2 = 0.29;
    let scroll2 = vec2<f32>(0.28, 1.48) * tm;
    let p2 = uv_cam * (1.0 / S2) - scroll2;
    let base2 = floor(p2 - vec2<f32>(0.5));
    for (var oy = 0; oy < 2; oy = oy + 1) {
      for (var ox = 0; ox < 2; ox = ox + 1) {
        let c = base2 + vec2<f32>(f32(ox), f32(oy));
        let h = ember_hash24(c + vec2<f32>(137.0, 293.0));
        if (h.w >= 0.36) { continue; }

        let ph = tm * (2.6 + 1.6 * h.z) + h.y * 37.0;
        let loc = vec2<f32>(0.24 + 0.52 * h.x + 0.050 * sin(ph),
                            0.28 + 0.50 * h.y);
        let pos = (c + loc + scroll2) * S2;
        let pa  = uv_cam - pos;
        if (abs(pa.x) > 0.038 || abs(pa.y) > 0.048) { continue; }

        let env = (1.0 - smoothstep(0.14, 0.74, abs(pos.x)))
                * smoothstep(-0.46, -0.22, pos.y)
                * (1.0 - smoothstep(0.12, 0.68, pos.y));
        if (env < 0.01) { continue; }

        let vel = vec2<f32>(0.28 + 0.050 * (2.6 + 1.6 * h.z) * cos(ph) + (h.x - 0.5) * 1.10,
                            1.48) * (S2 * (0.036 + 0.028 * h.z));
        let vl2 = max(dot(vel, vel), 1e-8);
        let t_s = clamp(dot(pa, -vel) / vl2, 0.0, 1.0);
        let d_v = pa + vel * t_s;
        let d2  = dot(d_v, d_v);

        let cool = clamp((pos.y + 0.42) * 0.88, 0.0, 1.0);
        let rad  = mix(0.00058, 0.00110, h.z) * (1.0 - 0.35 * cool);
        let r2   = max(rad * rad, 1e-8);
        let core = exp(-d2 / r2);
        let glow = exp(-d2 / (r2 * 9.0)) * 0.14;

        let f0   = 0.5 + 0.5 * sin(tm * (14.0 + 12.0 * h.x) + h.y * 61.0);
        let flk  = 0.40 + 0.60 * (f0 * f0);
        let temp = mix(3180.0, 1380.0, cool) + (h.w - 0.18) * 750.0;
        let col  = blackbody_lin(temp) * 1.45;
        acc += col * (core + glow) * env * flk * lava_ignite;
      }
    }
  }

  return acc;
}

fn seg_d2(p: vec2<f32>, a: vec2<f32>, b: vec2<f32>) -> f32 {
  let pa = p - a;
  let ba = b - a;
  let h = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-8), 0.0, 1.0);
  let d = pa - ba * h;
  return dot(d, d);
}

fn eval_lightning(uv_cam: vec2<f32>, tm: f32, lava_ignite: f32, reduced_motion: f32) -> vec3<f32> {
  if (lava_ignite < 0.35 || reduced_motion > 0.5) { return vec3<f32>(0.0); }
  var acc = vec3<f32>(0.0);
  let zero = min(i32(ubo.u_time_dpi.z), 0);
  for (var b_idx = zero; b_idx < 4; b_idx = b_idx + 1) {
    var a = vec2<f32>(0.0);
    var b = vec2<f32>(0.0);
    var per = 1.75;
    var ph  = 0.065;
    if (b_idx == 0) {
      a = vec2<f32>(-0.055,  0.115); b = vec2<f32>( 0.068, -0.025); per = 1.75; ph = 0.065;
    } else if (b_idx == 1) {
      a = vec2<f32>( 0.088,  0.145); b = vec2<f32>( 0.245,  0.025); per = 2.05; ph = 1.585;
    } else if (b_idx == 2) {
      a = vec2<f32>(-0.088, -0.020); b = vec2<f32>(-0.240,  0.085); per = 2.28; ph = 0.880;
    } else {
      a = vec2<f32>( 0.115,  0.245); b = vec2<f32>( 0.255,  0.195); per = 1.48; ph = 0.420;
    }

    let cyc = floor((tm + ph) / per);
    let lt  = (tm + ph) - cyc * per;
    if (lt > 0.115) { continue; }

    let bmin = min(a, b) - vec2<f32>(0.055);
    let bmax = max(a, b) + vec2<f32>(0.055);
    if (uv_cam.x < bmin.x || uv_cam.x > bmax.x || uv_cam.y < bmin.y || uv_cam.y > bmax.y) { continue; }

    let env1 = exp(-pow((lt - 0.032) / 0.018, 2.0));
    let env2 = exp(-pow((lt - 0.076) / 0.019, 2.0)) * 0.70;
    let env  = max(env1, env2) * smoothstep(0.0, 0.008, lt) * (1.0 - smoothstep(0.088, 0.115, lt));
    if (env < 0.01) { continue; }

    let ab   = b - a;
    let blen = max(length(ab), 1e-4);
    let perp = vec2<f32>(-ab.y, ab.x) / blen;
    let seed = cyc * 17.3 + f32(b_idx) * 31.7;

    let v1 = mix(a, b, 0.20) + perp * ((hash12(vec2<f32>(seed, 1.3)) - 0.5) * 0.26 * blen);
    let v2 = mix(a, b, 0.41) + perp * ((hash12(vec2<f32>(seed, 2.7)) - 0.5) * 0.34 * blen);
    let v3 = mix(a, b, 0.62) + perp * ((hash12(vec2<f32>(seed, 4.1)) - 0.5) * 0.30 * blen);
    let v4 = mix(a, b, 0.81) + perp * ((hash12(vec2<f32>(seed, 5.9)) - 0.5) * 0.22 * blen);

    var d2 = seg_d2(uv_cam, a, v1);
    d2 = min(d2, seg_d2(uv_cam, v1, v2));
    d2 = min(d2, seg_d2(uv_cam, v2, v3));
    d2 = min(d2, seg_d2(uv_cam, v3, v4));
    d2 = min(d2, seg_d2(uv_cam, v4, b));

    let f_sign = select(-1.0, 1.0, hash12(vec2<f32>(seed, 7.3)) >= 0.5);
    let f_mid  = v2 + ab * 0.17 + perp * (f_sign * 0.14 * blen);
    let f_end  = v2 + ab * 0.34 + perp * (f_sign * 0.24 * blen);
    let fd2    = min(seg_d2(uv_cam, v2, f_mid), seg_d2(uv_cam, f_mid, f_end));

    let core = exp(-d2 / (0.00065 * 0.00065)) + exp(-fd2 / (0.00050 * 0.00050)) * 0.52;
    let aura = (exp(-d2 / (0.0042 * 0.0042)) + exp(-fd2 / (0.0032 * 0.0032)) * 0.45) * 0.30;

    let bolt_col = vec3<f32>(1.85, 2.35, 3.10) * core + vec3<f32>(0.32, 0.62, 2.35) * aura;
    acc += bolt_col * env * smoothstep(0.35, 0.85, lava_ignite);
  }
  return acc;
}

@fragment
fn fs_main(@location(0) v_uv: vec2<f32>,
           @location(1) v_local_px: vec2<f32>,
           @location(2) v_screen_px: vec2<f32>) -> @location(0) vec4<f32> {
  if (v_screen_px.x < ubo.u_clip_rect.x - 1.0 || v_screen_px.y < ubo.u_clip_rect.y - 1.0 ||
      v_screen_px.x > ubo.u_clip_rect.z + 1.0 || v_screen_px.y > ubo.u_clip_rect.w + 1.0) {
    discard;
  }
  var clip_mask = 1.0;
  let max_cr = max(max(ubo.u_clip_radii.x, ubo.u_clip_radii.y), max(ubo.u_clip_radii.z, ubo.u_clip_radii.w));
  if (max_cr > 0.5) {
    let ch = max((ubo.u_clip_rect.zw - ubo.u_clip_rect.xy) * 0.5, vec2<f32>(0.5));
    let dc = sd_rbox(v_screen_px - (ubo.u_clip_rect.xy + ch), ch, ubo.u_clip_radii);
    clip_mask = smoothstep(0.6, -0.6, dc);
    if (clip_mask <= 0.001) { discard; }
  } else if (v_screen_px.x < ubo.u_clip_rect.x || v_screen_px.y < ubo.u_clip_rect.y ||
             v_screen_px.x > ubo.u_clip_rect.z || v_screen_px.y > ubo.u_clip_rect.w) {
    discard;
  }

  let sz = max(ubo.u_rect_px.zw, vec2<f32>(1.0));
  let half_sz = sz * 0.5;
  var r_mask = 1.0;
  let max_r = max(max(ubo.u_radii.x, ubo.u_radii.y), max(ubo.u_radii.z, ubo.u_radii.w));
  if (max_r > 0.5) {
    let d_box = sd_rbox(v_local_px - half_sz, half_sz, ubo.u_radii);
    r_mask = smoothstep(0.6, -0.6, d_box);
    if (r_mask <= 0.001) { discard; }
  }
  let mask = clip_mask * r_mask;

  let tm          = ubo.u_params[0].x;
  let shatter_t   = ubo.u_params[0].y;
  let crest_y     = ubo.u_params[0].z;
  let cam_yaw     = ubo.u_params[1].x;
  let cam_pitch   = ubo.u_params[1].y;
  let cam_dist    = ubo.u_params[1].z;
  let cam_y_off   = ubo.u_params[1].w;
  let lava_ignite = ubo.u_params[2].x;
  let impact_fl   = ubo.u_params[2].y;
  let gpu_tier    = ubo.u_params[2].z;
  let max_steps   = i32(clamp(ubo.u_params[2].w, 14.0, 36.0));
  let hero_y_sh   = ubo.u_params[11].y;
  let hero_x_sh   = ubo.u_params[11].z;

  var uv_centered = (v_local_px - half_sz) / max(min(sz.x, sz.y), 1.0);
  uv_centered.y = -uv_centered.y;
  let uv_shifted = uv_centered - vec2<f32>(hero_x_sh, hero_y_sh);

  let cam_target = vec3<f32>(0.0, cam_y_off, 0.0);
  let ro = cam_target + vec3<f32>(
    sin(cam_yaw) * cos(cam_pitch) * cam_dist,
    sin(cam_pitch) * cam_dist,
    cos(cam_yaw) * cos(cam_pitch) * cam_dist
  );
  let fwd    = normalize(cam_target - ro);
  let right  = normalize(cross(fwd, vec3<f32>(0.0, 1.0, 0.0)));
  let up     = cross(right, fwd);
  let rd     = normalize(fwd * 1.62 + right * uv_shifted.x + up * uv_shifted.y);
  let inv_rd = vec3<f32>(1.0) / (rd + vec3<f32>(1e-7));

  let bg_obsidian = vec3<f32>(0.0037, 0.0053, 0.0082);
  var col = bg_obsidian;

  let r_bg = length(uv_shifted * vec2<f32>(0.85, 1.0));
  let d_w = uv_shifted - vec2<f32>(-0.07, -0.22);
  let d_c = uv_shifted - vec2<f32>( 0.09,  0.10);
  let d_l = uv_shifted - vec2<f32>( 0.00, -0.34);
  let crest_vis = clamp(1.0 - max(crest_y - 0.6, 0.0) * 0.55, 0.0, 1.0);
  col += vec3<f32>(1.15, 0.25, 0.02) * exp(-dot(d_w, d_w) * 14.0) * (0.065 * crest_vis);
  col += vec3<f32>(0.07, 0.58, 1.15) * exp(-dot(d_c, d_c) * 15.0) * (0.055 * crest_vis);
  col += vec3<f32>(1.35, 0.30, 0.02) * exp(-dot(d_l, d_l) * 9.5)  * (0.090 * lava_ignite);

  let outer_r = select(1.98, 2.15 + crest_y, crest_y > 0.5);
  let b_scene = isect_sphere(ro, rd, vec3<f32>(0.0, -0.08, 0.0), outer_r);
  if (b_scene.y > max(b_scene.x, 0.05)) {
    var rc: RayCtx;
    rc.mask = 0u;
    rc.crest_y = crest_y;
    rc.lava_ignite = lava_ignite;
    rc.shatter_t = shatter_t;
    rc.tm = tm;
    let lb = ubo.u_params[3];
    let rb = ubo.u_params[4];
    rc.lb_pos = lb.xyz;
    rc.rb_pos = rb.xyz;
    rc.lb_rxy = vec2<f32>(cos(-lb.w), sin(-lb.w));
    rc.lb_rxz = vec2<f32>(cos(shatter_t * 0.18), sin(shatter_t * 0.18));
    rc.rb_rxy = vec2<f32>(cos(-rb.w), sin(-rb.w));
    rc.rb_rxz = vec2<f32>(cos(-shatter_t * 0.18), sin(-shatter_t * 0.18));

    var t_min = 1e6;
    var t_max = 0.0;

    let bm = isect_aabb(ro, inv_rd, vec3<f32>(-0.24, crest_y + 0.14, 0.05), vec3<f32>(0.24, 1.06, 0.14));
    if (bm.y > max(bm.x, 0.05)) {
      rc.mask |= 1u;
      t_min = min(t_min, max(bm.x, 0.05));
      t_max = max(t_max, bm.y);
    }
    let bi = isect_aabb(ro, inv_rd, vec3<f32>(0.16, crest_y + 0.14, 0.05), vec3<f32>(0.30, 1.06, 0.14));
    if (bi.y > max(bi.x, 0.05)) {
      rc.mask |= 2u;
      t_min = min(t_min, max(bi.x, 0.05));
      t_max = max(t_max, bi.y);
    }
    let bl = isect_sphere(ro, rd, lb.xyz, 0.94);
    if (bl.y > max(bl.x, 0.05)) {
      rc.mask |= 4u;
      t_min = min(t_min, max(bl.x, 0.05));
      t_max = max(t_max, bl.y);
    }
    let br = isect_sphere(ro, rd, rb.xyz, 0.94);
    if (br.y > max(br.x, 0.05)) {
      rc.mask |= 8u;
      t_min = min(t_min, max(br.x, 0.05));
      t_max = max(t_max, br.y);
    }
    if (lava_ignite > 0.02) {
      let blav = isect_aabb(ro, inv_rd, vec3<f32>(0.0, -0.80, 0.02), vec3<f32>(1.18, 0.44, 0.16));
      if (blav.y > max(blav.x, 0.05)) {
        rc.mask |= 16u;
        t_min = min(t_min, max(blav.x, 0.05));
        t_max = max(t_max, blav.y);
      }
      if (lava_ignite > 0.12) {
        let bdrip = isect_aabb(ro, inv_rd, vec3<f32>(0.0, -1.04, 0.04), vec3<f32>(0.54, 0.68, 0.14));
        if (bdrip.y > max(bdrip.x, 0.05)) {
          rc.mask |= 32768u;
          t_min = min(t_min, max(bdrip.x, 0.05));
          t_max = max(t_max, bdrip.y);
        }
      }
    }
    if (shatter_t > 0.02) {
      let zero = min(i32(ubo.u_time_dpi.z), 0);
      for (var i = zero; i < 10; i = i + 1) {
        let sh = get_shard_param(i);
        let b_rad = select(0.17, 0.23, i == 6 || i == 7);
        let bs = isect_sphere(ro, rd, sh.xyz, b_rad);
        if (bs.y > max(bs.x, 0.05)) {
          rc.mask |= (1u << u32(5 + i));
          t_min = min(t_min, max(bs.x, 0.05));
          t_max = max(t_max, bs.y);
        }
      }
    }

    if (rc.mask != 0u) {
      var t = t_min;
      var hit_mat = MAT_NONE;
      var hit_bit = 0u;
      for (var i = 0; i < 36; i = i + 1) {
        if (i >= max_steps || t > t_max) { break; }
        let p = ro + rd * t;
        let res = map_culled(p, rc);
        let d = res.x;
        if (d < 0.0014 * t) {
          hit_mat = res.y;
          hit_bit = u32(res.z + 0.5);
          break;
        }
        t += select(d * 0.92, d, d > 0.06);
      }
      if (hit_mat > 0.5) {
        let hp = ro + rd * t;
        var rc_norm = rc;
        rc_norm.mask = select(hit_bit, rc.mask & (16u | 32768u), hit_mat > 3.5);
        let hn = calc_normal(hp, 0.0014 * t, rc_norm);
        col = shade_surface(hp, hn, rd, hit_mat, tm, gpu_tier, rc);
      }
    }
  }

  if (impact_fl > 0.001) {
    let df = uv_shifted - vec2<f32>(0.0, -0.14);
    let r_imp = length(df);
    let fl = exp(-dot(df, df) * 7.5) * 0.48;
    let ring_r = 0.06 + max(tm - 0.96, 0.0) * 1.48;
    let ring = exp(-pow((r_imp - ring_r) * 20.0, 2.0)) * exp(-r_imp * 2.2);
    col += vec3<f32>(2.4, 0.86, 0.26) * (fl + ring * 0.95) * impact_fl;
  }
  if (gpu_tier >= 1.0 && abs(uv_shifted.x) < 0.72 && r_bg < 0.88) {
    col += eval_embers(uv_shifted, tm, lava_ignite, gpu_tier);
  }
  if (abs(uv_shifted.x) < 0.42 && abs(uv_shifted.y - 0.08) < 0.36) {
    col += eval_lightning(uv_shifted, tm, lava_ignite, ubo.u_flags.y);
  }

  let edge_v = smoothstep(1.38, 0.48, r_bg);
  col = mix(bg_obsidian, col, clamp(edge_v * 0.85 + 0.15, 0.0, 1.0));

  col = agx_tonemap(col);
  col = col * 1.65;
  let dither = blue_dither(v_screen_px) * (1.0 / 510.0);
  col = max(col + vec3<f32>(dither), vec3<f32>(0.0));

  return vec4<f32>(col * mask, mask);
}
