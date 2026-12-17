# Valdorso - Le Rovine degli Antichi nel bosco grande. Prima versione di Claude il 06/11/2026 (v0.1.3); RIFATTE PIÙ
# ANTICHE il 12/12/2026 (Claude, chat 3D) su richiesta della chat MMO: «sembrano un set di Lego».
# Dal Design: "le rovine degli Antichi con le rune", "una cripta degli Antichi sotto le rovine: ingresso tra le rovine
# sigillato dalle rune che di notte si accendono", "iscrizioni sulle rovine e la prima parte della leggenda dell'Orso".
# Nella lore sono la città bassa di Calendra (la collina dell'Orso).
#
# Cosa c'è (metri intorno al luogo "Rovine degli Antichi", x est, y sud), mille anni dopo:
#   - la cinta spezzata (36 x 26 m): blocchi grossi di misure diverse, smussati e rotti, un po' storti, a corsi che non
#     tornano, con buchi e tratti crollati, i blocchi caduti ai piedi e l'erba in cima;
#   - la colonnata: otto colonne a rocchi con le basi, tre intere con il capitello, le altre spezzate ad altezze diverse;
#     rocchi, un capitello e l'architrave caduti nell'erba; tre gradini sepolti davanti;
#   - il cerchio: la pietra piatta consumata, con l'orlo rotto (il pezzo è lì accanto) e l'erba nelle crepe; intorno
#     cinque menhir grezzi e un po' inclinati, con la parola dell'elemento sulla faccia verso il centro;
#   - il tumulo della cripta: una collinetta d'erba bassa e irregolare con qualche lastra che affiora; ne esce solo
#     l'ingresso di pietra (due stipiti grossi, l'architrave con Ur, la lastra con le tre parole) tra due muretti,
#     e i gradini consumati che scendono dalla soglia al prato;
#   - un'ara rovesciata, i pezzi di una statua, due pietre con le rune consumate (non si accendono).
# Materiali: PietraAntica, PietraMuschio (le facce in alto e le parti basse), Prato (texture nuove: rovine_texture.py),
# Runa (le rune vere, nel pezzo SM_Rovine_Rune: di notte le accende il C++).
# FERMI (c'è il gioco sopra): nomi dei pezzi, origine, centro del cerchio, la lastra e l'architrave (posto, giro, quote),
# le rune (stesse parole negli stessi posti; quelle dei menhir seguono la pietra inclinata), le luci, le iscrizioni.
# Il generatore del villaggio passa un rng solo per tutti: qui si consumano gli STESSI numeri di prima (la vecchia
# funzione gira a vuoto), così grotta, frana e belvedere che vengono dopo restano identici. Le rovine nuove hanno il
# loro seme.

import math

import numpy as np
from scipy.spatial import ConvexHull

import alfabeto_rune as ar
from villaggio_mesh import Mesh, TILE

S = "Rovine"
SEME = 1212

PAROLE_PIETRE = ["Aeth-Ka-Vel", "Nir-Ren-Ka", "Dorn-Ka-Ren", "Sil-Ka-Ren", "Lume-Ren-Ka"]
PAROLE_LASTRA = ["Lume-Tor", "Dorn-Tor", "Sil-Tor"]  # dall'alto in basso

TILE.update({"PietraAntica": 200.0, "PietraMuschio": 200.0, "Prato": 300.0})
PA, PM, PR = "PietraAntica", "PietraMuschio", "Prato"


