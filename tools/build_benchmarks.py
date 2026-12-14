#!/usr/bin/env python3
"""
Génère les jeux de données de benchmark B3, B4 (100 000 objets) et B5 (LEO/MEO/GEO)
à partir d'un fichier GP CSV CelesTrak (avec MEAN_MOTION, ECCENTRICITY, INCLINATION,
RA_OF_ASC_NODE, ARG_OF_PERICENTER, MEAN_ANOMALY, OBJECT_ID, NORAD_CAT_ID).
"""

import argparse
import json
import math
from pathlib import Path
import numpy as np
import pandas as pd

MU_EARTH = 398600.4418  # km^3 / s^2
R_EARTH = 6371.0        # km
TWO_PI = 2.0 * math.pi
SEC_PER_DAY = 86400.0


def mean_motion_to_semimajor_axis(mean_motion_rev_day: np.ndarray) -> np.ndarray:
    """Convertit MEAN_MOTION (rev/jour) en demi-grand axe a (km)."""
    n_rad_s = np.asarray(mean_motion_rev_day, dtype=np.float64) * (TWO_PI / SEC_PER_DAY)
    n_rad_s = np.maximum(n_rad_s, 1e-12)
    return np.cbrt(MU_EARTH / (n_rad_s * n_rad_s))


def kepler_to_eci(a: np.ndarray, e: np.ndarray, inc_deg: np.ndarray,
                  raan_deg: np.ndarray, argp_deg: np.ndarray, m0_deg: np.ndarray) -> dict[str, np.ndarray]:
    """Conversion vectorisée éléments képlériens (km, deg) -> position/vitesse ECI (km, km/s)."""
    a = np.asarray(a, dtype=np.float64)
    e = np.clip(np.asarray(e, dtype=np.float64), 0.0, 0.95)
    inc = np.radians(np.asarray(inc_deg, dtype=np.float64))
    raan = np.radians(np.asarray(raan_deg, dtype=np.float64))
    argp = np.radians(np.asarray(argp_deg, dtype=np.float64))
    m = np.radians(np.asarray(m0_deg, dtype=np.float64))

    # Résolution de l'équation de Kepler E - e*sin(E) = M par Newton-Raphson
    E = m.copy()
    for _ in range(10):
        f = E - e * np.sin(E) - m
        fp = 1.0 - e * np.cos(E)
        E = E - f / np.where(np.abs(fp) > 1e-12, fp, 1e-12)

    cos_E = np.cos(E)
    sin_E = np.sin(E)
    sqrt_1_e2 = np.sqrt(np.maximum(1.0 - e * e, 1e-12))

    # Position et vitesse dans le plan orbital
    r_mag = a * (1.0 - e * cos_E)
    x_p = a * (cos_E - e)
    y_p = a * sqrt_1_e2 * sin_E

    v_fac = np.sqrt(MU_EARTH * a) / np.maximum(r_mag, 1.0)
    vx_p = -v_fac * sin_E
    vy_p = v_fac * sqrt_1_e2 * cos_E

    cO, sO = np.cos(raan), np.sin(raan)
    cw, sw = np.cos(argp), np.sin(argp)
    ci, si = np.cos(inc), np.sin(inc)

    # Rotation plan orbital -> ECI
    Px = cO * cw - sO * sw * ci
    Py = -cO * sw - sO * cw * ci
    Pz = sO * si

    Qx = sO * cw + cO * sw * ci
    Qy = -sO * sw + cO * cw * ci
    Qz = -cO * si

    return {
        "x": Px * x_p + Qx * y_p,
        "y": Py * x_p + Qy * y_p,
        "z": Pz * x_p + Qz * y_p,
        "vx": Px * vx_p + Qx * vy_p,
        "vy": Py * vx_p + Qy * vy_p,
        "vz": Pz * vx_p + Qz * vy_p,
    }


