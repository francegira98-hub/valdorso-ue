# Valdorso - Le texture delle Rovine degli Antichi (12/12/2026, Claude, chat 3D). Stesso modo di villaggio_texture.py:
# periodiche, 1024 x 1024, colore T_<Nome>.png e rilievo T_<Nome>_N.png (normal map DirectX).
#   PietraAntica   pietra vecchia e consumata (2 m): macchie, buchi, colature della pioggia, crepe, licheni chiari e gialli
#   PietraMuschio  la stessa pietra coperta di muschio (2 m): per le facce in alto e le parti basse
#   Prato          cotica d'erba bassa, con qualche ciuffo secco e trifoglio (4 m): il tumulo e l'erba in cima ai muri
import os
import numpy as np
from PIL import Image
from villaggio_texture import N, rumore, morbido, sfoca, normale, colore


def _pietra(rng):
    grosso = rumore(rng, 512, esponente=2.3); medio = rumore(rng, 96, esponente=2.0); fine = rumore(rng, 12, esponente=1.5)
    yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
    alt = 0.6 + grosso * 0.16 + medio * 0.08 + fine * 0.04
    # le crepe: creste del rumore, solo a tratti
    crepa = np.zeros((N, N), np.float32)
    for scala, peso in ((300, 1.0), (140, 0.6)):
        r = rumore(rng, scala, esponente=2.4)
        crepa = np.maximum(crepa, np.clip(1 - np.abs(r) / 0.035, 0, 1) ** 2 * np.clip(morbido(rng, 3) + 0.2, 0, 1) * peso)
    # i buchini della pietra consumata
    buchi = np.clip((rumore(rng, 6, esponente=1.2) - 2.3) * 1.5, 0, 1) * np.clip(morbido(rng, 5) + 0.6, 0, 1)
    alt = alt - crepa * 0.4 - buchi * 0.25
    base = np.array([0.385, 0.350, 0.295])          # (17/12) più scura e calda: arenaria/calcare vecchio e sporco
    col = np.ones((N, N, 3), np.float32) * base
    col *= (1 + 0.16 * grosso + 0.07 * medio + 0.07 * fine)[..., None]
    calda = np.clip(morbido(rng, 4), -1, 1)
    col *= (1 + calda[..., None] * np.array([0.05, 0.02, -0.03]))
    # le colature della pioggia: righe scure lungo V (V scende), lente e sfumate
    righe = sfoca(rumore(rng, 64, esponente=1.0) * 0 + np.repeat(rumore(rng, 64, esponente=1.6)[:1], N, 0), 2)
    colata = np.clip(righe * 0.5 - 0.3, 0, 1) * np.clip(morbido(rng, 2) - 0.2, 0, 1) * 0.12
    col *= (1 - colata[..., None])
    col *= (1 - crepa[..., None] * 0.55 - buchi[..., None] * 0.35)
    incavo = np.clip(0.45 - sfoca(alt, 6), 0, 1)
    col *= (1 - incavo[..., None] * 0.5)
    # licheni: macchie tonde chiare (grigio-verdi) e qualcuna gialla-arancio, sulle parti sporgenti
    for celle, soglia, tinta, forza in ((9, 0.9, (0.47, 0.48, 0.40), 0.6), (14, 1.35, (0.56, 0.44, 0.19), 0.65), (28, 1.3, (0.58, 0.56, 0.50), 0.55)):
        m = np.clip((morbido(rng, celle) * 0.8 + fine * 0.2 - soglia) * 3.0, 0, 1) * np.clip(alt * 2 - 0.7, 0, 1)
        col = col * (1 - m[..., None] * forza) + np.array(tinta) * m[..., None] * forza
        alt = alt + m * 0.04
    return col, alt


def pietra_antica(rng):
    col, alt = _pietra(rng)
    return col, alt, 3.0


