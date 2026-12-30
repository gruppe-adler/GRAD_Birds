"""
make_pbr_maps.py
Converts the 4 Nano Banana macro photogrammetry albedo scans into seamless
2048x2048 Enfusion MatPBRBasic texture pairs (BCR.tif + NMO.tif) with:
  - Subtle high-frequency-preserving seamless border crossfade (periodic wrap)
  - Multi-scale Scharr height-to-Normal (3 spatial octaves, DirectX Green-down)
  - Multi-scale Cavity Ambient Occlusion packed into NMO.A
  - Physically calibrated dielectric Roughness packed into BCR.A
  - Exposure-calibrated sRGB Albedo in BCR.RGB

Run via Blender headless:
  blender -b --factory-startup --python-exit-code 1 -P Docs/birds/generator/nests/make_pbr_maps.py
"""
import bpy
import os
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ADDON = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
OUT_DIR = os.path.join(ADDON, "Assets", "Animals", "Birds", "Nests", "Data")
ART_DIR = r"C:\Users\nomisum\.gemini\antigravity\brain\c8074f21-3577-492f-8343-8211a040a088"
os.makedirs(OUT_DIR, exist_ok=True)

SIZE = 2048

# (output_base, source_jpg, normal_strength, rough_min, rough_max, ao_strength, exp_scale)
SOURCES = [
    ("GZ_NestTex_WoolFleece", "nest_pbr_wool_fleece_1798562529107.jpg", 3.4, 0.86, 0.98, 0.62, 0.92),
    ("GZ_NestTex_TwigsDense", "nest_pbr_twigs_dense_1798562531712.jpg", 4.6, 0.78, 0.96, 0.78, 0.96),
    ("GZ_NestTex_GrassWoven", "nest_pbr_grass_woven_1798562529938.jpg", 3.8, 0.82, 0.96, 0.68, 0.94),
    ("GZ_NestTex_RockyScrape", "nest_pbr_rocky_scrape_1798562531166.jpg", 4.2, 0.76, 0.95, 0.70, 0.92),
]


def gaussian_blur_periodic(arr, sigma):
    """Fast periodic 2D Gaussian blur via FFT (100% tileable wrap, zero edge artifacts)."""
    h, w = arr.shape[:2]
    fy = np.fft.fftfreq(h)
    fx = np.fft.rfftfreq(w)
    g = np.exp(-2.0 * (np.pi * sigma) ** 2 * (fy[:, None] ** 2 + fx[None, :] ** 2))
    if arr.ndim == 2:
        return np.fft.irfft2(np.fft.rfft2(arr) * g, s=(h, w)).astype(np.float32)
    out = np.empty_like(arr)
    for c in range(arr.shape[2]):
        out[..., c] = np.fft.irfft2(np.fft.rfft2(arr[..., c]) * g, s=(h, w))
    return out.astype(np.float32)