def load_objects(path: Path) -> pd.DataFrame:
    """Charge un fichier CSV CelesTrak GP et calcule l'état cartésien initial (km, km/s)."""
    if not path.exists():
        raise FileNotFoundError(f"Fichier introuvable : {path}")

    if path.suffix.lower() == ".json":
        with path.open("r", encoding="utf-8") as f:
            df = pd.DataFrame(json.load(f))
    elif path.suffix.lower() == ".csv":
        df = pd.read_csv(path)
    else:
        raise ValueError(f"Format non supporté ({path.suffix}). Utilise .csv ou .json")

    required_cols = [
        "MEAN_MOTION", "ECCENTRICITY", "INCLINATION",
        "RA_OF_ASC_NODE", "ARG_OF_PERICENTER", "MEAN_ANOMALY"
    ]
    missing = [c for c in required_cols if c not in df.columns]
    if missing:
        raise ValueError(f"Colonnes manquantes dans le fichier : {missing}")

    # Identifiant propre combinant OBJECT_ID et NORAD_CAT_ID si présents
    if "OBJECT_ID" in df.columns and "NORAD_CAT_ID" in df.columns:
        obj_id = (
            df["OBJECT_ID"].astype(str).str.strip()
            + "_"
            + df["NORAD_CAT_ID"].astype(str).str.strip()
        )
    elif "NORAD_CAT_ID" in df.columns:
        obj_id = "NORAD_" + df["NORAD_CAT_ID"].astype(str).str.strip()
    elif "OBJECT_ID" in df.columns:
        obj_id = df["OBJECT_ID"].astype(str).str.strip()
    else:
        obj_id = pd.Series([f"OBJ_{i:06d}" for i in range(len(df))])

    df = df.copy()
    df["object_id"] = obj_id

    # Nettoyage des valeurs numériques
    for col in required_cols:
        df[col] = pd.to_numeric(df[col], errors="coerce")
    df = df.dropna(subset=required_cols).copy()

    # Calcul du demi-grand axe puis conversion en positions/vitesses ECI
    a_km = mean_motion_to_semimajor_axis(df["MEAN_MOTION"].to_numpy())
    state = kepler_to_eci(
        a=a_km,
        e=df["ECCENTRICITY"].to_numpy(),
        inc_deg=df["INCLINATION"].to_numpy(),
        raan_deg=df["RA_OF_ASC_NODE"].to_numpy(),
        argp_deg=df["ARG_OF_PERICENTER"].to_numpy(),
        m0_deg=df["MEAN_ANOMALY"].to_numpy(),
    )

    out = pd.DataFrame({
        "object_id": df["object_id"].to_numpy(),
        "object_name": df["OBJECT_NAME"].astype(str).to_numpy() if "OBJECT_NAME" in df.columns else "",
        "regime": "CELESTRAK_GP",
        "source": "celestrak_gp",
        "a_km": a_km,
        "x": state["x"],
        "y": state["y"],
        "z": state["z"],
        "vx": state["vx"],
        "vy": state["vy"],
        "vz": state["vz"],
    })

    num_cols = ["a_km", "x", "y", "z", "vx", "vy", "vz"]
    mask_finite = np.isfinite(out[num_cols].to_numpy(dtype=np.float64)).all(axis=1)
    out = out[mask_finite].reset_index(drop=True)

    # Déduplication par object_id tout en conservant l'ordre
    out = out.drop_duplicates(subset=["object_id"], keep="first").reset_index(drop=True)

    if len(out) == 0:
        raise ValueError("Aucun objet valide après nettoyage.")

    return out


def sample_synthetic_leo(n: int, rng: np.random.Generator) -> pd.DataFrame:
    """Génère n objets synthétiques réalistes en orbite basse (LEO, ~400-1800 km)."""
    r = rng.uniform(R_EARTH + 400.0, R_EARTH + 1800.0, size=n)
    u = rng.uniform(-1.0, 1.0, size=n)
    theta = rng.uniform(0.0, TWO_PI, size=n)
    sin_phi = np.sqrt(np.maximum(0.0, 1.0 - u * u))

    x = r * sin_phi * np.cos(theta)
    y = r * sin_phi * np.sin(theta)
    z = r * u

    v_mag = np.sqrt(MU_EARTH / r)
    pos = np.column_stack([x, y, z])
    ref = np.tile(np.array([0.0, 0.0, 1.0]), (n, 1))
    near_pole = np.abs(u) > 0.99
    ref[near_pole] = np.array([1.0, 0.0, 0.0])

    tang = np.cross(pos, ref)
    tang = tang / np.maximum(np.linalg.norm(tang, axis=1, keepdims=True), 1e-12)
    vel = tang * v_mag[:, None]

    return pd.DataFrame({
        "object_id": [f"SYN_LEO_{i:06d}" for i in range(n)],
        "object_name": [f"SYN_LEO_{i:06d}" for i in range(n)],
        "regime": "LEO",
        "source": "synthetic_leo",
        "a_km": r,
        "x": x, "y": y, "z": z,
        "vx": vel[:, 0], "vy": vel[:, 1], "vz": vel[:, 2],
    })