# ================================================================================================ i mattoni nuovi
class Pietre:
    """Solidi convessi (inviluppo di punti) messi nella Mesh con facce piatte e UV planari nel mondo.
    Il muschio: le facce che guardano in alto e la fascia bassa (sotto 'zm', se data: il solido si taglia lì)."""

    def __init__(self, m, z_terra):
        self.m = m
        self.zt = z_terra            # funzione (x, y) cm -> quota del terreno (cm, rispetto all'origine)
        self.tri = 0

    def _facce(self, P, mat_fn):
        try:
            h = ConvexHull(P)
        except Exception:  # noqa: BLE001
            return
        cen = P.mean(0)
        for s, eq in zip(h.simplices, h.equations):
            n = eq[:3]
            a, b, c = P[s]
            if np.dot(np.cross(b - a, c - a), n) < 0:
                b, c = c, b
            mat = mat_fn(n, (a + b + c) / 3)
            if mat is None:
                continue
            t = TILE[mat]
            u = np.cross([0.0, 0.0, 1.0], n)
            if np.linalg.norm(u) < 0.3:
                u = np.array([1.0, 0.0, 0.0])
            u = u / np.linalg.norm(u)
            w = np.cross(n, u)
            if w[2] > 0:
                w = -w
            uv = [[np.dot(q, u) / t, np.dot(q, w) / t] for q in (a, b, c)]
            self.m.triangoli(mat, [a, b, c], [n] * 3, uv, [[0, 1, 2]])
            self.tri += 1

    def solido(self, P, mat=PA, muschio_su=0.6, zm=None):
        """P: punti (cm). Le facce con la normale più in alto di 'muschio_su' vanno in muschio; se zm, sotto zm il
        solido è tagliato e la parte bassa è tutta muschio (le due facce del taglio non si scrivono)."""
        P = np.asarray(P, np.float64)
        def scelta(n, c, basso=False):
            if basso:
                return PM
            return PM if n[2] > muschio_su else mat
        if zm is None or P[:, 2].min() >= zm - 1 or P[:, 2].max() <= zm + 1:
            self._facce(P, lambda n, c: scelta(n, c, zm is not None and P[:, 2].max() <= zm + 1))
            return
        sotto, sopra = _taglia(P, zm)
        taglio = lambda n: abs(abs(n[2]) - 1) < 1e-6
        self._facce(sotto, lambda n, c: None if (taglio(n) and abs(c[2] - zm) < 0.5) else PM)
        self._facce(sopra, lambda n, c: None if (taglio(n) and abs(c[2] - zm) < 0.5) else scelta(n, c))

    def masso(self, c, ax, ay, az, rng, smusso=0.18, rotto=0.0, bombato=0.04, faccia=None, mat=PA, muschio=True, muschio_su=0.6):
        """Un blocco: centro c, semiassi ax, ay, az (vettori, cm). Gli spigoli smussati a caso (smusso = frazione del
        semiasse), un angolo o due rotti (rotto = probabilità per angolo, il pezzo che manca è grande), le facce un poco
        bombate. faccia = (asse, segno): quella faccia resta piana e intera (ci vanno le rune)."""
        c = np.asarray(c, np.float64); A = [np.asarray(v, np.float64) for v in (ax, ay, az)]
        L = [np.linalg.norm(v) for v in A]
        U = [v / l for v, l in zip(A, L)]
        pts = []
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    s = (sx, sy, sz)
                    k = [rng.uniform(0.4, 1.0) * smusso * l for l in L]
                    if rng.random() < rotto:
                        k = [rng.uniform(0.25, 0.6) * l for l in L]
                    for i in range(3):
                        q = [s[j] * L[j] for j in range(3)]
                        q[i] -= s[i] * k[i]
                        if faccia is not None:
                            fi, fs = faccia
                            if s[fi] == fs and i != fi:
                                q[i] = s[i] * (L[i] - min(k[i], 0.06 * L[i]))
                                q[fi] = fs * L[fi]
                        pts.append(q)
        for i in range(3):                       # le facce bombate: un punto in mezzo a ogni faccia, un poco fuori
            for s in (-1, 1):
                if faccia is not None and faccia == (i, s):
                    continue
                q = [rng.uniform(-0.3, 0.3) * L[j] for j in range(3)]
                q[i] = s * L[i] * (1 + rng.uniform(0, bombato) * 2) if L[i] > 0 else 0
                q[i] = s * (L[i] + rng.uniform(0, bombato) * min(L))
                pts.append(q)
        fis = faccia[0] if faccia is not None else -1
        for q in pts:                                # spigoli non dritti: ogni punto un poco fuori posto
            for j in range(3):
                if j != fis or abs(abs(q[j]) - L[j]) > 1e-6:
                    q[j] += rng.uniform(-1, 1) * 0.07 * L[j]
        P = np.array([c + q[0] * U[0] + q[1] * U[1] + q[2] * U[2] for q in pts])
        zm = None
        if muschio:
            zg = self.zt(c[0], c[1])
            zm = zg + rng.uniform(12, 22)
        self.solido(P, mat, muschio_su=muschio_su, zm=zm)
        return P

    def anello(self, c, r0, r1, z0, z1, n=16, rng=None, scabro=0.0, asse=None, mat=PA, zm=None, muschio_su=0.6):
        """Un tronco di cono (rocchio, base, capitello): raggi r0 in basso e r1 in alto; scabro = cm di irregolarità."""
        c = np.asarray(c, np.float64)
        e3 = np.array([0.0, 0.0, 1.0]) if asse is None else np.asarray(asse, np.float64) / np.linalg.norm(asse)
        e1 = np.cross(e3, [0.0, 0.0, 1.0]) if abs(e3[2]) < 0.9 else np.array([1.0, 0.0, 0.0])
        e1 = e1 / np.linalg.norm(e1); e2 = np.cross(e3, e1)
        P = []
        for (r, z) in ((r0, z0), (r1, z1)):
            for k in range(n):
                a = 2 * math.pi * (k + 0.5) / n
                rr = r - (rng.uniform(0, scabro) if (rng is not None and scabro) else 0)
                P.append(c + e1 * math.cos(a) * rr + e2 * math.sin(a) * rr + e3 * z)
        self.solido(np.array(P), mat, muschio_su=muschio_su, zm=zm)
        return np.array(P)


def _taglia(P, z0):
    """Taglia un solido convesso (i suoi punti) con il piano z = z0: punti della parte sotto e della parte sopra."""
    h = ConvexHull(P)
    V = P[h.vertices]
    tagli = []
    for s in h.simplices:
        for i in range(3):
            a, b = P[s[i]], P[s[(i + 1) % 3]]
            if (a[2] - z0) * (b[2] - z0) < 0:
                t = (z0 - a[2]) / (b[2] - a[2])
                tagli.append(a + (b - a) * t)
    T = np.array(tagli) if tagli else np.zeros((0, 3))
    sotto = np.vstack([V[V[:, 2] <= z0], T]); sopra = np.vstack([V[V[:, 2] >= z0], T])
    return sotto, sopra


def _ruota(v, asse, ang):
    """Rodrigues."""
    v = np.asarray(v, np.float64); k = np.asarray(asse, np.float64); k = k / np.linalg.norm(k)
    return v * math.cos(ang) + np.cross(k, v) * math.sin(ang) + k * np.dot(k, v) * (1 - math.cos(ang))


def _assi(rng, gradi, storto=4.0, inclina=3.0):
    """Tre versori (lungo, largo, su) con una rotazione attorno a Z e due piccole inclinazioni (gradi)."""
    g = math.radians(gradi + rng.uniform(-storto, storto))
    u = np.array([math.cos(g), math.sin(g), 0.0]); v = np.array([-math.sin(g), math.cos(g), 0.0]); w = np.array([0.0, 0.0, 1.0])
    a1, a2 = math.radians(rng.uniform(-inclina, inclina)), math.radians(rng.uniform(-inclina, inclina))
    u, w = _ruota(u, v, a1), _ruota(w, v, a1)
    v, w = _ruota(v, u, a2), _ruota(w, u, a2)
    return u, v, w