def make_seamless(rgb, border_frac=0.07):
    """Subtle mirror/offset cross-fade along tile boundaries so UV wrapping is invisible."""
    h, w, _ = rgb.shape
    rolled = np.roll(np.roll(rgb, h // 2, axis=0), w // 2, axis=1)
    # Build smooth weight = 1 in interior, fading smoothly to 0 at edges
    y = np.linspace(0.0, 1.0, h, dtype=np.float32)
    x = np.linspace(0.0, 1.0, w, dtype=np.float32)
    dy = np.minimum(y, 1.0 - y) / border_frac
    dx = np.minimum(x, 1.0 - x) / border_frac
    wy = np.clip(dy, 0.0, 1.0)
    wx = np.clip(dx, 0.0, 1.0)
    # Smoothstep
    wy = wy * wy * (3.0 - 2.0 * wy)
    wx = wx * wx * (3.0 - 2.0 * wx)
    mask = (wy[:, None] * wx[None, :])[..., None]
    # Preserve local variance in blended zone (avoids ghostly blurred seams!)
    mean_a = gaussian_blur_periodic(rgb, 18.0)
    mean_b = gaussian_blur_periodic(rolled, 18.0)
    hi_a = rgb - mean_a
    hi_b = rolled - mean_b
    low_blend = mean_a * mask + mean_b * (1.0 - mask)
    # Variance-preserving blend of high frequencies
    denom = np.sqrt(mask * mask + (1.0 - mask) ** 2 + 1e-6)
    hi_blend = (hi_a * mask + hi_b * (1.0 - mask)) / denom
    return np.clip(low_blend + hi_blend, 0.0, 1.0)


def scharr_grad(hmap):
    """Periodic Scharr gradient (accurate diagonal isotropy for organic twigs/fibers)."""
    xp = np.roll(hmap, -1, axis=1)
    xm = np.roll(hmap, 1, axis=1)
    yp = np.roll(hmap, -1, axis=0)
    ym = np.roll(hmap, 1, axis=0)
    xpyp = np.roll(xp, -1, axis=0)
    xmyp = np.roll(xm, -1, axis=0)
    xpym = np.roll(xp, 1, axis=0)
    xmym = np.roll(xm, 1, axis=0)
    dx = (3.0 * xpym + 10.0 * xp + 3.0 * xpyp - 3.0 * xmym - 10.0 * xm - 3.0 * xmyp) / 32.0
    dy = (3.0 * xmyp + 10.0 * yp + 3.0 * xpyp - 3.0 * xmym - 10.0 * ym - 3.0 * xpym) / 32.0
    return dx, dy


def build_pbr(name, src_file, norm_str, r_min, r_max, ao_str, exp_scale):
    src_path = os.path.join(ART_DIR, src_file)
    assert os.path.exists(src_path), f"Missing {src_path}"

    img = bpy.data.images.load(src_path)
    img.colorspace_settings.name = "Non-Color"  # read raw sRGB bytes without double gamma!
    img.scale(SIZE, SIZE)
    px = np.empty(SIZE * SIZE * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    bpy.data.images.remove(img)
    rgb = px.reshape(SIZE, SIZE, 4)[..., :3]  # Blender bottom-up, sRGB 0..1

    # 1. Enforce mathematically seamless wrap
    rgb = make_seamless(rgb, border_frac=0.065)

    # 2. Gentle micro-contrast unsharp mask + Enfusion sun exposure calibration
    blur_fine = gaussian_blur_periodic(rgb, 1.4)
    rgb = np.clip(rgb + 0.28 * (rgb - blur_fine), 0.0, 1.0)
    # Calibrate slightly for bright daylight PBR
    rgb_cal = np.clip(rgb * exp_scale, 0.0, 1.0)

    # 3. Height field from perceptual luminance + warm fiber emphasis
    lum = 0.299 * rgb[..., 0] + 0.587 * rgb[..., 1] + 0.114 * rgb[..., 2]
    # Normalize height range cleanly
    lo, hi = np.percentile(lum, [2.0, 98.5])
    hmap = np.clip((lum - lo) / max(hi - lo, 1e-4), 0.0, 1.0)

    # 4. Multi-scale Tangent-Space Normal Map (3 octaves: micro fiber + medium twig + macro clump)
    h1 = gaussian_blur_periodic(hmap, 0.7)
    h2 = gaussian_blur_periodic(hmap, 2.8)
    h3 = gaussian_blur_periodic(hmap, 9.0)
    dx1, dy1 = scharr_grad(h1)
    dx2, dy2 = scharr_grad(h2)
    dx3, dy3 = scharr_grad(h3)
    dx = (dx1 * 0.50 + dx2 * 0.35 + dx3 * 0.15) * norm_str
    dy = (dy1 * 0.50 + dy2 * 0.35 + dy3 * 0.15) * norm_str

    # Blender pixel rows go bottom-to-top (+Y = up in image), DirectX NMO expects +G = down
    nx = -dx
    ny = -dy
    nz = np.ones_like(nx)
    inv_len = 1.0 / np.sqrt(nx * nx + ny * ny + nz * nz + 1e-8)
    nx *= inv_len
    ny *= inv_len
    nz *= inv_len

    # Pack DirectX Normal: R = nx*0.5+0.5, G = 1 - (ny*0.5+0.5)
    nmo_r = np.clip(nx * 0.5 + 0.5, 0.0, 1.0)
    nmo_g = np.clip(1.0 - (ny * 0.5 + 0.5), 0.0, 1.0)
    nmo_b = np.zeros_like(nmo_r)  # dielectric organic metalness = 0

    # 5. Multi-scale Cavity Ambient Occlusion (NMO.A)
    macro_avg = gaussian_blur_periodic(hmap, 14.0)
    med_avg = gaussian_blur_periodic(hmap, 4.0)
    cav = np.clip((hmap - macro_avg) * 1.4 + (hmap - med_avg) * 0.8 + 0.55, 0.0, 1.0)
    ao = np.clip(1.0 - ao_str * (1.0 - cav) * (1.0 - 0.5 * hmap), 0.22, 1.0)

    # Subtle cavity micro-shadowing baked gently into albedo (20% AO depth for crisp crevices)
    bcr_rgb = np.clip(rgb_cal * (0.80 + 0.20 * ao[..., None]), 0.0, 1.0)

    # 6. Spatially varying dielectric Roughness (BCR.A): higher in recessed dark crevices, slightly smoother on bright tips/pebbles
    rough = np.clip(r_max - (r_max - r_min) * (0.65 * hmap + 0.35 * ao), r_min, r_max)

    bcr = np.dstack([bcr_rgb, rough]).astype(np.float32)
    nmo = np.dstack([nmo_r, nmo_g, nmo_b, ao]).astype(np.float32)

    def save_tif(arr, suffix):
        out_path = os.path.join(OUT_DIR, f"{name}_{suffix}.tif")
        im = bpy.data.images.new(f"{name}_{suffix}", SIZE, SIZE, alpha=True, float_buffer=False)
        im.colorspace_settings.name = "Non-Color"
        im.pixels.foreach_set(arr.ravel())
        im.filepath_raw = out_path
        im.file_format = "TIFF"
        # Save as 8-bit RGBA TIFF
        sc = bpy.context.scene
        sc.render.image_settings.file_format = "TIFF"
        sc.render.image_settings.color_mode = "RGBA"
        sc.render.image_settings.color_depth = "8"
        sc.render.image_settings.tiff_codec = "NONE"
        im.save_render(out_path, scene=sc)
        bpy.data.images.remove(im)
        return out_path

    p_bcr = save_tif(bcr, "BCR")
    p_nmo = save_tif(nmo, "NMO")
    print(f"PACKED {name}: BCR mean={bcr_rgb.mean():.3f} rough={rough.mean():.3f} | NMO AO={ao.mean():.3f} -> {os.path.basename(p_bcr)}, {os.path.basename(p_nmo)}")


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.view_settings.view_transform = "Raw"
    sc.view_settings.look = "None"
    sc.view_settings.exposure = 0.0
    sc.view_settings.gamma = 1.0
    for spec in SOURCES:
        build_pbr(*spec)
    print("PBR_MAPS_DONE")


if __name__ == "__main__":
    main()