def perturb_clones(base_df: pd.DataFrame, target_n: int, rng: np.random.Generator) -> pd.DataFrame:
    """Étend base_df jusqu'à target_n via clones légèrement décalés en rotation/position."""
    current_n = len(base_df)
    if current_n >= target_n:
        return base_df.iloc[:target_n].copy().reset_index(drop=True)

    chunks = [base_df.copy()]
    needed = target_n - current_n
    rep = 1

    while needed > 0:
        take = min(current_n, needed)
        sub = base_df.iloc[:take].copy()

        angle = rng.uniform(-math.radians(5.0), math.radians(5.0), size=take)
        ca, sa = np.cos(angle), np.sin(angle)

        x_old = sub["x"].to_numpy(dtype=np.float64)
        y_old = sub["y"].to_numpy(dtype=np.float64)
        vx_old = sub["vx"].to_numpy(dtype=np.float64)
        vy_old = sub["vy"].to_numpy(dtype=np.float64)

        jitter_pos = rng.normal(0.0, 5.0, size=(take, 3))
        jitter_vel = rng.normal(0.0, 0.01, size=(take, 3))

        sub["x"] = ca * x_old - sa * y_old + jitter_pos[:, 0]
        sub["y"] = sa * x_old + ca * y_old + jitter_pos[:, 1]
        sub["z"] = sub["z"].to_numpy(dtype=np.float64) + jitter_pos[:, 2]

        sub["vx"] = ca * vx_old - sa * vy_old + jitter_vel[:, 0]
        sub["vy"] = sa * vx_old + ca * vy_old + jitter_vel[:, 1]
        sub["vz"] = sub["vz"].to_numpy(dtype=np.float64) + jitter_vel[:, 2]

        sub["source"] = f"perturbed_clone_r{rep}"
        sub["object_id"] = [f"CLONE_R{rep}_{i:06d}" for i in range(take)]

        chunks.append(sub)
        needed -= take
        rep += 1

    return pd.concat(chunks, ignore_index=True).iloc[:target_n].reset_index(drop=True)

def build_b1(base_df: pd.DataFrame, target_n: int, rng: np.random.Generator) -> pd.DataFrame:
    """B1 : sous-ensemble de vérification (1 000 objets par défaut)."""
    n = target_n if target_n is not None else 1000
    df = base_df.copy().iloc[:n]
    df["regime"] = "VERIFICATION_SUBSET"
    return df.reset_index(drop=True)

def build_b2(base_df: pd.DataFrame, target_n: int | None, rng: np.random.Generator) -> pd.DataFrame:
    """B2 : objets dont OBJECT_NAME commence par STARLINK."""
    mask = base_df["object_name"].astype(str).str.startswith("STARLINK", na=False)
    df = base_df.loc[mask].copy()
    if target_n is not None and len(df) > target_n:
        df = df.iloc[:target_n].copy()
    df["regime"] = "STARLINK_LEO"
    return df.reset_index(drop=True)
    
def build_b3(base_df: pd.DataFrame, target_n: int, rng: np.random.Generator) -> pd.DataFrame:
    """B3 : pool CelesTrak complété jusqu'à target_n (ex. 30 000 ou 45 000)."""
    df = base_df.copy()
    if len(df) < target_n:
        syn = sample_synthetic_leo(target_n - len(df), rng)
        df = pd.concat([df, syn], ignore_index=True)
    elif len(df) > target_n:
        df = df.iloc[:target_n].copy()
    return df.reset_index(drop=True)


def build_b4(base_df: pd.DataFrame, target_n: int, rng: np.random.Generator) -> pd.DataFrame:
    """B4 : stress test à target_n (100 000 par défaut)."""
    return perturb_clones(base_df, target_n, rng)