def pietra_muschio(rng):
    col, alt = _pietra(rng)
    fine = rumore(rng, 4, esponente=1.0); medio = rumore(rng, 40, esponente=1.8)
    copre = np.clip((morbido(rng, 6) * 0.5 + medio * 0.35 + fine * 0.15 + 0.95) * 1.8, 0, 1)            # quasi tutto coperto, a cuscinetti
    cusc = np.clip(0.5 + medio * 0.3 + fine * 0.25, 0, 1)
    verde = np.array([0.20, 0.29, 0.09]) * (1 + 0.25 * medio[..., None]) + np.array([0.08, 0.07, -0.01]) * np.clip(morbido(rng, 9), 0, 1)[..., None]
    verde *= (0.75 + 0.35 * cusc[..., None])
    secco = np.clip(morbido(rng, 7) - 1.0, 0, 1)[..., None]
    verde = verde * (1 - secco * 0.6) + np.array([0.36, 0.33, 0.16]) * secco * 0.6
    col = col * (1 - copre[..., None]) + verde * copre[..., None]
    alt = alt * (1 - copre) + (0.7 + cusc * 0.3) * copre
    return col, alt, 2.5


def prato(rng):
    yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
    # i fili: rumore stirato in direzioni diverse a chiazze
    fili = np.zeros((N, N), np.float32)
    for k in range(3):
        r = rng.standard_normal((N, N)).astype(np.float32)
        a = sfoca(r, 0.8)
        s = np.roll(a, 1, 0) + np.roll(a, 2, 0) + np.roll(a, 3, 0) + np.roll(a, -1, 0) + a      # fili verticali corti
        if k == 1: s = np.roll(a, 1, 1) + np.roll(a, 2, 1) + a + np.roll(a, -1, 1)
        if k == 2: s = np.roll(np.roll(a, 1, 0), 1, 1) + np.roll(np.roll(a, 2, 0), 2, 1) + a
        w = np.clip(morbido(rng, 8) * 0.5 + 0.5, 0, 1)
        fili += s / (s.std() + 1e-9) * w
    fili /= (fili.std() + 1e-9)
    chiazze = morbido(rng, 5); medio = rumore(rng, 48, esponente=1.8)
    alt = 0.5 + fili * 0.12 + medio * 0.08
    verde = np.array([0.19, 0.27, 0.10])
    col = np.ones((N, N, 3), np.float32) * verde
    col *= (1 + 0.16 * fili[..., None] + 0.10 * medio[..., None])
    col = col * 0.8 + col.mean(-1, keepdims=True) * 0.2
    col *= (1 + chiazze[..., None] * np.array([0.10, 0.06, -0.02]))
    secco = np.clip(morbido(rng, 10) * 0.7 + fili * 0.3 - 1.1, 0, 1)
    col = col * (1 - secco[..., None] * 0.7) + np.array([0.52, 0.46, 0.25]) * secco[..., None] * 0.7
    terra = np.clip(morbido(rng, 12) - 1.6, 0, 1) * 0.7
    col = col * (1 - terra[..., None]) + np.array([0.30, 0.24, 0.16]) * terra[..., None]
    alt -= terra * 0.2
    trif = np.clip((morbido(rng, 40) - 1.4) * 2.5, 0, 1) * 0.5
    col = col * (1 - trif[..., None]) + np.array([0.16, 0.30, 0.09]) * trif[..., None]
    fiori = np.clip((rumore(rng, 3, esponente=0.5) - 3.2) * 4, 0, 1) * np.clip(morbido(rng, 6), 0, 1)
    col = col * (1 - fiori[..., None]) + np.array([0.85, 0.82, 0.55]) * fiori[..., None]
    col *= (1 - np.clip(0.45 - sfoca(alt, 3), 0, 1)[..., None] * 0.6)
    return col, alt, 2.0


TUTTE = {"PietraAntica": pietra_antica, "PietraMuschio": pietra_muschio, "Prato": prato}


def scrivi_tutte(cartella, seme=1212):
    os.makedirs(cartella, exist_ok=True)
    for i, (nome, funzione) in enumerate(TUTTE.items()):
        rng = np.random.default_rng(seme + i)
        col, alt, forza = funzione(rng)
        Image.fromarray(colore(col), "RGB").save(os.path.join(cartella, "T_%s.png" % nome))
        alt = (alt - alt.min()) / (alt.max() - alt.min() + 1e-9) * 40.0
        Image.fromarray(normale(alt, forza / 10.0), "RGB").save(os.path.join(cartella, "T_%s_N.png" % nome))
        print("texture", nome)


if __name__ == "__main__":
    import sys
    scrivi_tutte(sys.argv[1] if len(sys.argv) > 1 else "uscita_rovine")