# ================================================================================================ le rovine
def rovine(pr, rng):
    t = pr.t
    cx, cy, _ = t.luogo("Rovine degli Antichi")
    q0 = t.quota(cx, cy)
    # 1) i numeri di prima, a vuoto: il resto del generatore deve ricevere lo stesso rng di prima
    _consuma_come_prima(pr, rng)
    r = np.random.default_rng(SEME)

    def R(x, y):
        return cx + x * 100.0, cy + y * 100.0

    def z(x, y):
        """La quota del terreno in quel punto (metri locali), rispetto al centro (cm)."""
        return t.quota(*R(x, y)) - q0

    def zc(X, Y):
        """La stessa, con X, Y in cm locali."""
        return t.quota(cx + X, cy + Y) - q0

    m = Mesh("SM_Rovine_Antichi")
    rune = Mesh("SM_Rovine_Rune")
    st = Pietre(m, zc)

    # i passaggi da tenere liberi (cm locali): dall'entrata a sud al cerchio, dal cerchio al tumulo e alla colonnata
    cc = np.array([0.0, 4.5])
    tc = np.array([11.0, -2.0])
    g = math.atan2(cc[1] - tc[1], cc[0] - tc[0])
    av = np.array([math.cos(g), math.sin(g), 0.0])
    la = np.array([-av[1], av[0], 0.0])
    fronte = np.array([tc[0] * 100, tc[1] * 100, z(*tc)]) + av * 430
    passaggi = [((0, 1450), (0, 450)), ((0, 450), tuple(fronte[:2] + av[:2] * 300)), ((0, 450), (0, -500))]

    def libero(p, marg=160.0):
        for a, b in passaggi:
            a, b = np.array(a, float), np.array(b, float); d = b - a
            tt = np.clip(np.dot(p - a, d) / np.dot(d, d), 0, 1)
            if np.linalg.norm(p - (a + d * tt)) < marg:
                return False
        if np.linalg.norm(p - cc * 100) < 820:         # il cerchio: dentro si cammina
            return False
        return True

    caduti = []

    # ---- 2) la cinta spezzata ------------------------------------------------------------------------------------
    W, D = 36.0, 26.0
    lati = [((-W / 2, -D / 2), (W / 2, -D / 2)), ((W / 2, -D / 2), (W / 2, D / 2)),
            ((W / 2, D / 2), (-W / 2, D / 2)), ((-W / 2, D / 2), (-W / 2, -D / 2))]
    for k, (a, b) in enumerate(lati):
        a, b = np.array(a) * 100, np.array(b) * 100
        Lt = float(np.linalg.norm(b - a)); u2 = (b - a) / Lt; n2 = np.array([-u2[1], u2[0]])
        gradi = math.degrees(math.atan2(u2[1], u2[0]))
        fase = r.uniform(0, 6.28); fase2 = r.uniform(0, 6.28)
        alto = lambda s: max(0.0, 40 + 300 * (0.5 + 0.5 * math.sin(fase + s / 420.0)) ** 1.5 * (0.55 + 0.45 * math.sin(fase2 + s / 150.0)))
        crolli = [r.uniform(0, Lt) for _ in range(2 + int(Lt / 1500))]
        def h_muro(s):
            hh = alto(s)
            for c0 in crolli:
                if abs(s - c0) < 160: hh = min(hh, 25 + abs(s - c0) * 0.3)          # crollato: solo il primo corso
            if k == 2 and abs((a + u2 * s)[0]) < 330: hh = 0                        # l'entrata a sud
            return hh
        spess = 95.0
        corso_z = 0.0
        # i corsi: altezze diverse, giunti sfalsati
        corsi = []
        zz_ = -25.0
        while zz_ < 330:
            hc = r.uniform(38, 72); corsi.append((zz_, hc)); zz_ += hc + 1.5
        for ci, (z0c, hc) in enumerate(corsi):
            s = r.uniform(-40, 0) + (ci % 2) * 35
            while s < Lt:
                lb = r.uniform(60, 165)
                s1 = min(Lt, s + lb)
                sm = (s + s1) / 2
                hm = h_muro(sm)
                if s1 - s > 30 and hm > 0 and z0c + hc * 0.4 < hm and r.random() > (0.06 if ci < 2 else 0.13):
                    p = a + u2 * sm + n2 * (r.uniform(-9, 9) + 6 * math.sin(sm / 230.0 + fase2))
                    zg = zc(*p)
                    alza = 0.0 if ci > 0 else -r.uniform(10, 25)                     # il primo corso affonda
                    cima = z0c + hc > hm and ci > 0
                    U, Vv, Wv = _assi(r, gradi, storto=4.0 + 5 * cima, inclina=2.0 + 5 * cima)
                    c3 = np.array([p[0], p[1], zg + z0c + hc / 2 + alza])
                    if cima:
                        c3 += np.append(n2 * r.uniform(-12, 12), 0)
                    sp = spess / 2 * r.uniform(0.85, 1.05)
                    st.masso(c3, U * (s1 - s) / 2 * 0.98, Vv * sp, Wv * hc / 2, r, smusso=0.2, rotto=0.25 if cima else 0.08)
                    if cima and r.random() < 0.45:                                   # l'erba in cima
                        cz = c3[2] + hc / 2 - 2
                        ciuffo = []
                        for j in range(9):
                            aa = 2 * math.pi * j / 9
                            rr = r.uniform(0.55, 0.85)
                            ciuffo.append(c3[:2] + U[:2] * math.cos(aa) * (s1 - s) / 2 * rr + Vv[:2] * math.sin(aa) * sp * rr)
                        P = [[q[0], q[1], cz] for q in ciuffo] + [[q[0] * 0.7 + c3[0] * 0.3, q[1] * 0.7 + c3[1] * 0.3, cz + r.uniform(6, 13)] for q in ciuffo]
                        st.solido(P, PR, muschio_su=2.0)
                elif z0c < 10 and hm < 60 and r.random() < 0.5:
                    caduti.append(a + u2 * sm + n2 * r.choice([-1, 1]) * r.uniform(90, 260))
                s = s1 + r.uniform(1, 4)
        # i blocchi caduti dai tratti alti
        for _ in range(int(Lt / 400)):
            s = r.uniform(0, Lt)
            if h_muro(s) > 120:
                caduti.append(a + u2 * s + n2 * r.choice([-1, 1]) * r.uniform(90, 240))
    for p in caduti:
        p = np.asarray(p, float)
        if not libero(p, 140):
            continue
        zg = zc(*p)
        U, Vv, Wv = _assi(r, r.uniform(0, 180), storto=0, inclina=r.choice([4, 12, 25]))
        lb, sp, hc = r.uniform(45, 75), r.uniform(28, 45), r.uniform(20, 32)
        st.masso([p[0], p[1], zg + hc - r.uniform(8, 20)], U * lb, Vv * sp, Wv * hc, r, smusso=0.25, rotto=0.3)
    pr.disegni.append((S, "linea", [R(*a) for a, _ in lati] + [R(*lati[0][0])], "Cinta delle rovine"))

    # ---- 3) la colonnata ----------------------------------------------------------------------------------------
    def colonna(x, y, alto, intera):
        X, Y = x * 100, y * 100; zg = zc(X, Y); zm = zg + 18
        sx = r.uniform(-1.5, 1.5)
        U, Vv, Wv = _assi(r, 0, storto=3, inclina=1.2)
        st.masso([X, Y, zg - 12], U * 58, Vv * 58, Wv * 30, r, smusso=0.12, rotto=0.2)                 # il plinto, affondato
        zb = zg + 18
        st.anello([X, Y, 0], 45, 44, zb, zb + 10, n=16, rng=r, scabro=2.0, zm=zm)                     # la base: toro e listello
        st.anello([X, Y, 0], 40, 37, zb + 10, zb + 20, n=16, rng=r, scabro=1.5)
        z0 = zb + 20; rr = 33.0; off = np.zeros(2)
        while z0 < zb + 20 + alto - 1:
            hr = min(r.uniform(85, 110), zb + 20 + alto - z0)
            r1 = rr - hr * 0.012
            ultimo = z0 + hr >= zb + 20 + alto - 1
            c = np.array([X + off[0], Y + off[1], 0.0])
            if ultimo and not intera:
                # il rocchio spezzato: tagliato da un piano storto, con una scheggia sopra
                P = st.anello(c, rr - 1, r1 - 1, z0, z0 + hr, n=16, rng=r, scabro=2.5) if False else None
                nrm = np.array([r.uniform(-0.45, 0.45), r.uniform(-0.45, 0.45), 1.0]); nrm /= np.linalg.norm(nrm)
                pts = []
                for kk in range(16):
                    aa = 2 * math.pi * (kk + 0.5) / 16
                    for (rad, zz0) in ((rr - 1, z0), (r1 - 1 - r.uniform(0, 4), z0 + hr)):
                        q = np.array([c[0] + math.cos(aa) * rad, c[1] + math.sin(aa) * rad, zz0])
                        pts.append(q)
                pts = np.array(pts)
                cima = z0 + hr
                d = (pts - np.array([c[0], c[1], cima - 15])) @ nrm
                pts[d > 0] -= np.outer(d[d > 0], nrm)
                st.solido(pts)
                # la scheggia
                q = pts[pts[:, 2].argmax()]
                st.masso(q - nrm * 9 + [0, 0, 0], np.array([1, 0, 0]) * r.uniform(8, 14), np.array([0, 1, 0]) * r.uniform(6, 10),
                         nrm * r.uniform(5, 9), r, smusso=0.3, rotto=0.5, muschio=False)
            else:
                st.anello(c, rr - 0.6, r1 - 0.6, z0 + 0.6, z0 + hr - 0.6, n=16, rng=r, scabro=1.2)
            z0 += hr; rr = r1; off += r.uniform(-1.5, 1.5, 2)
        if intera:
            zt = z0
            st.anello([X + off[0], Y + off[1], 0], rr, rr + 2, zt, zt + 6, n=16, rng=r, scabro=1.0)       # il collarino
            st.anello([X + off[0], Y + off[1], 0], rr + 2, 47, zt + 6, zt + 24, n=16, rng=r, scabro=2.5)   # l'echino
            U, Vv, Wv = _assi(r, 0, storto=2, inclina=1.0)
            st.masso([X + off[0], Y + off[1], zt + 33], U * 52, Vv * 52, Wv * 9, r, smusso=0.1, rotto=0.35)  # l'abaco
            return zt + 42
        return z0

    for i in range(8):
        x = -10.5 + i * 3.0 + r.uniform(-0.05, 0.05)
        intera = i in (1, 2, 5)
        alto = 500.0 if intera else [r.uniform(60, 120), r.uniform(150, 250), r.uniform(260, 340)][i % 3]
        colonna(x, -7.5, alto, intera)
    # i rocchi caduti, un capitello e l'architrave caduto tra le colonne intere 1 e 2
    for (x, y, gg, n_r) in ((-6.0, -4.6, 25, 2), (7.6, -5.2, -15, 1), (9.8, -4.3, 70, 1), (-1.6, -9.6, 100, 1)):
        d = np.array([math.cos(math.radians(gg)), math.sin(math.radians(gg)), 0.0])
        base = np.array([x * 100, y * 100, 0.0])
        for j in range(n_r):
            p = base + d * j * 105 + np.append(r.uniform(-15, 15, 2), 0)
            zg = zc(*p[:2])
            asse = d + np.array([0, 0, r.uniform(-0.05, 0.05)])
            st.anello([p[0], p[1], zg + 26], 32, 31, -48, 48, n=16, rng=r, scabro=2.5, asse=asse, zm=zg + 14)
    p = np.array([270.0, -880.0]); zg = zc(*p)                                                       # un capitello caduto
    U, Vv, Wv = _assi(r, 30, storto=5, inclina=18)
    st.masso([p[0], p[1], zg + 12], U * 50, Vv * 50, Wv * 10, r, smusso=0.12, rotto=0.4)
    st.anello([p[0] + 10, p[1] - 5, 0], 46, 34, zg + 18, zg + 38, n=14, rng=r, scabro=3.0, asse=Wv)
    p = np.array([-600.0, -610.0]); zg = zc(*p)
    U, Vv, Wv = _assi(r, 0, storto=6, inclina=5)
    st.masso([p[0], p[1], zg + 18], U * 170, Vv * 40, Wv * 28, r, smusso=0.15, rotto=0.5)              # l'architrave caduto
    # i gradini sepolti davanti alla colonnata (stilobate): tre, larghi, rotti, l'erba sopra in più punti
    for j in range(3):
        y = -5.9 - j * 0.42
        for xx in np.arange(-11.2, 11.3, 1.6):
            if r.random() < 0.22: continue
            p = np.array([xx * 100 + r.uniform(-10, 10), y * 100]); zg = zc(*p)
            U, Vv, Wv = _assi(r, 0, storto=2, inclina=1.5)
            top = zg + 2 + j * 12 + r.uniform(-3, 3)
            st.masso([p[0], p[1], top - 18], U * 78, Vv * 24, Wv * 18, r, smusso=0.35, rotto=0.15)

    # ---- 4) il cerchio --------------------------------------------------------------------------------------------
    raggio = 6.0
    zz = z(*cc)
    C0 = np.array([cc[0] * 100, cc[1] * 100])
    # la pietra piatta: cima a +35 (le rune a +35,5, come prima), orlo smussato e consumato, rotta da una parte
    ar0 = math.radians(r.uniform(0, 360))
    for k in range(5):                                          # la rottura va tra due punte della stella
        a = -math.pi / 2 + 2 * math.pi * (k + 0.5) / 5
        if abs(math.atan2(math.sin(a - ar0), math.cos(a - ar0))) < math.pi / 5: ar0 = a; break
    corda = np.array([math.cos(ar0), math.sin(ar0)])
    def disco(Rr, ztop, zbot, smus, n=28):
        P = []
        for kk in range(n):
            a = 2 * math.pi * kk / n
            rr = Rr * (1 + r.uniform(-0.025, 0.025))
            q = C0 + np.array([math.cos(a), math.sin(a)]) * rr
            P += [[*(C0 + (q - C0) * (1 - smus / Rr)), ztop], [*q, ztop - smus], [*q, zbot]]
        return np.array(P)
    P = disco(185, zz + 35, zz - 35, 7)
    dd = (P[:, :2] - C0) @ corda
    P = P[dd < 160]
    P = np.vstack([P] + [[[*(C0 + corda * 160 + np.array([-corda[1], corda[0]]) * w), zz + 35 - r.uniform(0, 10)],
                          [*(C0 + corda * 160 + np.array([-corda[1], corda[0]]) * w), zz - 35]] for w in np.linspace(-85, 85, 5)])
    st.solido(P, muschio_su=2.0, zm=zz - 0 + 4)
    # il pezzo rotto, caduto accanto e mezzo affondato
    p = C0 + corda * 222; zg = zc(*p)
    U, Vv, Wv = _assi(r, math.degrees(ar0) + 90, storto=6, inclina=14)
    st.masso([p[0], p[1], zg + 4], U * 75, Vv * 20, Wv * 24, r, smusso=0.3, rotto=0.4)
    # le crepe con l'erba, tra le punte, dall'orlo verso dentro (fuori dal giro delle rune)
    for k in range(5):
        if r.random() < 0.3: continue
        a = -math.pi / 2 + 2 * math.pi * (k + 0.5) / 5 + r.uniform(-0.12, 0.12)
        if abs(math.atan2(math.sin(a - ar0), math.cos(a - ar0))) < 0.3: continue
        pts = [C0 + np.array([math.cos(a), math.sin(a)]) * rr for rr in (180, 160, 145)]
        pts = [q + np.array([-math.sin(a), math.cos(a)]) * r.uniform(-6, 6) for q in pts]
        for q0_, q1_ in zip(pts, pts[1:]):
            d = q1_ - q0_; nn = np.array([-d[1], d[0]]) / np.linalg.norm(d) * 2.5
            st.solido([[*(q0_ + nn), zz + 34.5], [*(q0_ - nn), zz + 34.5], [*(q1_ + nn), zz + 34.5], [*(q1_ - nn), zz + 34.5],
                       [*q0_, zz + 37.5], [*q1_, zz + 37.5]], PR, muschio_su=2.0)
    # i cinque menhir: grezzi, alti, un po' inclinati; la parola dell'elemento sulla faccia verso il centro (piana lì)
    for k in range(5):
        a = -math.pi / 2 + 2 * math.pi * k / 5
        p = cc + np.array([math.cos(a), math.sin(a)]) * raggio
        zg = z(*p)
        verso = -np.array([math.cos(a), math.sin(a), 0.0])
        lato = np.array([-verso[1], verso[0], 0.0])
        alto = r.uniform(280, 330)
        incl = math.radians(r.uniform(4, 9)); dirz = r.uniform(0, 2 * math.pi)
        asse_i = lato * math.cos(dirz) + verso * math.sin(dirz)
        su = _ruota(np.array([0.0, 0.0, 1.0]), np.cross([0, 0, 1.0], asse_i), incl)
        vr = _ruota(verso, np.cross([0, 0, 1.0], asse_i), incl); lt = np.cross(su, vr)
        base = np.array([p[0] * 100, p[1] * 100, zg - 35])
        hb = alto * 0.68                     # il centro della fascia di rune (da sotto), come prima
        pts = []
        for j, f in enumerate(np.linspace(0, 1, 7)):
            h = f * alto
            larg = 48 * (1 - 0.35 * f ** 1.6) * r.uniform(0.9, 1.08)
            spes = 30 * (1 - 0.3 * f ** 1.5) * r.uniform(0.9, 1.08)
            if j == 6:
                larg *= 0.6; spes *= 0.7
            for (fl, fv) in ((1, 0.6), (0.65, 1), (-0.65, 1), (-1, 0.6), (-1, -0.5), (-0.6, -1), (0.6, -1), (1, -0.5)):
                vv = fv * spes * r.uniform(0.85, 1.0)
                if fv > 0 and abs(h - hb) < 62:
                    vv = 28.0 if abs(fl) < 0.7 else min(vv, 26.0)
                elif fv > 0:
                    vv = min(vv, 27.0)
                pts.append(base + su * (h + r.uniform(-6, 6) * (0 < j < 6)) + lt * fl * larg * r.uniform(0.85, 1.0) + vr * vv)
        st.solido(np.array(pts), zm=zg + r.uniform(12, 20))
        centro = base + su * hb
        _incidi(rune, centro + vr * 29.5 - su * 0, vr, su, 11.0, PAROLE_PIETRE[k], verticale=True)
    # il pentagono di rune sulla pietra piatta (identico a prima)
    vertici = []
    for k in range(5):
        a = -math.pi / 2 + 2 * math.pi * k / 5
        vertici.append(np.array([cc[0] * 100 + math.cos(a) * 130, cc[1] * 100 + math.sin(a) * 130, zz + 35.5]))
    for k in range(5):
        _linea_runa(rune, vertici[k], vertici[(k + 2) % 5], 5.0)
        _linea_runa(rune, vertici[k], vertici[(k + 1) % 5], 4.0)
    for k in range(5):
        fuori_ = (vertici[k] - np.array([cc[0] * 100, cc[1] * 100, zz + 35.5]))
        fuori_ = fuori_ / np.linalg.norm(fuori_)
        _incidi(rune, vertici[k] + fuori_ * 22.0, np.array([0.0, 0.0, 1.0]), fuori_, 8.5, ar.ELEMENTI[k])
    pr.disegni.append((S, "cerchio", [R(*cc)], raggio * 100 + 100))

    # ---- 5) il tumulo della cripta ------------------------------------------------------------------------------------
    zt0 = z(*tc)
    T0 = tc * 100
    _collina(m, r, T0, zc, fronte, av, la)
    # l'ingresso: gli stipiti grossi e grezzi, l'architrave (faccia davanti piana: Ur), la lastra (faccia piana: le parole)
    for s in (-1, 1):
        U, Vv, Wv = av.copy(), la.copy(), np.array([0, 0, 1.0])
        c = fronte + la * s * 112 + [0, 0, 120] - av * 4
        st.masso(c, av * 50, la * 36, np.array([0, 0, 1.0]) * 168, r, smusso=0.14, rotto=0.15, bombato=0.05)
    st.masso(fronte + [0, 0, 300], av * 55, la * 160, np.array([0, 0, 1.0]) * 32, r, smusso=0.1, rotto=0.0, faccia=(0, 1),
             muschio_su=0.75)
    st.masso(fronte - av * 25 + [0, 0, 110], av * 12, la * 80, np.array([0, 0, 1.0]) * 120, r, smusso=0.04, faccia=(0, 1),
             muschio=False, muschio_su=0.9)
    # dietro la lastra, fino all'architrave: il riempimento (la porta è chiusa del tutto, niente cielo sopra la lastra)
    st.masso(fronte - av * 48 + [0, 0, 250], av * 10, la * 82, np.array([0, 0, 1.0]) * 22, r, smusso=0.1, muschio=False)
    _incidi(rune, fronte + av * 56 + [0, 0, 300], av, np.array([0, 0, 1.0]), 19.0, "Ur")
    for j, parola in enumerate(PAROLE_LASTRA):
        _incidi(rune, fronte - av * 12.5 + [0, 0, 170 - j * 55], av, np.array([0, 0, 1.0]), 11.0, parola)
    # la soglia e i gradini consumati che scendono al prato (alzate 7-15 cm), tra due muretti che entrano nel tumulo
    zs = fronte[2] - 10                       # il sotto della lastra
    st.masso(fronte + av * 2 + [0, 0, zs - fronte[2] - 14], av * 32, la * 95, np.array([0, 0, 1.0]) * 14, r, smusso=0.3, rotto=0.1)
    zprev = zs
    for k in range(3):
        d = 70 + k * 48
        pp = fronte + av * d
        zg = zc(*pp[:2])
        top = max(zg + 3, zprev - 15) if k < 2 else zg + 2
        top = min(top, zprev - 5)
        U, Vv, Wv = _assi(r, math.degrees(g), storto=2.5, inclina=1.5)
        st.masso([pp[0], pp[1], top - 16], U * 26, Vv * (104 - k * 6), Wv * 16, r, smusso=0.45, rotto=0.25)
        zprev = top
    for s in (-1, 1):                         # i muretti del passaggio, bassi, tra gli stipiti e il prato
        for j in range(3):
            d = 30 + j * 68
            hh = 110 - j * 30
            for ci in range(int(hh / 45) + 1):
                pp = fronte + av * (d + r.uniform(-5, 5)) + la * s * (158 + j * 14)
                zg = zc(*pp[:2])
                U, Vv, Wv = _assi(r, math.degrees(g), storto=6, inclina=3)
                st.masso([pp[0], pp[1], zg - 15 + ci * 45 + 22], U * r.uniform(30, 38), Vv * r.uniform(26, 34), Wv * 22, r, smusso=0.25, rotto=0.25)
    # qualche lastra di copertura che affiora sul tumulo (dietro la lastra: il corridoio della cripta)
    for j, (dd_, ss_) in enumerate(((-120, 0.0), (-230, 0.25), (-340, -0.2))):
        pp = fronte + av * dd_ + la * ss_ * 100
        hz = _quota_collina(T0, zc, fronte, av, pp[:2], r_cache=True)
        U, Vv, Wv = _assi(r, math.degrees(g) + 90, storto=8, inclina=6)
        st.masso([pp[0], pp[1], hz - 6], U * r.uniform(90, 120), Vv * r.uniform(45, 60), Wv * 12, r, smusso=0.2, rotto=0.4, muschio_su=0.4)
    pr.disegni.append((S, "edificio", pr.rettangolo(*R(*tc), 1100, 1100, math.degrees(g)), "Tumulo della cripta"))

    # ---- 6) i dettagli: l'ara rovesciata, la statua a pezzi, le pietre con le rune consumate -----------------------------
    p = np.array([450.0, -380.0]); zg = zc(*p)                       # l'ara, caduta sul fianco
    U, Vv, Wv = _assi(r, 35, storto=4, inclina=4)
    ax_ = Wv; up = Vv                                                 # sdraiata: il suo "su" è orizzontale
    st.masso([p[0], p[1], zg + 40], up * 55, U * 45, ax_ * 38, r, smusso=0.12, rotto=0.2)             # il corpo
    for s in (-1, 1):                                                 # la cornice in alto e lo zoccolo
        st.masso([p[0], p[1], zg + 40] + up * s * 62, up * 10, U * 53, ax_ * 46, r, smusso=0.2, rotto=0.3)
    p = np.array([-1350.0, -300.0]); zg = zc(*p)                      # la statua: il plinto con i piedi, il torso, la testa
    U, Vv, Wv = _assi(r, 10, storto=3, inclina=2)
    st.masso([p[0], p[1], zg + 15], U * 55, Vv * 45, Wv * 35, r, smusso=0.15, rotto=0.3)
    for s in (-1, 1):
        st.masso([p[0] + 8, p[1] + s * 16, zg + 60], U * 16, Vv * 9, Wv * 12, r, smusso=0.4, rotto=0.2, muschio=False)
    q = p + np.array([170.0, 90.0]); zg2 = zc(*q)
    U, Vv, Wv = _assi(r, 70, storto=8, inclina=6)
    P = []
    for j, (hh, rl, rv) in enumerate(((0, 22, 15), (35, 26, 17), (70, 32, 18), (95, 36, 16), (110, 20, 12))):
        for kk in range(10):
            aa = 2 * math.pi * kk / 10
            P.append(np.array([q[0], q[1], zg2 + 22]) + U * (hh - 55) + Vv * math.cos(aa) * rl * r.uniform(0.9, 1.05) + Wv * math.sin(aa) * rv * r.uniform(0.9, 1.05))
    st.solido(np.array(P), zm=zg2 + 12)
    h3 = q + np.array([-40.0, 130.0]); zg3 = zc(*h3)
    U, Vv, Wv = _assi(r, 0, storto=40, inclina=30)
    st.masso([h3[0], h3[1], zg3 + 8], U * 14, Vv * 12, Wv * 16, r, smusso=0.55, rotto=0.3, bombato=0.25)
    for (x, y, gg, i_) in ((-880.0, 620.0, 20, 0), (760.0, 820.0, -40, 1)):                   # due pietre con rune consumate
        zg = zc(x, y)
        U, Vv, Wv = _assi(r, gg, storto=3, inclina=6)
        st.masso([x, y, zg + 18], U * 70, Vv * 35, Wv * 32, r, smusso=0.15, rotto=0.15, faccia=(2, 1), muschio_su=0.95)
        cima = np.array([x, y, zg + 18]) + Wv * 32
        parola = ["Ka-Ren-Vel", "Nir-Ka"][i_]
        ar.incidi(lambda A, B: _tratto(m, A, B, Wv, 2.4, mat=PM, alza=0.3), cima - U * 25, Wv, U, 8.0, parola, False)

    pr.al_suolo(S, "Rovine degli Antichi", m, cx, cy, q0, collisione=True)
    pr.al_suolo(S, "Rune delle rovine", rune, cx, cy, q0, collisione=False)
    pr.cose[-1]["rune"] = True

    # ---- le luci delle rune (come prima)
    for k, (x, y, h) in enumerate(((cc[0], cc[1], 150.0), (*(fronte[:2] / 100 + av[:2] * 1.5), 220.0))):
        X, Y = R(x, y)
        d = pr.aggiungi(S, "Luce delle rune %d" % k, "luce", X, Y, t.quota(X, Y) + h, intensita=6.0, raggio=1400.0,
                        colore=[0.35, 0.7, 1.0])
        d["rune"] = True

    # ---- le iscrizioni (come prima)
    X, Y = R(*cc)
    pr.aggiungi(S, "Iscrizione del cerchio", "iscrizione", X, Y, t.quota(X, Y), -90.0,
                titolo="Le rune del cerchio",
                avvisi=["Sulla pietra piatta, intorno alla stella, corrono segni che nessuno sa più leggere del tutto.",
                        "rune: Aeth Nir Dorn Sil Lume",
                        "Qualcuno, tanto tempo fa, ha inciso sotto le rune la parte che si capiva:",
                        "\"Qui stava l'Orso, il più grande dei Vecchi Dei, custode dei boschi e dei cicli.\"",
                        "\"Davanti agli eserciti del Senza Nome tenne la valle per sette giorni e sette notti,\"",
                        "\"finché gli Antichi compirono il loro rito. Sulla collina più alta cadde.\"",
                        "\"E la valle prese il suo nome.\"",
                        "Il resto è consumato dalla pioggia. I vecchi dicono che nelle notti di nebbia, tra gli alberi, si vede ancora un'ombra enorme."])
    lx, ly = (fronte[:2] + av[:2] * 5) / 100
    X, Y = R(lx, ly)
    pr.aggiungi(S, "Iscrizione della lastra", "iscrizione", X, Y, t.quota(X, Y), math.degrees(g),
                titolo="La lastra della cripta",
                avvisi=["Una lastra di pietra chiude la scala che scende sotto le rovine. Non c'è maniglia, né serratura.",
                        "Sull'architrave, un segno solo:",
                        "rune: Ur",
                        "Sulla lastra, tre righe di due segni. Il secondo è sempre lo stesso: i vecchi lo chiamano Tor, la parola del muro.",
                        "rune: Lume-Tor Dorn-Tor Sil-Tor",
                        "Le rune incise sulla lastra e sull'architrave si accendono di notte, a tempo con un battito lento: due colpi e una pausa.",
                        "Spingere non serve. Qualunque cosa ci sia sotto, per ora resta chiusa."])
    pr.zone_senza_erba.append((*R(*cc), raggio * 100 + 250, raggio * 100 + 250))
    print("rovine (12/12): %d triangoli di pietra e prato, rune %d" % (sum(len(np.concatenate(p_[4])) // 3 for p_ in m.parti.values()),
                                                                  sum(len(np.concatenate(p_[4])) // 3 for p_ in rune.parti.values())))


# ================================================================================================ il tumulo
_COLLINA = {}


def _forma_collina(T0, fronte, av):
    """Raggio (cm) del tumulo in una direzione e altezza al centro; irregolare ma fisso (seme suo)."""
    if "f" not in _COLLINA:
        rr = np.random.default_rng(SEME + 7)
        arm = [(rr.uniform(0.04, 0.09), j, rr.uniform(0, 6.28)) for j in (2, 3, 5, 7)]
        _COLLINA["f"] = arm
    arm = _COLLINA["f"]
    def raggio(a):
        return 560 * (1 + sum(A * math.sin(j * a + ph) for A, j, ph in arm))
    return raggio, 250.0


def _quota_collina(T0, zc, fronte, av, p, r_cache=False):
    raggio, H = _forma_collina(T0, fronte, av)
    d = np.asarray(p, float) - T0
    a = math.atan2(d[1], d[0]); rr = np.linalg.norm(d) / raggio(a)
    h = H * max(0.0, 1 - rr ** 2.6) ** 0.9 if rr < 1 else 0.0
    return zc(*p) + h - 22


def _collina(m, r, T0, zc, fronte, av, la):
    """La collinetta d'erba: griglia polare che segue il terreno; affonda di 22 cm sull'orlo. Davanti, dove c'è
    l'ingresso, si abbassa e si apre a imbuto fra i muretti (la terra non copre gli stipiti)."""
    raggio, H = _forma_collina(T0, fronte, av)
    ga = math.atan2(av[1], av[0])
    na, nr = 56, 16
    rum = np.random.default_rng(SEME + 8)
    bozze = rum.uniform(-1, 1, (na, nr + 1)) * 9.0
    P = []
    for i in range(na):
        a = 2 * math.pi * i / na
        Ra = raggio(a)
        dang = math.atan2(math.sin(a - ga), math.cos(a - ga))
        for j in range(nr + 1):
            f = j / nr
            q = T0 + np.array([math.cos(a), math.sin(a)]) * Ra * f
            h = H * max(0.0, 1 - f ** 2.6) ** 0.9 + (bozze[i, j] * min(1.0, f * 2.5) if 0 < j < nr else 0)
            # l'imbuto dell'ingresso: davanti la terra scende fino ai fianchi degli stipiti
            rel = q - fronte[:2]
            dav = np.dot(rel, av[:2]); lat = abs(np.dot(rel, la[:2]))
            if dav > -60:
                h = min(h, max(0.0, (lat - 150) * 0.9) + max(0.0, -dav) * 0.5 - 5)
            P.append([q[0], q[1], zc(*q) + h - 22])
    P = np.array(P)
    T = []
    for i in range(na):
        i2 = (i + 1) % na
        for j in range(nr):
            a0, a1, b0, b1 = i * (nr + 1) + j, i * (nr + 1) + j + 1, i2 * (nr + 1) + j, i2 * (nr + 1) + j + 1
            T += [[a0, a1, b1], [a0, b1, b0]]
    T = np.array(T)
    # normali smussate (la collina è morbida)
    N = np.zeros_like(P)
    for tr in T:
        a, b, c = P[tr]
        n = np.cross(b - a, c - a)
        if n[2] < 0: n = -n
        N[tr] += n
    centro = [i * (nr + 1) for i in range(na)]
    N[centro] = N[centro].sum(0)
    N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
    tl = TILE[PR]
    UV = np.c_[P[:, 0] / tl, -P[:, 1] / tl]
    m.triangoli(PR, P, N, UV, T)


# ================================================================================================ rng come prima
class _Finto:
    """Fa girare la vecchia funzione senza scrivere niente: serve solo a consumare gli stessi numeri."""

    def __init__(self, pr):
        self.t = pr.t
        self.disegni = []
        self.cose = [{}]
        self.zone_senza_erba = []
        self.rettangolo = pr.rettangolo

    def al_suolo(self, *a, **k):
        self.cose.append({})

    def aggiungi(self, *a, **k):
        self.cose.append({}); return self.cose[-1]


def _consuma_come_prima(pr, rng):
    import villaggio_rovine_vecchio as vecchio
    vecchio.rovine(_Finto(pr), rng)


# ================================================================================================ le rune (come prima)
def _runa(m, centro, lato, su, misura, seme):
    """Un segno di rune su una faccia: tre o quattro tratti sottili (materiale Runa), un poco staccati dalla pietra."""
    r = np.random.default_rng(1000 + seme)
    c = np.asarray(centro, np.float64)
    lato = np.asarray(lato, np.float64)
    su = np.asarray(su, np.float64)
    normale = np.cross(lato, su)
    normale = normale / (np.linalg.norm(normale) + 1e-9)
    tratti = [((0.0, -1.0), (0.0, 1.0))]
    for _ in range(r.integers(2, 4)):
        y0 = r.uniform(-0.8, 0.8)
        y1 = y0 + r.choice([-0.6, 0.6])
        tratti.append(((0.0, y0), (r.choice([-0.7, 0.7]), y1)))
    for (a, b) in tratti:
        A = c + lato * a[0] * misura + su * a[1] * misura
        B = c + lato * b[0] * misura + su * b[1] * misura
        _tratto(m, A, B, normale, 2.2)


def _incidi(m, centro, normale, su, misura, parola, verticale=False, largo=None):
    """Incide una parola di rune vere (alfabeto_rune.py) su una faccia di pietra, nel materiale Runa."""
    n = np.asarray(normale, np.float64)
    spessore = largo if largo is not None else max(1.6, misura * 0.2)
    ar.incidi(lambda a, b: _tratto(m, a, b, n, spessore), centro, n, su, misura, parola, verticale)


def _linea_runa(m, a, b, largo):
    a, b = np.asarray(a, np.float64), np.asarray(b, np.float64)
    _tratto(m, a, b, np.array([0.0, 0.0, 1.0]), largo)


def _tratto(m, a, b, normale, largo, mat="Runa", alza=0.6):
    d = b - a
    L = np.linalg.norm(d)
    if L < 1e-6:
        return
    u = d / L
    w = np.cross(normale, u)
    w = w / (np.linalg.norm(w) + 1e-9) * largo / 2
    off = normale * alza
    m.quad(mat, a - w + off, b - w + off, b + w + off, a + w + off, normale=normale)