def build_b5(
    base_df: pd.DataFrame,
    target_n: int,
    rng: np.random.Generator,
    leo_share: float = 0.60,
    meo_share: float = 0.25,
) -> pd.DataFrame:
    """B5 : distribution hétérogène LEO (~6 770-8 200 km), MEO (~20 000-26 600 km), GEO (~42 164 km)."""
    n_leo = int(target_n * leo_share)
    n_meo = int(target_n * meo_share)
    n_geo = target_n - n_leo - n_meo

    if len(base_df) >= n_leo:
        leo_df = base_df.iloc[:n_leo].copy()
    else:
        leo_df = perturb_clones(base_df, n_leo, rng)
    leo_df["regime"] = "LEO"

    def make_shell(n_pts: int, r_min: float, r_max: float, inc_max_deg: float, label: str, prefix: str) -> pd.DataFrame:
        if n_pts <= 0:
            return pd.DataFrame(columns=["object_id", "object_name", "regime", "source", "a_km", "x", "y", "z", "vx", "vy", "vz"])
        radii = rng.uniform(r_min, r_max, size=n_pts)
        max_sin = math.sin(math.radians(inc_max_deg))
        z_unit = rng.uniform(-max_sin, max_sin, size=n_pts)
        r_xy = np.sqrt(np.maximum(0.0, 1.0 - z_unit * z_unit))
        lon = rng.uniform(0.0, TWO_PI, size=n_pts)

        x = radii * r_xy * np.cos(lon)
        y = radii * r_xy * np.sin(lon)
        z = radii * z_unit

        v_mag = np.sqrt(MU_EARTH / radii)
        vx = -v_mag * np.sin(lon)
        vy = v_mag * np.cos(lon)
        vz = rng.normal(0.0, 0.05 * v_mag, size=n_pts) if inc_max_deg > 5.0 else np.zeros(n_pts)

        return pd.DataFrame({
            "object_id": [f"{prefix}_{i:06d}" for i in range(n_pts)],
            "object_name": [f"{prefix}_{i:06d}" for i in range(n_pts)],
            "regime": label,
            "source": f"synthetic_{label.lower()}",
            "a_km": radii,
            "x": x, "y": y, "z": z,
            "vx": vx, "vy": vy, "vz": vz,
        })

    meo_df = make_shell(n_meo, 20000.0, 26600.0, inc_max_deg=56.0, label="MEO", prefix="B5_MEO")
    geo_df = make_shell(n_geo, 42150.0, 42180.0, inc_max_deg=2.0, label="GEO", prefix="B5_GEO")

    out = pd.concat([leo_df, meo_df, geo_df], ignore_index=True)
    return out.sample(frac=1.0, random_state=int(rng.integers(0, 2**31 - 1))).reset_index(drop=True)


def save_dataset(df: pd.DataFrame, out_dir: Path, name: str, export_bin: bool = False) -> None:
    """Sauvegarde un benchmark en CSV propre (et optionnellement en binaire float32 SoA)."""
    out_dir.mkdir(parents=True, exist_ok=True)
    cols = ["object_id", "object_name", "regime", "source", "a_km", "x", "y", "z", "vx", "vy", "vz"]
    csv_path = out_dir / f"{name}.csv"
    df[cols].to_csv(csv_path, index=False, float_format="%.6f")

    if export_bin:
        bin_path = out_dir / f"{name}.bin"
        n = np.uint32(len(df))
        coords = df[["x", "y", "z", "vx", "vy", "vz"]].to_numpy(dtype=np.float32)
        with bin_path.open("wb") as f:
            f.write(n.tobytes())
            f.write(coords.tobytes())

    print(f"[OK] {name}: {len(df)} objets -> {csv_path}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Génère B1, B2, B3, B4 et B5 depuis un CSV CelesTrak GP.")
    parser.add_argument("--input", required=True, type=Path, help="Fichier CSV CelesTrak GP d'entrée")
    parser.add_argument("--out-dir", default=Path("data/benchmarks"), type=Path, help="Dossier de sortie")
    parser.add_argument("--b1-count", default=1000, type=int, help="Nombre d'objets pour B1")
    parser.add_argument("--b2-count", default=11000, type=int, help="Nombre d'objets pour B2")
    parser.add_argument("--b3-count", default=30000, type=int, help="Nombre d'objets pour B3")
    parser.add_argument("--b4-count", default=100000, type=int, help="Nombre d'objets pour B4")
    parser.add_argument("--b5-count", default=20000, type=int, help="Nombre d'objets pour B5")
    parser.add_argument("--seed", default=42, type=int, help="Graine aléatoire")
    parser.add_argument("--bin", action="store_true", help="Exporte aussi les fichiers .bin")
    args = parser.parse_args()

    rng = np.random.default_rng(args.seed)
    base_df = load_objects(args.input)
    print(f"[INFO] {len(base_df)} objets uniques chargés depuis {args.input}")

    b1_df = build_b1(base_df, args.b1_count, rng)
    b2_df = build_b2(base_df, args.b2_count, rng)
    b3_df = build_b3(base_df, args.b3_count, rng)
    b4_df = build_b4(b3_df, args.b4_count, rng)
    b5_df = build_b5(base_df, args.b5_count, rng)

    save_dataset(b1_df, args.out_dir, "B1", export_bin=args.bin)
    save_dataset(b2_df, args.out_dir, "B2", export_bin=args.bin)
    save_dataset(b3_df, args.out_dir, "B3", export_bin=args.bin)
    save_dataset(b4_df, args.out_dir, "B4", export_bin=args.bin)
    save_dataset(b5_df, args.out_dir, "B5", export_bin=args.bin)


if __name__ == "__main__":
    main()