# Valdorso - Le mura da castello e il tempio che cresce (16/11/2026, scritto da Claude; v0.2.6 "Le mura" e v0.2.7
# "Il tempio", approvate da Fra il 15/11). Mette nel livello i pezzi fatti dalla chat 3D (V:/Texture/valdorso/mura:
# 36 .glb, Valdorso_mura_tempio.json con le schede, posizioni_mura_valdorso.json con le 197 posizioni delle mura).
#
# Voci nel menu Valdorso -> Villaggio:
#   "Mura: 1. prova degli assi"           importa solo SM_Prova_Assi e lo mette davanti alla telecamera: la freccia deve
#                                          guardare +Y, il cubetto di ferro +X. Lo script lo controlla da solo e lo scrive.
#   "Mura: 2. costruisci le mura"          importa tutti i pezzi, spegne le mura vecchie della fase 3 (il muro di cinta,
#                                          le due torri di ogni porta, gli archi, le torri d'angolo 8 e 9: non si
#                                          cancellano, si spengono) e mette le mura nuove: tratti, snodi, 17 torri, 4 torri
#                                          della porta con le ante (AValdorsoPorta), la grata (AValdorsoGrata), la leva con
#                                          il lucchetto (AValdorsoLeva, Chiave_Porta) e l'argano; in ogni torre le
#                                          porticine (quella a terra chiusa con la Chiave_Torri, quelle sul cammino aperte).
#                                          E la stalla del mulo al posto di guardia del passo.
#   "Mura: 3. il tempio che cresce"        il Tempio del Cuore: fase 1 la cappella di oggi, fase 2 la chiesa con il
#                                          campanile, fase 3 la pieve (nello stesso punto, la porta verso la piazza).
#   "Mura: torna come prima"               toglie tutto il nuovo e riaccende il vecchio (mura, torri, cappella).
#   "Mura: 5. il recinto della caserma"    (16/11 sera, deciso da Fra) il muretto di pietra intorno alla caserma della
#                                          milizia (fase 3): portale a ovest con la grata piccola (giorno e notte), lo
#                                          stemma, due lanterne, il corpo di guardia con la leva (porta con la
#                                          Chiave_Caserma), campanella, garitta, rastrelliera e bersagli.
#   "Mura: 4. strade alle porte"           (16/11 sera) SM_Fase2_Strade_Porte (fasi 2-0) e la maschera senza erba.
# (16/11 sera) Con la terza e quarta consegna della chat 3D: le Z di ogni pezzo da posizioni_mura_valdorso_Z.json
# (cammino continuo, tratti con la scala, torri di raccordo), schede_pezzi.json, i gradini davanti alle porticine e le
# rampe delle porte (posizioni_gradini_e_soglie.json), le lanterne con la luce (Valdorso_lanterne.json).
# Tutti i pezzi nuovi delle mura sono della fase 3 (etichetta "ValdorsoFase 3-0"); il tempio ha le sue fasi.
# Se Unreal specchia la Y (come con la grotta del nord), lo si vede dalla prova degli assi e si corregge da solo
# (scala Y = -1 sui modelli). Le Z: dal terreno, con il pezzo affondato di 40 cm (la scarpa copre i salti).
#   "Mura: 15. l'osteria di posta"       (02/12, v0.2.8) vedi piu' sotto, prima di fai_osteria (15b: nello stesso posto).
# Resoconto in Saved/Claude/mura_rapporto_<voce>.txt (assi, mura, tempio, indietro). Dopo: "PNG: panche, letti e porte" (i PNG imparano le porte nuove).

import json
import math
import os
import re

import unreal

MODO = str(globals().get("MURA_MODO", "assi"))

CARTELLA = "V:/Texture/valdorso/mura"
PEZZI = "/Game/Valle/Mura/Pezzi"
MATERIALI = "/Game/Valle/Villaggio/Materiali"
ETICHETTA = "ValdorsoMuraNuove"
SPENTA = "ValdorsoMuraVecchiaSpenta"
TEMPIO_CAMBIATO = "ValdorsoTempioCambiato"
CONTORNO = "Valle/Mura"
AFFONDA = 40.0
FASE_MURA = "ValdorsoFase 3-0"
# le cose vecchie della fase 3 che le mura nuove sostituiscono (per nome nel livello)
# (16/11 sera, decise da Fra) le mura BASSE della fase 2 (chat 3D: Valdorso_mura_fase2.json, stessi posti e stesse Z
# della fase 3): al posto della palizzata larga, dei suoi portali e delle lanterne di legno delle porte larghe
MURA2_DATI = "Valdorso_mura_fase2.json"
FASE_MURA2 = "ValdorsoFase 2-2"
FASE_DA_2 = "ValdorsoFase 2-0"          # le ante e le rampe delle porte: uguali nelle fasi 2 e 3
VECCHIE_FASE2 = ("Palizzata larga", "Portale largo", "Lanterne delle porte larghe", "Luce lanterna larga")
VECCHIE = ("Muro di cinta", "Torre_della_porta_", "Porta di pietra", "Torre_d_angolo_8", "Torre_d_angolo_9")
# i materiali del villaggio per gli slot dei pezzi
SLOT = {"pietra": "Pietra", "legno": "Trave", "ferro": "Ferro", "coppi": "Coppi", "paglia": "Paglia",
        "intonaco": "Intonaco"}
# (16/11 sera) la lanterna da muro ha anche il vetro (trasparente) e la candela (che fa luce): tengono il loro materiale
SLOT_PROPRI = ("vetro", "luce")
# (16/11 sera) la terza e la quarta consegna della chat 3D (mura sul pendio): se ci sono, si usano queste
POSIZIONI_Z = "posizioni_mura_valdorso_Z.json"      # le Z vere di ogni pezzo (cammino continuo, scale, raccordi)
SCHEDE_KIT = "schede_pezzi.json"                     # le schede di tutti i pezzi del kit (raccordi, gradini...)
GRADINI_SOGLIE = "posizioni_gradini_e_soglie.json"   # i gradini davanti alle porticine e le rampe delle 4 porte
LANTERNE = "Valdorso_lanterne.json"                  # i punti delle lanterne di ogni torre
# le luci delle lanterne (330 nelle mura): senza ombre e corte, per non pesare; quelle dentro le torri piu' corte
LUCE_COLORE = (1.0, 0.62, 0.32)
LUCE_INTENSITA = 3.0          # candele
LUCE_RAGGIO_FUORI = 700.0
LUCE_RAGGIO_DENTRO = 400.0
LANTERNE_CON_LUCE = True      # False: solo le lanterne, senza le luci (se la sera il gioco rallenta)

libreria = unreal.EditorAssetLibrary
strumenti = unreal.AssetToolsHelpers.get_asset_tools()
attori = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
righe = []


def scrivi(t):
    righe.append(t)
    unreal.log("[Valdorso] Mura: " + t)


def avviso(t):
    righe.append("ATTENZIONE: " + t)
    unreal.log_warning("[Valdorso] Mura: " + t)


# ------------------------------------------------------------------------------------------------ importare

def compito(f, dest):
    c = unreal.AssetImportTask()
    c.set_editor_property("filename", f)
    c.set_editor_property("destination_path", dest)
    c.set_editor_property("automated", True)
    c.set_editor_property("replace_existing", True)
    c.set_editor_property("save", True)
    return c


def cerca_e_metti_a_posto(nome, cartella=None, importato=True, sposta=True):
    """L'importazione dei .glb (5.8) mette il modello in <cartella>/<nome>/StaticMeshes/<nome>: lo si sposta in
    <cartella>/<nome> (come per la grotta del nord).
    (16/11 sera, errore di Claude corretto) Se <cartella>/<nome> c'era gia' (un'importazione di prima), il modello appena
    importato restava nella sottocartella e lo script usava quello VECCHIO. Ora il nuovo prende il posto del vecchio:
    tutto cio' che usava il vecchio passa al nuovo (consolidate), poi il nuovo si sposta al posto giusto."""
    # (secondo controllo, 16/11 sera) solo se il .glb e' stato importato davvero in questo giro: altrimenti una copia
    # vecchia rimasta in una sottocartella prenderebbe il posto di quella buona. sposta=False: come crea_villaggio.py,
    # il modello resta nella sottocartella dell'importazione (cosi' anche crea_villaggio.py lo ritrova uguale).
    cartella = cartella or PEZZI
    giusto = "%s/%s" % (cartella, nome)
    vecchio = None
    if libreria.does_asset_exist(giusto):
        v = unreal.load_asset("%s.%s" % (giusto, nome))
        if isinstance(v, unreal.StaticMesh):
            vecchio = v
    nuovo = None
    for percorso in libreria.list_assets(cartella, recursive=True, include_folder=False):
        pacchetto = percorso.split(".")[0]
        if pacchetto.rsplit("/", 1)[-1] != nome or pacchetto == giusto:
            continue
        x = unreal.load_asset(percorso)
        if isinstance(x, unreal.StaticMesh):
            nuovo = (pacchetto, x)
            break
    if nuovo is None:
        return vecchio
    pacchetto, x = nuovo
    if not importato and vecchio is not None:
        return vecchio
    if not sposta:
        return x
    if vecchio is not None and vecchio.get_path_name() != x.get_path_name():
        ok = False
        try:
            ok = bool(libreria.consolidate_assets(x, [vecchio]))
        except Exception as e:  # noqa: BLE001
            avviso("%s: errore nel sostituire il modello vecchio (%s)" % (nome, e))
        if not ok:
            avviso("%s: non riesco a sostituire il modello vecchio: uso quello nuovo dalla sottocartella" % nome)
            return x
        # resta un rimando (redirector) al posto del vecchio: lo si toglie, cosi' il nuovo puo' andare al suo posto
        if libreria.does_asset_exist(giusto):
            try:
                libreria.delete_asset(giusto)
            except Exception:  # noqa: BLE001
                pass
    if not libreria.does_asset_exist(giusto) and libreria.rename_asset(pacchetto, giusto):
        x = unreal.load_asset("%s.%s" % (giusto, nome))
    return x


SLOT_ESATTI = {}
# (16/11 notte, foto di Fra: dentro i muri erano "bruttini") i materiali degli interni: figli di quelli del villaggio, con
# la texture piu' fitta (Scala) e un'altra tinta. slot del modello: (nome, materiale del villaggio, Scala, Tinta)
INTERNI = {"intonaco_dentro": ("MI_Interno_Intonaco", "Intonaco", 1.5, (1.0, 0.97, 0.90)),
           "pietra_dentro": ("MI_Interno_Pietra", "Pietra", 1.25, (0.92, 0.90, 0.86)),
           "pavimento_legno": ("MI_Interno_PavimentoLegno", "Assi", 1.0, (0.62, 0.55, 0.48)),
           "pavimento_pietra": ("MI_Interno_PavimentoPietra", "Pietra", 0.5, (0.62, 0.60, 0.58))}


# (25/11, v0.2.7.1) Le TEXTURE VERE della chat 3D (V:/Texture/valdorso/texture_interni, consegna del 17/11): quattro per gli
# interni e la pietra da castello per le mura. Ogni texture copre 1 m x 1 m e i pezzi della chat 3D hanno 1 UV = 1 m
# (misurato sui .glb): quindi Scala 1 e nessuna tinta. Si accendono con «Mura: 13» e si spengono con «Mura: 14»; da
# accese, restano anche quando si rilanciano le altre voci «Mura».
TEXTURE_VERE = "V:/Texture/valdorso/texture_interni"
TEXTURE_VERE_DEST = "/Game/Valle/Villaggio/Texture/Vere"
# slot del modello: (texture, ruvidezza media dal texture.json della chat 3D)
VERE = {"intonaco_dentro": ("T_Interno_Intonaco", 0.89), "pietra_dentro": ("T_Interno_Pietra", 0.81),
        "pavimento_legno": ("T_Interno_Pavimento_Legno", 0.70), "pavimento_pietra": ("T_Interno_Pavimento_Pietra", 0.69)}
CASTELLO = ("T_Mura_Pietra_Castello", 0.81)
# (25/11, dalla foto di Fra: «troppo chiare, sembrano blocchi finti») La texture da sola e' chiara e pulita, e a Scala 1 i
# blocchi sono lunghi quasi un metro. Blocchi piu' piccoli (Scala 1,6: circa 60 x 20 cm) e una tinta piu' scura e calda,
# verso la pietra delle case. Sono due numeri: si ritoccano qui e si rilancia «Mura: 13».
CASTELLO_SCALA = 1.6
CASTELLO_TINTA = (0.46, 0.42, 0.36)      # (25/11 notte, Fra: «un po' piu' scure», due volte; prima 0.66/0.60/0.52, poi 0.56/0.51/0.44)
# su quali pezzi va la pietra da castello: le mura (alte e basse), le torri, il cammino di ronda, il recinto della caserma
# (25/11 notte) anche gli edifici della caserma dentro il recinto: nelle foto restavano chiari, con la pietra delle case
CASTELLO_SU = ("SM_Mura_", "SM_Mura2_", "SM_Torre", "SM_Cammino_", "SM_Recinto_", "SM_Alloggi_", "SM_Cella_Caserma",
               "SM_Gradini_Porticina_", "SM_Gradino_Soglia_",   # (25/11 notte, Fra) i gradini davanti alle porticine: erano bianchi
               "SM_Soglie_Porta_", "SM_Passo_")                 # (25/11 notte) le rampe delle porte grandi e il passo della Guardia Reale
CASTELLO_MI = [None]


def file_vere_spente():
    return os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude",
                        "texture_vere_spente.txt")


def texture_vera(nome):
    """(colore, rilievo) della texture vera, se e' stata importata e le texture vere non sono spente; altrimenti None."""
    if os.path.exists(file_vere_spente()):
        return None
    c = "%s/%s_C" % (TEXTURE_VERE_DEST, nome)
    n = "%s/%s_N" % (TEXTURE_VERE_DEST, nome)
    if not (libreria.does_asset_exist(c) and libreria.does_asset_exist(n)):
        return None
    tc, tn = unreal.load_asset(c), unreal.load_asset(n)
    if not isinstance(tc, unreal.Texture2D) or not isinstance(tn, unreal.Texture2D):
        return None
    return tc, tn


def materiale_castello():
    """MI_Mura_PietraCastello (figlio di MI_Villaggio_Pietra, con la texture vera): lo trova veste(). None se spenta."""
    CASTELLO_MI[0] = None
    vera = texture_vera(CASTELLO[0])
    g = unreal.load_asset("%s/MI_Villaggio_Pietra" % MATERIALI)
    if vera is None or g is None:
        return None
    mel = unreal.MaterialEditingLibrary
    try:
        percorso = "%s/MI_Mura_PietraCastello" % MATERIALI
        mi = unreal.load_asset(percorso) if libreria.does_asset_exist(percorso) else None
        if mi is None:
            mi = strumenti.create_asset("MI_Mura_PietraCastello", MATERIALI, unreal.MaterialInstanceConstant,
                                        unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, g)
        mel.set_material_instance_texture_parameter_value(mi, "Colore", vera[0])
        mel.set_material_instance_texture_parameter_value(mi, "Rilievo", vera[1])
        mel.set_material_instance_scalar_parameter_value(mi, "Scala", CASTELLO_SCALA)
        mel.set_material_instance_scalar_parameter_value(mi, "Ruvidezza", CASTELLO[1])
        mel.set_material_instance_vector_parameter_value(
            mi, "Tinta", unreal.LinearColor(CASTELLO_TINTA[0], CASTELLO_TINTA[1], CASTELLO_TINTA[2], 1.0))
        mel.update_material_instance(mi)
        libreria.save_loaded_asset(mi)
        CASTELLO_MI[0] = mi
    except Exception as e:  # noqa: BLE001
        avviso("MI_Mura_PietraCastello non fatto (%s): le mura restano con la pietra del villaggio" % e)
    return CASTELLO_MI[0]


def materiali_interni():
    """Crea (o aggiorna) i materiali degli interni e li segna in SLOT_ESATTI per veste()."""
    mel = unreal.MaterialEditingLibrary
    for slot, (nome, genitore, scala, tinta) in INTERNI.items():
        g = unreal.load_asset("%s/MI_Villaggio_%s" % (MATERIALI, genitore))
        if g is None:
            avviso("manca MI_Villaggio_%s: lo slot %s prende il materiale di fuori" % (genitore, slot))
            continue
        try:
            percorso = "%s/%s" % (MATERIALI, nome)
            mi = unreal.load_asset(percorso) if libreria.does_asset_exist(percorso) else None
            if mi is None:
                mi = strumenti.create_asset(nome, MATERIALI, unreal.MaterialInstanceConstant,
                                            unreal.MaterialInstanceConstantFactoryNew())
            mel.set_material_instance_parent(mi, g)
            # (25/11) si riparte puliti: cosi' spegnendo le texture vere tornano quelle del villaggio
            try:
                mel.clear_all_material_instance_parameters(mi)
            except Exception as e:  # noqa: BLE001
                avviso("%s: non riesco a ripulire i parametri (%s): potrebbe tenere la texture di prima" % (nome, e))
            vera = texture_vera(VERE[slot][0]) if slot in VERE else None
            if vera is not None:
                mel.set_material_instance_texture_parameter_value(mi, "Colore", vera[0])
                mel.set_material_instance_texture_parameter_value(mi, "Rilievo", vera[1])
                mel.set_material_instance_scalar_parameter_value(mi, "Scala", 1.0)
                mel.set_material_instance_scalar_parameter_value(mi, "Ruvidezza", VERE[slot][1])
                mel.set_material_instance_vector_parameter_value(mi, "Tinta", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
            else:
                mel.set_material_instance_scalar_parameter_value(mi, "Scala", scala)
                mel.set_material_instance_vector_parameter_value(mi, "Tinta",
                                                                 unreal.LinearColor(tinta[0], tinta[1], tinta[2], 1.0))
            mel.update_material_instance(mi)
            libreria.save_loaded_asset(mi)
            SLOT_ESATTI[slot] = mi
        except Exception as e:  # noqa: BLE001
            avviso("%s: materiale non fatto (%s): lo slot %s prende quello di fuori" % (nome, e, slot))
    scrivi("materiali degli interni: %s" % (", ".join(sorted(m.get_name() for m in SLOT_ESATTI.values())) or "nessuno"))


def veste(mesh, mat):
    """I materiali del villaggio negli slot (pietra, legno, ferro, coppi), la collisione vera (le scale a chiocciola, i
    vani delle porte e il cammino di ronda devono restare percorribili), Nanite acceso."""
    for i, sm in enumerate(mesh.get_editor_property("static_materials")):
        nome = str(sm.get_editor_property("material_slot_name")).lower()
        # (16/11 notte) gli slot "di dentro" (intonaco_dentro, pavimento_legno...) hanno un materiale loro: prima il nome
        # esatto, altrimenti "pietra_dentro" prenderebbe la pietra di fuori
        if nome in SLOT_ESATTI:
            mesh.set_material(i, SLOT_ESATTI[nome])
            continue
        slot_nudo = nome
        mi = sm.get_editor_property("material_interface")
        if mi is not None:
            nome += " " + mi.get_name().lower()
        chiave = next((v for k, v in SLOT.items() if k in nome), None)
        if chiave == "Pietra" and CASTELLO_MI[0] is not None and mesh.get_name().startswith(CASTELLO_SU) \
                and "pietra" in slot_nudo and slot_nudo not in INTERNI and "dentro" not in slot_nudo \
                and "pavimento" not in slot_nudo:
            mesh.set_material(i, CASTELLO_MI[0])     # (25/11) le mura: pietra da castello
        elif chiave and chiave in mat:
            mesh.set_material(i, mat[chiave])
        elif any(k in nome for k in SLOT_PROPRI):
            pass
        else:
            avviso("%s: lo slot %s resta con il suo colore" % (mesh.get_name(), nome))
    try:
        bs = mesh.get_editor_property("body_setup")
        if bs is not None:
            bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            mesh.set_editor_property("body_setup", bs)
    except Exception as e:  # noqa: BLE001
        avviso("%s: collisione non impostata (%s)" % (mesh.get_name(), e))
    try:
        # (secondo controllo, 16/11 sera) Nanite non disegna i materiali trasparenti (il vetro della lanterna): li' spento
        trasparente = False
        for sm in mesh.get_editor_property("static_materials"):
            mi = sm.get_editor_property("material_interface")
            base = mi.get_base_material() if mi is not None else None
            if base is not None and base.get_editor_property("blend_mode") not in (
                    unreal.BlendMode.BLEND_OPAQUE, unreal.BlendMode.BLEND_MASKED):
                trasparente = True
        ns = mesh.get_editor_property("nanite_settings")
        if ns.get_editor_property("enabled") == trasparente:
            ns.set_editor_property("enabled", not trasparente)
            mesh.set_editor_property("nanite_settings", ns)
    except Exception as e:  # noqa: BLE001
        avviso("%s: Nanite non controllato (%s)" % (mesh.get_name(), e))
    libreria.save_loaded_asset(mesh)


def importa(nomi, mat):
    compiti = []
    importati = set()
    for n in nomi:
        f = "%s/glb/%s.glb" % (CARTELLA, n)
        if os.path.exists(f):
            compiti.append(compito(f, PEZZI))
            importati.add(n)
        else:
            avviso("manca il file %s" % f)
    scrivi("importo %d pezzi..." % len(compiti))
    strumenti.import_asset_tasks(compiti)
    pezzi = {}
    for n in nomi:
        a = cerca_e_metti_a_posto(n, importato=n in importati)
        if a is None:
            avviso("pezzo non importato: %s" % n)
            continue
        if n != "SM_Prova_Assi" and mat:
            veste(a, mat)
        pezzi[n] = a
    scrivi("pezzi pronti: %d su %d" % (len(pezzi), len(nomi)))
    return pezzi


def materiali():
    mat = {}
    for n in set(SLOT.values()):
        a = unreal.load_asset("%s/MI_Villaggio_%s" % (MATERIALI, n))
        if a is None:
            avviso("manca MI_Villaggio_%s (prima il villaggio)" % n)
        else:
            mat[n] = a
    materiale_castello()
    return mat


def specchio_y(pezzi):
    """SM_Prova_Assi: x da -30 a 100, y da -10 a 120, z da 0 a 100. Se la y arriva al contrario, Unreal ha specchiato:
    -1 (si rimette con la scala Y = -1 sui modelli)."""
    m = pezzi.get("SM_Prova_Assi")
    if m is None:
        avviso("manca SM_Prova_Assi: non so se Unreal ha specchiato la Y (penso di no)")
        return 1.0
    b = m.get_bounding_box()
    scrivi("prova assi: x da %.0f a %.0f, y da %.0f a %.0f, z da %.0f a %.0f"
           % (b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z))
    if b.max.y > 80 and b.max.x > 80 and b.max.z > 80:
        scrivi("prova assi: GIUSTA (freccia verso +Y, ferro verso +X, paletto in alto)")
        return 1.0
    if b.min.y < -80 and b.max.x > 80 and b.max.z > 80:
        scrivi("prova assi: Unreal ha SPECCHIATO la Y (come con la grotta): la correggo con la scala Y = -1")
        return -1.0
    avviso("prova assi: orientamento strano (girato?): guardare a occhio e dirlo alla chat 3D")
    return 1.0


# ------------------------------------------------------------------------------------------------ nel livello

def angolo_paesaggio():
    for a in attori.get_all_level_actors():
        if isinstance(a, unreal.Landscape):
            return a.get_actor_location()
    return None


# (16/11 sera, secondo giro) chi copriva il terreno nei punti dove non lo trovavo: nome -> volte
COPERTO = {}


def terreno(mondo, x, y, vicino):
    """La quota del paesaggio in (x, y), da +2 km a -2 km di quota; se il raggio tocca il paesaggio piu' volte
    (montagne, grotte) prende il punto piu' vicino alla quota 'vicino'.
    (16/11 sera, secondo giro) Il raggio si ferma alla prima cosa "piena" che tocca (un pezzo di mura appena messo,
    l'acqua del fiume, un albero, una roccia...): allora si rifa' il raggio ignorando quella cosa, fino a 12 volte,
    e si segna chi copriva (COPERTO) per il resoconto."""
    ignora = []
    for _ in range(12):
        trovate = []
        fermato = None
        try:
            r = unreal.SystemLibrary.line_trace_multi(mondo, unreal.Vector(x, y, 200000.0), unreal.Vector(x, y, -200000.0),
                                                      unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignora,
                                                      unreal.DrawDebugTrace.NONE, True)
            colpi = r[0] if isinstance(r, tuple) and r and isinstance(r[0], (list, tuple)) else r
        except Exception:  # noqa: BLE001
            colpi = []
        for hit in colpi or []:
            t = hit.to_tuple()
            if t[9] is None:
                continue
            if "Landscape" in t[9].get_class().get_name():
                trovate.append(t[4].z)
            elif t[0]:
                fermato = t[9]
        if trovate:
            return min(trovate, key=lambda z: abs(z - vicino))
        if fermato is None or fermato in ignora:
            return None
        ignora.append(fermato)
        if not fermato.actor_has_tag(ETICHETTA):
            n = fermato.get_actor_label()
            COPERTO[n] = COPERTO.get(n, 0) + 1
    return None


def camera_editor():
    """(16/11 sera) In Unreal 5.8 get_level_viewport_camera_info da' due valori (posizione, rotazione), non tre."""
    r = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_level_viewport_camera_info()
    if isinstance(r, tuple) and len(r) == 3:
        return r
    if isinstance(r, tuple) and len(r) == 2:
        return (r[0] is not None, r[0], r[1])
    return (False, None, None)


def al_mondo(o, yaw, locale):
    """Un punto nel sistema di un pezzo (x, y, z) nel mondo (o = origine del pezzo, yaw in gradi)."""
    a = math.radians(yaw)
    x, y, z = locale
    return unreal.Vector(o.x + x * math.cos(a) - y * math.sin(a), o.y + x * math.sin(a) + y * math.cos(a), o.z + z)


def finisci(a, nome, fase=FASE_MURA, cartella=CONTORNO):
    a.set_actor_label(nome)
    a.set_folder_path(cartella)
    a.set_editor_property("tags", [unreal.Name(ETICHETTA)] + ([unreal.Name(fase)] if fase else []))
    return a


def metti_mesh(mesh, dove, yaw, nome, sy, fase=FASE_MURA, cartella=CONTORNO):
    a = attori.spawn_actor_from_object(mesh, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
    if a is None:
        avviso("non riesco a mettere %s" % nome)
        return None
    if sy < 0:
        a.set_actor_scale3d(unreal.Vector(1.0, -1.0, 1.0))
    return finisci(a, nome, fase, cartella)


def mesh_su(componente, mesh, sy, yaw_relativo=0.0):
    """Mette un modello vero su un componente di un attore C++ (l'anta, la grata, l'asta della leva)."""
    componente.set_editor_property("static_mesh", mesh)
    componente.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
    componente.set_relative_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_relativo), False, False)
    componente.set_relative_scale3d(unreal.Vector(1.0, sy, 1.0))
    # (16/11 sera) il C++ da' all'anta, all'asta e alla grata un materiale suo (bianco): si rimettono quelli del modello
    # (legno, ferro), slot per slot, altrimenti porte e leva restano bianche
    try:
        for i in range(componente.get_num_materials()):
            componente.set_material(i, mesh.get_material(i))
    except Exception as e:  # noqa: BLE001
        avviso("%s: materiali del modello non rimessi (%s)" % (mesh.get_name(), e))


def porta_vera(classe, mesh, dove, yaw, verso, chiave, nome, sy):
    """Un'anta o una porticina: AValdorsoPorta con il modello vero sulla cerniera (l'origine del modello e' il cardine)."""
    p = attori.spawn_actor_from_class(classe, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
    if p is None:
        return None
    cerniera = p.get_editor_property("cerniera")
    anta = p.get_editor_property("anta")
    cerniera.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
    mesh_su(anta, mesh, sy)
    p.set_editor_property("angolo_apertura", 90.0)
    p.set_editor_property("verso_fisso", int(verso))
    if chiave:
        p.set_editor_property("chiusa_a_chiave", True)
        p.set_editor_property("chiave", unreal.Name(chiave))
    return finisci(p, nome)


def tutti_per_nome():
    d = {}
    for a in attori.get_all_level_actors():
        if a:
            d.setdefault(a.get_actor_label(), a)
    return d


MAI = "ValdorsoFase 99-99"            # (16/11 sera) una fase che non arriva mai: il C++ la nasconde e le toglie la collisione
PRIMA = "ValdorsoFasePrima "           # la fase che aveva prima di essere spenta (per "torna come prima")


def spegni(a, si):
    """Spegne (o riaccende) una cosa vecchia senza cancellarla.
    (16/11 sera) Prima si spegnevano solo i suoi pezzi (invisibili, senza collisione), ma in Play tornavano: le torri
    vecchie delle porte si vedevano e i loro muri invisibili chiudevano le porticine. Ora le si da' anche la fase 99,
    che non arriva mai: cosi' la nasconde il sistema delle fasi, nel gioco e in Play, con la collisione spenta."""
    try:
        a.modify()
    except Exception:  # noqa: BLE001
        pass
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        try:
            c.modify()
        except Exception:  # noqa: BLE001
            pass
        c.set_visibility(not si, True)
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION if si else unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    vecchie = [str(t) for t in a.get_editor_property("tags")]
    tags = [t for t in vecchie if t != SPENTA and t != MAI]
    if si:
        if not any(t.startswith(PRIMA) for t in tags):
            fase = [t for t in tags if t.startswith("ValdorsoFase ")]
            tags.append(PRIMA + (fase[0][len("ValdorsoFase "):] if fase else "nessuna"))
        tags = [t for t in tags if not t.startswith("ValdorsoFase ")] + [SPENTA, MAI]
    else:
        prima = [t for t in tags if t.startswith(PRIMA)]
        tags = [t for t in tags if not t.startswith(PRIMA)]
        if prima and prima[0][len(PRIMA):] != "nessuna":
            tags.append("ValdorsoFase " + prima[0][len(PRIMA):])
    a.set_editor_property("tags", [unreal.Name(t) for t in tags])


# (16/11 sera, foto di Fra) le 8 lanterne di legno delle porte larghe della palizzata (fase 2) restano davanti alle
# torri delle mura: nella fase 3 non servono piu' (le mura hanno le loro lanterne). Diventano "solo fase 2".
SOLO_FASE2 = ("Lanterne delle porte larghe", "Luce lanterna larga")
CAMBIATA = "ValdorsoMuraFaseCambiata"


def fase_solo_2(a, si):
    """Mette (si=True) o toglie (si=False) la fase 2-2 a una cosa della fase 2, ricordando quella di prima."""
    tags = [str(t) for t in a.get_editor_property("tags")]
    try:
        a.modify()
    except Exception:  # noqa: BLE001
        pass
    if si:
        if CAMBIATA in tags or SPENTA in tags:
            return False
        fase = [t for t in tags if t.startswith("ValdorsoFase ")]
        tags = [t for t in tags if not t.startswith("ValdorsoFase ") and not t.startswith(PRIMA)]
        # (16/11 sera) resta dalla fase in cui c'era gia' (1 se c'era sempre) fino alla fase 2
        da = 1
        if fase:
            try:
                da, fino = [int(v) for v in fase[0][len("ValdorsoFase "):].split("-")]
            except ValueError:
                return False
            # (secondo controllo) una cosa che nasce dopo la fase 2, o che finisce gia' prima, non si tocca
            if da > 2 or fino in (1, 2):
                return False
        tags += ["ValdorsoFase %d-2" % da, CAMBIATA, PRIMA + (fase[0][len("ValdorsoFase "):] if fase else "nessuna")]
    else:
        if CAMBIATA not in tags:
            return False
        prima = [t for t in tags if t.startswith(PRIMA)]
        if not prima:
            # (non dovrebbe capitare) senza il ricordo della fase di prima si toglie solo il segno
            a.set_editor_property("tags", [unreal.Name(t) for t in tags if t != CAMBIATA])
            return True
        tags = [t for t in tags if not t.startswith("ValdorsoFase ") and not t.startswith(PRIMA) and t != CAMBIATA]
        if prima[0][len(PRIMA):] != "nessuna":
            tags.append("ValdorsoFase " + prima[0][len(PRIMA):])
    a.set_editor_property("tags", [unreal.Name(t) for t in tags])
    return True


def togli_nuovi(solo=None):
    via = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(ETICHETTA) and (solo is None or solo(a)):
            attori.destroy_actor(a)
            via += 1
    return via


def leggi(nome, se_manca=None):
    f = CARTELLA + "/" + nome
    if not os.path.exists(f):
        return se_manca
    with open(f, "r", encoding="utf-8") as g:
        return json.load(g)


def apri_dati():
    schede = leggi("Valdorso_mura_tempio.json", {})
    # (16/11 sera) le schede del kit nuovo (con raccordi, scale, fondazioni, gradini) al posto di quelle di prima
    kit = leggi(SCHEDE_KIT)
    if kit:
        schede["pezzi"] = kit
    posizioni = leggi(POSIZIONI_Z)
    if posizioni:
        scrivi("posizioni: %s (le Z della chat 3D)" % POSIZIONI_Z)
    else:
        posizioni = leggi("posizioni_mura_valdorso.json")
        scrivi("posizioni: posizioni_mura_valdorso.json (Z dal terreno)")
    return schede, posizioni


def metti_lanterne(lanterna, punti, o, yaw, etichetta, sy, conti):
    """(16/11 sera) Le lanterne di ferro di una torre (punti della chat 3D nel sistema della torre) con la loro luce."""
    luce = (LANTERNE_DATI.get("SM_Lanterna_Muro", {}) or {}).get("luce_cm", [0.0, 42.0, -24.0])
    for j, pt in enumerate(punti):
        dove = al_mondo(o, yaw, pt["posizione_cm"])
        gira = yaw + float(pt.get("yaw", 0))
        a = metti_mesh(lanterna, dove, gira, "%s lanterna %d" % (etichetta, j + 1), sy, cartella=CONTORNO + "/Lanterne")
        if a is None:
            continue
        try:
            a.get_component_by_class(unreal.StaticMeshComponent).set_collision_profile_name("NoCollision")
        except Exception:  # noqa: BLE001
            pass
        conti["lanterne"] = conti.get("lanterne", 0) + 1
        if not LANTERNE_CON_LUCE:
            continue
        lp = al_mondo(dove, gira, luce)
        l = attori.spawn_actor_from_class(unreal.PointLight, lp, unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
        if l is None:
            continue
        lc = l.get_component_by_class(unreal.PointLightComponent)
        lc.set_mobility(unreal.ComponentMobility.MOVABLE)
        try:
            lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
        except Exception:  # noqa: BLE001
            pass
        lc.set_intensity(LUCE_INTENSITA)
        dentro = any(k in str(pt.get("dove", "")) for k in ("dentro", "stanza", "passaggio"))
        lc.set_attenuation_radius(LUCE_RAGGIO_DENTRO if dentro else LUCE_RAGGIO_FUORI)
        lc.set_light_color(unreal.LinearColor(LUCE_COLORE[0], LUCE_COLORE[1], LUCE_COLORE[2], 1.0))
        lc.set_cast_shadows(False)
        finisci(l, "%s luce %d" % (etichetta, j + 1), cartella=CONTORNO + "/Lanterne")
        conti["luci"] = conti.get("luci", 0) + 1


LANTERNE_DATI = {}


def numero_specchio():
    """Il risultato della prova degli assi, scritto da "Mura: 1." (se non c'e', la si rifa' qui)."""
    f = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude", "mura_assi.txt")
    if os.path.exists(f):
        with open(f, "r", encoding="utf-8") as g:
            return -1.0 if g.read().strip() == "-1" else 1.0
    return None


def salva_specchio(sy):
    cartella = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude")
    os.makedirs(cartella, exist_ok=True)
    with open(os.path.join(cartella, "mura_assi.txt"), "w", encoding="utf-8") as g:
        g.write("-1" if sy < 0 else "1")


# ------------------------------------------------------------------------------------------------ i modi

def fai_assi():
    pezzi = importa(["SM_Prova_Assi"], None)
    sy = specchio_y(pezzi)
    salva_specchio(sy)
    m = pezzi.get("SM_Prova_Assi")
    if m is None:
        return
    togli_nuovi(lambda a: a.get_actor_label() == "Prova degli assi (mura)")
    ok, dove, gira = camera_editor()
    if ok:
        yaw = gira.yaw
        p = unreal.Vector(dove.x + math.cos(math.radians(yaw)) * 400.0, dove.y + math.sin(math.radians(yaw)) * 400.0,
                          dove.z - 150.0)
        a = metti_mesh(m, p, 0.0, "Prova degli assi (mura)", 1.0, fase=None)
        if a:
            scrivi("messa davanti alla telecamera con yaw 0 e SENZA correzione: guardala con la freccia degli assi in "
                   "basso a sinistra (la freccia del pezzo deve andare come la Y verde, il cubetto come la X rossa)")
    scrivi("FATTO: ora 'Mura: 2. costruisci le mura'")


def fai_mura():
    schede, posizioni = apri_dati()
    angolo = angolo_paesaggio()
    if angolo is None:
        avviso("nel livello non c'e' il paesaggio (apri L_Valle)")
        return
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    mat = materiali()
    # (16/11 sera) i gradini davanti alle porticine, le rampe delle porte e le lanterne (se la chat 3D li ha mandati)
    gs = leggi(GRADINI_SOGLIE, {}) or {}
    LANTERNE_DATI.clear()
    LANTERNE_DATI.update(leggi(LANTERNE, {}) or {})
    punti_lanterne = LANTERNE_DATI.get("lanterne", {})
    extra = [g["pezzo"] for g in gs.get("gradini", []) + gs.get("soglie", [])]
    if punti_lanterne:
        extra.append("SM_Lanterna_Muro")
    mura2 = leggi(MURA2_DATI)
    if mura2:
        extra += [q["pezzo"] for q in mura2["pezzi"] + mura2.get("scale_al_cammino", [])]
    scrivi("mura basse della fase 2: %s" % ("si'" if mura2 else "no (manca %s)" % MURA2_DATI))
    scrivi("gradini %d, rampe delle porte %d, lanterne: %s" % (len(gs.get("gradini", [])), len(gs.get("soglie", [])),
                                                              "si'" if punti_lanterne else "no (manca %s)" % LANTERNE))
    nomi = sorted(set([p["pezzo"] for p in posizioni["pezzi"]] + extra + ["SM_Porta_Anta_Sinistra", "SM_Porta_Anta_Destra",
                                                                          "SM_Grata", "SM_Leva", "SM_Argano",
                                                                          "SM_Torre_Porticina", "SM_Stalla_Mulo",
                                                                          "SM_Prova_Assi"]))
    pezzi = importa(nomi, mat)
    if mura2:
        # (secondo controllo) se manca anche un solo pezzo delle mura basse non si fa niente della fase 2:
        # la palizzata larga resta com'e' (meglio la palizzata che un buco)
        senza = sorted(set(q["pezzo"] for q in mura2["pezzi"] + mura2.get("scale_al_cammino", [])
                           if q["pezzo"] not in pezzi))
        if senza:
            avviso("mura basse: mancano %s: la fase 2 resta con la palizzata" % ", ".join(senza))
            mura2 = None
    punti2 = [q for q in punti_lanterne.get("SM_Torre_Porta", []) if "ai lati del portone" in str(q.get("dove", ""))]
    if not pezzi.get("SM_Lanterna_Muro"):
        punti2 = []
    sy = numero_specchio()
    if sy is None:
        sy = specchio_y(pezzi)
        salva_specchio(sy)
    scrivi("correzione della Y: %s" % ("scala -1 (Unreal ha specchiato)" if sy < 0 else "nessuna"))
    via = togli_nuovi(lambda a: not a.actor_has_tag(TEMPIO_CAMBIATO) and "Tempio" not in a.get_actor_label())
    if via:
        scrivi("tolti %d pezzi delle mura di prima" % via)

    # le mura vecchie della fase 3 si spengono
    spente = 0
    for a in attori.get_all_level_actors():
        if a and a.get_actor_label().startswith(VECCHIE) and not a.actor_has_tag(ETICHETTA):
            spegni(a, True)
            spente += 1
    scrivi("spente %d cose vecchie (muro di cinta, torri delle porte, archi, torri d'angolo 8 e 9)" % spente)
    solo2 = 0
    for a in attori.get_all_level_actors():
        if a and a.get_actor_label().startswith(SOLO_FASE2) and fase_solo_2(a, True):
            solo2 += 1
    scrivi("lanterne delle porte larghe della palizzata: solo nella fase 2 (%d cose cambiate ora)" % solo2)

    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_grata = getattr(unreal, "ValdorsoGrata", None)
    classe_leva = getattr(unreal, "ValdorsoLeva", None)
    if not (classe_porta and classe_grata and classe_leva):
        avviso("mancano le classi del C++ della v0.2.6 (ValdorsoGrata, ValdorsoLeva): compila; metto solo i muri")
    sch = schede["pezzi"]
    conti = {}
    zeta = None
    for k, p in enumerate(posizioni["pezzi"]):
        nome = p["pezzo"]
        m = pezzi.get(nome)
        if m is None:
            continue
        x, y = p["posizione_cm"][0] + angolo.x, p["posizione_cm"][1] + angolo.y
        yaw = float(p["yaw"])
        if len(p["posizione_cm"]) >= 3:
            # (16/11 sera) la Z la da' la chat 3D (Z del mondo, calcolata sulle quote vere: cammino continuo)
            z = float(p["posizione_cm"][2])
        else:
            # la quota: il punto piu' basso del terreno sotto il pezzo (all'inizio, al centro, alla fine), meno 40 cm
            ing = sch.get(nome, {}).get("ingombro_cm", {"x": [0, 0]})
            quote = []
            vicino = zeta if zeta is not None else angolo.z + 5000.0
            for lx in (ing["x"][0], (ing["x"][0] + ing["x"][1]) / 2.0, ing["x"][1]):
                w = al_mondo(unreal.Vector(x, y, 0.0), yaw, (lx, 0.0, 0.0))
                q = terreno(mondo, w.x, w.y, vicino)
                if q is not None:
                    quote.append(q)
            if not quote:
                avviso("%s %d: non trovo il terreno, lo salto" % (nome, k))
                continue
            # (le torri meno: le porte a terra e il passaggio della porta devono restare alti abbastanza)
            z = min(quote) - (10.0 if nome in ("SM_Torre", "SM_Torre_Porta") else AFFONDA)
        zeta = z
        o = unreal.Vector(x, y, z)
        etichetta = "Mura ~ %03d %s" % (k + 1, nome.replace("SM_", ""))
        a = metti_mesh(m, o, yaw, etichetta, sy)
        if a is None:
            continue
        conti[nome] = conti.get(nome, 0) + 1
        # (16/11 sera) le lanterne della torre (anche le torri di raccordo hanno i loro punti)
        if nome in punti_lanterne and pezzi.get("SM_Lanterna_Muro"):
            metti_lanterne(pezzi["SM_Lanterna_Muro"], punti_lanterne[nome], o, yaw, etichetta, sy, conti)
        # (16/11 sera) torri e torri della porta si riconoscono dalla scheda (porticine, battenti), raccordi compresi
        s = sch.get(nome, {})
        if "porticine" not in s or not classe_porta:
            continue
        # le porticine: quella a terra chiusa con la chiave delle torri, quelle sul cammino aperte
        porticina = pezzi.get("SM_Torre_Porticina")
        for j, pc in enumerate(s.get("porticine", [])):
            if porticina is None:
                break
            apre = pc.get("apre", "")
            verso = 1 if "+90" in apre else -1
            a_terra = pc["cardine"][2] < 100
            porta_vera(classe_porta, porticina, al_mondo(o, yaw, pc["cardine"]), yaw + float(pc.get("yaw_chiusa", 0)),
                       verso, "Chiave_Torri" if a_terra else None, "%s porticina %d" % (etichetta, j + 1), sy)
            conti["porticine"] = conti.get("porticine", 0) + 1
        if "battenti" not in s:
            continue
        # la porta della citta': le due ante, la grata, la leva con il lucchetto, l'argano
        for lato, verso in (("SM_Porta_Anta_Sinistra", -1), ("SM_Porta_Anta_Destra", 1)):
            b = s["battenti"][lato]
            if pezzi.get(lato):
                anta = porta_vera(classe_porta, pezzi[lato], al_mondo(o, yaw, b["cardine"]),
                                  yaw + float(b.get("yaw_chiusa", 0)), verso, None,
                                  "%s %s" % (etichetta, "anta sinistra" if verso < 0 else "anta destra"), sy)
                if anta and mura2:
                    # le stesse ante valgono anche per la torre bassa della fase 2 (stessi cardini)
                    anta.set_editor_property("tags", [unreal.Name(ETICHETTA), unreal.Name(FASE_DA_2)])
        grata = None
        if pezzi.get("SM_Grata"):
            g = s["grata"]
            # la grata del C++ sta nel piano Y-Z (si passa lungo la sua X): girata di 90 gradi rispetto alla torre
            grata = attori.spawn_actor_from_class(classe_grata, al_mondo(o, yaw, g["posizione_chiusa"]),
                                                  unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 90.0))
            if grata:
                grata.set_editor_property("modello", pezzi["SM_Grata"])
                grata.set_editor_property("larghezza", 440.0)
                grata.set_editor_property("altezza", 540.0)
                grata.set_editor_property("corsa", float(g.get("corsa_cm", 540)))
                mesh_su(grata.get_editor_property("ferro"), pezzi["SM_Grata"], sy, -90.0)
                finisci(grata, "%s grata" % etichetta)
        if pezzi.get("SM_Leva") and grata:
            lv = s["leva"]
            # la leva del C++ gira intorno alla sua Y: girata di 90 gradi, gira intorno alla X della torre
            leva = attori.spawn_actor_from_class(classe_leva, al_mondo(o, yaw, lv["perno"]),
                                                 unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 90.0))
            if leva:
                leva.set_editor_property("grata", grata)
                perno = leva.get_editor_property("perno")
                perno.set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
                mesh_su(leva.get_editor_property("asta"), pezzi["SM_Leva"], sy, -90.0)
                base = leva.get_editor_property("base")
                base.set_relative_location(unreal.Vector(0.0, 0.0, -25.0), False, False)
                base.set_relative_scale3d(unreal.Vector(0.4, 0.3, 0.5))
                base.set_visibility(False, True)
                finisci(leva, "%s leva della grata" % etichetta)
        if pezzi.get("SM_Argano"):
            metti_mesh(pezzi["SM_Argano"], al_mondo(o, yaw, s["argano"]["asse"]), yaw, "%s argano" % etichetta, sy)
    # (16/11 sera) i gradini davanti alle porticine a terra e le rampe di pietra delle 4 porte (posizioni gia' nel
    # sistema della Pianta, Z del mondo; fase 3 come le mura)
    for tipo in ("gradini", "soglie"):
        for g in gs.get(tipo, []):
            m = pezzi.get(g["pezzo"])
            if m is None:
                continue
            gp = g["posizione_cm"]
            dove = unreal.Vector(gp[0] + angolo.x, gp[1] + angolo.y, float(gp[2]))
            nome_g = "Mura ~ %03d %s" % (int(g.get("torre_indice", -1)) + 1, g["pezzo"].replace("SM_", ""))
            # le rampe delle porte servono uguali nella fase 2 (stessi pavimenti); i gradini delle porticine solo nella 3
            fase_g = FASE_DA_2 if (tipo == "soglie" and mura2) else FASE_MURA
            if metti_mesh(m, dove, float(g["yaw"]), nome_g, sy, fase=fase_g):
                conti[tipo] = conti.get(tipo, 0) + 1
    # (16/11 sera) le mura basse della fase 2: stessi posti, pezzi SM_Mura2_*; le scale al cammino al posto delle torri;
    # alle porte quattro lanterne di ferro (i punti "ai lati del portone" della torre alta: il passaggio e' identico)
    if mura2:
        n2 = 0
        for p in mura2["pezzi"] + mura2.get("scale_al_cammino", []):
            m = pezzi.get(p["pezzo"])
            if m is None:
                continue
            gp = p["posizione_cm"]
            o2 = unreal.Vector(gp[0] + angolo.x, gp[1] + angolo.y, float(gp[2]))
            nome2 = "Mura basse ~ %03d %s" % (int(p.get("indice", 0)) + 1, p["pezzo"].replace("SM_Mura2_", ""))
            if metti_mesh(m, o2, float(p["yaw"]), nome2, sy, fase=FASE_MURA2, cartella=CONTORNO + "/Fase 2") is None:
                continue
            n2 += 1
            if "battenti" in mura2.get("schede", {}).get(p["pezzo"], {}) and punti2:
                c2 = {}
                metti_lanterne(pezzi["SM_Lanterna_Muro"], punti2, o2, float(p["yaw"]), nome2, sy, c2)
                for a in attori.get_all_level_actors():
                    if a and a.get_actor_label().startswith(nome2 + " l") and a.actor_has_tag(ETICHETTA):
                        a.set_editor_property("tags", [unreal.Name(ETICHETTA), unreal.Name(FASE_MURA2)])
                conti["lanterne fase 2"] = conti.get("lanterne fase 2", 0) + c2.get("lanterne", 0)
        conti["mura basse (fase 2)"] = n2
        da_spegnere = VECCHIE_FASE2
        if not punti2:
            # (secondo controllo) senza le lanterne di ferro le porte resterebbero al buio: quelle di legno restano
            avviso("niente lanterne di ferro per le porte basse: restano quelle di legno")
            da_spegnere = tuple(v for v in VECCHIE_FASE2 if v not in SOLO_FASE2)
        spente2 = 0
        for a in attori.get_all_level_actors():
            if a and a.get_actor_label().startswith(da_spegnere) and not a.actor_has_tag(ETICHETTA) \
                    and not a.actor_has_tag(SPENTA):
                fase_solo_2(a, False)      # (le lanterne di legno erano "solo fase 2": prima tornano com'erano)
                spegni(a, True)
                spente2 += 1
        scrivi("fase 2: spente %d cose (palizzata larga, portali larghi, lanterne di legno delle porte)" % spente2)
    scrivi("messi: " + ", ".join("%s %d" % (n.replace("SM_", ""), c) for n, c in sorted(conti.items())))
    if COPERTO:
        scrivi("sopra il terreno c'era (ignorato per trovare la quota): " +
               ", ".join("%s %d" % (n, c) for n, c in sorted(COPERTO.items(), key=lambda v: -v[1])[:15]))

    # la stalla del mulo al posto di guardia del passo (la proposta della chat 3D)
    st = schede.get("posto_di_guardia", {}).get("SM_Stalla_Mulo", {}).get("proposta_nel_mondo")
    # (18/11 sera, secondo controllo) con il posto di guardia della Guardia Reale ("Mura: 11") la stalla sta a ovest
    # della strada, girata verso la strada: rimessa dov'era toccherebbe la terrazza del quartiere
    passo_nuovo = next((a for a in attori.get_all_level_actors() if a and a.actor_has_tag(PASSO_REALE)), None)
    porta_passo = tutti_per_nome().get(PASSO_PORTA) if passo_nuovo is not None else None
    if st and pezzi.get("SM_Stalla_Mulo") and porta_passo is not None:
        g0 = porta_passo.get_actor_location()
        x = g0.x + PASSO_D[0] * PASSO_STALLA[0] + PASSO_N[0] * PASSO_STALLA[1]
        y = g0.y + PASSO_D[1] * PASSO_STALLA[0] + PASSO_N[1] * PASSO_STALLA[1]
        q = terreno(mondo, x, y, g0.z)
        if q is not None:
            metti_mesh(pezzi["SM_Stalla_Mulo"], unreal.Vector(x, y, q - 10.0), float(st.get("yaw", 0)) + 180.0,
                       "Stalla del mulo", sy, fase=None, cartella="Valle/Posto di guardia")
            scrivi("la stalla del mulo a ovest della strada del passo (posto di guardia della Guardia Reale)")
    elif st and pezzi.get("SM_Stalla_Mulo"):
        x, y = st["posizione"][0] + angolo.x, st["posizione"][1] + angolo.y
        q = terreno(mondo, x, y, angolo.z + 10000.0)
        if q is not None:
            metti_mesh(pezzi["SM_Stalla_Mulo"], unreal.Vector(x, y, q - 10.0), float(st.get("yaw", 0)),
                       "Stalla del mulo", sy, fase=None, cartella="Valle/Posto di guardia")
            scrivi("la stalla del mulo accanto alla casermetta del passo")
    mostra_fase(3)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("FATTO e salvato. Ora: 'PNG: panche, letti e porte'; per guardarle: 'Villaggio: mostra la fase 3'")


def fai_tempio():
    schede, _ = apri_dati()
    mat = materiali()
    # (17/11 sera, v0.2.7) gli interni e i sagrati della chat 3D: se i loro file ci sono, si importano e si mettono
    # nell'origine dei gusci, con la stessa fase. I materiali degli interni (pietra_dentro...) vanno pronti prima.
    materiali_interni()
    in_piu = [n for n in TEMPIO_IN_PIU if os.path.exists("%s/glb/%s.glb" % (CARTELLA, n))]
    pezzi = importa(["SM_Tempio_Fase2", "SM_Tempio_Fase3", "SM_Prova_Assi"] + in_piu, mat)
    sy = numero_specchio()
    if sy is None:
        sy = specchio_y(pezzi)
        salva_specchio(sy)
    per_nome = tutti_per_nome()
    cappella = per_nome.get("Tempio_del_Cuore")
    if cappella is None:
        avviso("nel livello non c'e' 'Tempio_del_Cuore'")
        return
    togli_nuovi(lambda a: a.get_actor_label().startswith("Tempio del Cuore, fase"))
    o = cappella.get_actor_location()
    # la cappella ha yaw 180 e la porta a (0, -1100) suoi; i pezzi nuovi hanno la porta a (0, +1100): yaw 0 la mette
    # nello stesso punto del mondo, verso la piazza (lo controllo con il vettore porta)
    yaw_cappella = cappella.get_actor_rotation().yaw
    yaw = yaw_cappella + 180.0
    porta_vecchia = al_mondo(o, yaw_cappella, (0.0, -1100.0, 0.0))
    porta_nuova = al_mondo(o, yaw, (0.0, 1100.0, 0.0))
    scrivi("porta della cappella (%.0f, %.0f), porta delle fasi nuove (%.0f, %.0f)"
           % (porta_vecchia.x, porta_vecchia.y, porta_nuova.x, porta_nuova.y))
    for fase, nome in ((2, "SM_Tempio_Fase2"), (3, "SM_Tempio_Fase3")):
        m = pezzi.get(nome)
        if m is None:
            continue
        etichetta_fase = "ValdorsoFase %d-%d" % (fase, 0 if fase == 3 else 2)
        metti_mesh(m, unreal.Vector(o.x, o.y, o.z), yaw, "Tempio del Cuore, fase %d" % fase, sy,
                   fase=etichetta_fase, cartella="Valle/Tempio")
        for coda, titolo in (("_Dentro", "dentro"), ("_Sagrato", "sagrato")):
            m2 = pezzi.get(nome + coda)
            if m2 is not None:
                metti_mesh(m2, unreal.Vector(o.x, o.y, o.z), yaw, "Tempio del Cuore, fase %d, %s" % (fase, titolo), sy,
                           fase=etichetta_fase, cartella="Valle/Tempio")
                scrivi("fase %d: messo %s" % (fase, nome + coda))
        # una luce calda piccola sui due candelieri grandi davanti all'altare (i primi due punti di luci_cm)
        dentro = (leggi(TEMPIO_DENTRO_DATI) or {}).get("pezzi", {}).get(nome + "_Dentro")
        # (19/11) il posto a sedere di Maestro Elric sulla panca contro il muro (dati della chat 3D): i banchi della
        # chiesa sono un modello solo, quindi sopra ci va una panca del C++ che non si vede, con un posto
        seduto = ((dentro or {}).get("posti", {}).get("maestro_elric", {}) or {}).get("seduto_cm")
        classe_panca_t = getattr(unreal, "ValdorsoPanca", None)
        if seduto and classe_panca_t is not None and pezzi.get(nome + "_Dentro") is not None:
            try:
                g_s = float(dentro["posti"]["maestro_elric"].get("yaw_seduto", 0.0))
                # il pavimento e' a 6 cm (i piedi di chi sta in piedi li' davanti)
                pavimento = float((dentro["posti"]["maestro_elric"].get("in_piedi_davanti_cm") or [0, 0, 6.0])[2])
                pa = attori.spawn_actor_from_class(classe_panca_t, al_mondo(o, yaw, (float(seduto[0]), float(seduto[1]), pavimento)),
                                                   unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + g_s))
                if pa:
                    pa.set_editor_property("posti", [0.0])
                    for comp in pa.get_components_by_class(unreal.StaticMeshComponent):
                        comp.set_visibility(False, True)
                        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                    finisci(pa, "Tempio del Cuore, fase %d, panca del muro (posto a sedere)" % fase, etichetta_fase, "Valle/Tempio")
                    scrivi("fase %d: posto a sedere sulla panca del muro" % fase)
            except Exception as ex:  # noqa: BLE001
                avviso("tempio, fase %d: il posto a sedere di Elric: %s" % (fase, ex))
        if dentro and pezzi.get(nome + "_Dentro") is not None:
            for i, pt in enumerate(dentro.get("luci_cm", [])[:2]):
                l = attori.spawn_actor_from_class(unreal.PointLight, al_mondo(o, yaw, (pt[0], pt[1], pt[2] + 12.0)),
                                                  unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
                if l is None:
                    continue
                lc = l.get_component_by_class(unreal.PointLightComponent)
                lc.set_mobility(unreal.ComponentMobility.MOVABLE)
                try:
                    lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
                except Exception:  # noqa: BLE001
                    pass
                lc.set_intensity(LUCE_INTENSITA)
                lc.set_attenuation_radius(280.0)
                lc.set_light_color(unreal.LinearColor(LUCE_COLORE[0], LUCE_COLORE[1], LUCE_COLORE[2], 1.0))
                lc.set_cast_shadows(False)
                finisci(l, "Tempio del Cuore, fase %d, candela %d" % (fase, i), etichetta_fase, "Valle/Tempio")
    # (17/11 sera) le dodici panche della cappella restano solo nella fase 1: nelle fasi 2 e 3 ci sono i banchi degli
    # interni nuovi, negli stessi posti (prima si vedevano in tutte le fasi, in mezzo alla navata)
    if any(pezzi.get(n) is not None for n in TEMPIO_IN_PIU):
        panche = 0
        for a in attori.get_all_level_actors():
            if a and a.get_actor_label() == "Tempio_del_Cuore panca":
                t2 = [t for t in a.get_editor_property("tags") if not str(t).startswith("ValdorsoFase")
                      and str(t) != TEMPIO_CAMBIATO]
                a.modify()
                # (con TEMPIO_CAMBIATO "Mura: torna come prima" le rimette in tutte le fasi, come la cappella)
                a.set_editor_property("tags", t2 + [unreal.Name("ValdorsoFase 1-1"), unreal.Name(TEMPIO_CAMBIATO)])
                panche += 1
        scrivi("panche della cappella lasciate solo alla fase 1: %d" % panche)
    # (19/11, v0.2.7) la pietra di Val d'Orso segue l'altare: nella chiesa e nella pieve l'altare e' piu' in fondo, e la
    # pietra restava a mezz'aria fra i banchi. Il C++ (AValdorsoPietraVillaggio::PostoPerFase) la sposta quando cambia la
    # fase; qui si scrivono i posti: fase 1 dov'e' adesso (zero = resta), fasi 2 e 3 dai dati della chat 3D
    # (posti.pietra_val_d_orso.centro_cm: il centro del piano dell'altare).
    classe_pietra = getattr(unreal, "ValdorsoPietraVillaggio", None)
    pietre = [a for a in attori.get_all_level_actors() if a and classe_pietra and isinstance(a, classe_pietra)]
    dati_dentro = (leggi(TEMPIO_DENTRO_DATI) or {}).get("pezzi", {})
    if len(pietre) == 1:
        # (secondo controllo) la fase 1 e' scritta per intero (dov'e' adesso, sull'altare della cappella): cosi' ci torna
        # anche se il villaggio scende di fase. Se i posti c'erano gia', quello della fase 1 resta quello di prima.
        gia = list(pietre[0].get_editor_property("posto_per_fase") or [])
        qui = pietre[0].get_actor_location()
        primo = gia[0] if gia and (abs(gia[0].x) + abs(gia[0].y) + abs(gia[0].z)) > 1.0 else qui
        posti_pietra = [unreal.Vector(primo.x, primo.y, primo.z)]
        for nome in ("SM_Tempio_Fase2_Dentro", "SM_Tempio_Fase3_Dentro"):
            c = dati_dentro.get(nome, {}).get("posti", {}).get("pietra_val_d_orso", {}).get("centro_cm")
            if c and pezzi.get(nome) is not None:
                posti_pietra.append(al_mondo(o, yaw, (float(c[0]), float(c[1]), float(c[2]))))
            else:
                posti_pietra.append(unreal.Vector(0.0, 0.0, 0.0))
        try:
            pietre[0].modify()
            pietre[0].set_editor_property("posto_per_fase", posti_pietra)
            qp = pietre[0].get_actor_location()
            scrivi("pietra di Val d'Orso: fase 1 dov'e' (%.0f, %.0f, %.0f); fase 2 (%.0f, %.0f, %.0f); fase 3 (%.0f, %.0f, %.0f)"
                   % (qp.x, qp.y, qp.z, posti_pietra[1].x, posti_pietra[1].y, posti_pietra[1].z,
                      posti_pietra[2].x, posti_pietra[2].y, posti_pietra[2].z))
        except Exception as ex:  # noqa: BLE001
            avviso("pietra di Val d'Orso: i posti per fase non si scrivono (%s): serve compilare il C++ del 19/11" % ex)
    else:
        avviso("pietra di Val d'Orso: nel livello ce ne sono %d (ne serve una): i posti per fase non si scrivono" % len(pietre))
    # la cappella resta solo nella fase 1
    tags = [t for t in cappella.get_editor_property("tags") if not str(t).startswith("ValdorsoFase")
            and str(t) != TEMPIO_CAMBIATO]
    cappella.set_editor_property("tags", tags + [unreal.Name("ValdorsoFase 1-1"), unreal.Name(TEMPIO_CAMBIATO)])
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    mostra_fase(3)
    scrivi("FATTO: fase 1 la cappella, fase 2 la chiesa, fase 3 la pieve (Villaggio: mostra la fase 2 / 3 per guardarle)")


def fai_indietro():
    # (le strade e i lampioni messi dalla voce 4 restano: i loro modelli di base sono gia' quelli nuovi, senza i tratti
    # e senza il palo staccati; per tornare a prima servono i file ..._prima_16-11 in V:/Texture/valdorso/villaggio)
    via = togli_nuovi()
    for a in attori.get_all_level_actors():
        if a and (a.actor_has_tag(STRADE_NUOVE) or a.actor_has_tag(CASERMA)):
            attori.destroy_actor(a)
            via += 1
    accese = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(SPENTA):
            # (18/11 sera, secondo controllo) le cose di prima del passo restano spente: il posto di guardia della Guardia
            # Reale ("Mura: 11") non si toglie da qui, e riaccese farebbero un posto di guardia doppio
            na = a.get_actor_label()
            if na in PASSO_VECCHIE or na.startswith(PASSO_VECCHIE_INIZI):
                continue
            spegni(a, False)
            accese += 1
        if a and a.actor_has_tag(CAMBIATA):
            fase_solo_2(a, False)
        if a and a.actor_has_tag(TEMPIO_CAMBIATO):
            tags = [t for t in a.get_editor_property("tags") if not str(t).startswith("ValdorsoFase")
                    and str(t) != TEMPIO_CAMBIATO]
            a.set_editor_property("tags", tags + [unreal.Name("ValdorsoFase 1-0")])
            scrivi("la cappella torna in tutte le fasi")
    # (19/11, secondo controllo) con la cappella in tutte le fasi la pietra di Val d'Orso non si sposta piu'
    classe_pietra = getattr(unreal, "ValdorsoPietraVillaggio", None)
    for a in attori.get_all_level_actors():
        if a and classe_pietra and isinstance(a, classe_pietra):
            try:
                a.modify()
                a.set_editor_property("posto_per_fase", [])
                scrivi("pietra di Val d'Orso: resta sull'altare della cappella in tutte le fasi")
            except Exception:  # noqa: BLE001
                pass
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("FATTO: tolti %d pezzi nuovi, riaccese %d cose vecchie" % (via, accese))


STRADE = "V:/Texture/valdorso/villaggio"
STRADE_PEZZI = "/Game/Valle/Villaggio/Pezzi"


# (16/11 sera, terza consegna delle strade) Le strade e le case spostate si leggono da Villaggio_3000.json, cosi' a
# ogni consegna della chat 3D basta aggiornare quel file:
# - strade: le voci "mesh" con questi inizi di nome del modello (la Via dell'anello SM_Fase2_Strade non si tocca);
#   "Strade del villaggio" c'e' gia' nel livello: le si cambia solo il modello; le altre si mettono nuove.
#   Tutte sono fatte come le Strade del villaggio (colori dei vertici, bordi sfumati) e ne prendono le impostazioni;
#   calpestabili solo i tratti staccati dalla strada della fase 1 (..._Fase12), le altre senza collisione.
# - cose spostate dalla fase 3: ogni voce con " (fase 3)" nel nome e' la copia spostata della voce con lo stesso nome
#   senza " (fase 3)" (case, le loro porte, le loro "Vita", luci): l'originale resta fino alla fase 2.
STRADE_INIZI = ("SM_Villaggio_Strade", "SM_Fase3_Strada", "SM_Fase3_Strade_", "SM_Fase3_Raccordi", "SM_Fase2_Strade_Porte",
                # (10/12, v0.2.9) il sagrato e il sentiero della Loggia degli artigiani (senza collisione, come le altre)
                "SM_Loggia_Strada")
STRADA_BASE = "SM_Villaggio_Strade"
# (16/11 sera) i lampioni del villaggio: il palo della lanterna 7 (dietro la pieve) e' un pezzo a parte, uno per le
# fasi 1-2 e uno spostato per la fase 3; il modello "Lanterne" si aggiorna (senza quel palo). Stessa origine.
# gruppi: (nome dell'attore di base, modello di base, inizi dei nomi dei modelli, chi e' calpestabile/con collisione)
GRUPPI = (("Strade del villaggio", STRADA_BASE, STRADE_INIZI, lambda c: c["asset"].endswith("_Fase12")),
          # (10/12) anche il palo della lanterna 12, spostato di 3,5 m perche' stava in mezzo al sagrato della Loggia
          ("Lanterne", "SM_Villaggio_Lanterne", ("SM_Villaggio_Lanterne", "SM_Lanterna7_", "SM_Lanterna12_"), lambda c: True))
TUTTI_GLI_INIZI = tuple(x for g in GRUPPI for x in g[2])
SEGNO_FASE3 = " (fase 3)"
STRADE_NUOVE = "ValdorsoStradeNuove"


def impostazioni(modello):
    """Materiale, collisione e Nanite di un modello di strada che c'e' gia' (per darli uguali ai pezzi nuovi)."""
    d = {"materiale": modello.get_material(0), "nanite": None, "traccia": None, "due_facce": None, "per_slot": {}}
    # (16/11 sera) i materiali per nome dello slot (i lampioni ne hanno tre: ferro, fiamma, trave)
    for i, sm in enumerate(modello.get_editor_property("static_materials")):
        d["per_slot"][str(sm.get_editor_property("material_slot_name"))] = modello.get_material(i)
    try:
        d["nanite"] = modello.get_editor_property("nanite_settings")
    except Exception:  # noqa: BLE001
        pass
    try:
        bs = modello.get_editor_property("body_setup")
        d["traccia"] = bs.get_editor_property("collision_trace_flag")
        d["due_facce"] = bs.get_editor_property("double_sided_geometry")
    except Exception:  # noqa: BLE001
        pass
    return d


def applica(m, d):
    # ogni slot prende il materiale dello slot con lo stesso nome nel modello di prima (se non c'e', il primo)
    for i, sm in enumerate(m.get_editor_property("static_materials")):
        nome = str(sm.get_editor_property("material_slot_name"))
        m.set_material(i, d["per_slot"].get(nome) or d["materiale"])
    try:
        if d["nanite"] is not None:
            m.set_editor_property("nanite_settings", d["nanite"])
        bs = m.get_editor_property("body_setup")
        if bs is not None and d["traccia"] is not None:
            bs.set_editor_property("collision_trace_flag", d["traccia"])
            bs.set_editor_property("double_sided_geometry", bool(d["due_facce"]))
            m.set_editor_property("body_setup", bs)
    except Exception as e:  # noqa: BLE001
        avviso("%s: impostazioni non copiate (%s)" % (m.get_name(), e))
    libreria.save_loaded_asset(m)


def come(a, modello_attore, nome, fase):
    """Mette nome, cartella, etichette e collisione come l'attore modello."""
    c = a.get_component_by_class(unreal.StaticMeshComponent)
    cm = modello_attore.get_component_by_class(unreal.StaticMeshComponent)
    a.set_actor_scale3d(modello_attore.get_actor_scale3d())
    if cm:
        c.set_collision_profile_name(cm.get_collision_profile_name())
        c.set_collision_enabled(cm.get_collision_enabled())
        c.set_editor_property("cast_shadow", cm.get_editor_property("cast_shadow"))
    a.set_actor_label(nome)
    a.set_folder_path(str(modello_attore.get_folder_path()))
    a.set_editor_property("tags", [unreal.Name("ValdorsoVillaggio"), unreal.Name("ValdorsoFase " + fase)])
    try:
        c.set_editor_property("enable_auto_lod_generation", False)
    except Exception:  # noqa: BLE001
        pass


CASERMA = "ValdorsoCasermaNuova"
CASERMA_DATI = "Valdorso_caserma.json"


def fai_caserma():
    """(16/11 sera, v0.2.6, deciso da Fra) Il recinto della caserma della milizia, fase 3. Pezzi e posizioni della chat 3D
    (V:/Texture/valdorso/mura/Valdorso_caserma.json: posizioni gia' nel mondo, cm della Pianta, Z del mondo).
    La grata e' una AValdorsoGrata (si chiude la sera e si apre la mattina), la leva una AValdorsoLeva senza lucchetto
    dentro il corpo di guardia, che ha la porta chiusa con la Chiave_Caserma. Si puo' rilanciare: toglie e rimette."""
    global CARTELLA
    dati = leggi(CASERMA_DATI)
    if not dati:
        avviso("manca %s/%s" % (CARTELLA, CASERMA_DATI))
        return
    angolo = angolo_paesaggio()
    if angolo is None:
        avviso("nel livello non c'e' il paesaggio (apri L_Valle)")
        return
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_grata = getattr(unreal, "ValdorsoGrata", None)
    classe_leva = getattr(unreal, "ValdorsoLeva", None)
    if not (classe_porta and classe_grata and classe_leva):
        avviso("mancano le classi del C++ delle mura (ValdorsoGrata, ValdorsoLeva, ValdorsoPorta): compila")
        return
    LANTERNE_DATI.clear()
    LANTERNE_DATI.update(leggi(LANTERNE, {}) or {})
    luce = (LANTERNE_DATI.get("SM_Lanterna_Muro", {}) or {}).get("luce_cm", [0.0, 42.0, -24.0])
    posizioni = dati["posizioni"]
    classe_campanella_presto = getattr(unreal, "ValdorsoCampanella", None)
    pezzi = importa(sorted(set(p["pezzo"] for p in posizioni)), materiali())
    sy = numero_specchio() or 1.0
    via = 0
    # (20/11, deciso da Fra con la foto) la campanella sta dove l'ha spostata lui a mano (a destra della porta del corpo
    # di guardia: dov'era nei dati, la corda pendeva davanti alla porta). Se nel livello c'e' gia', il suo posto si tiene.
    campanella_tenuta = None
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(CASERMA):
            if classe_campanella_presto is not None and isinstance(a, classe_campanella_presto):
                campanella_tenuta = (a.get_actor_location(), a.get_actor_rotation())
            attori.destroy_actor(a)
            via += 1
    if via:
        scrivi("tolti %d pezzi del recinto di prima" % via)

    def mio(a, nome):
        a.set_actor_label("Caserma ~ " + nome)
        a.set_folder_path("Valle/Caserma")
        a.set_editor_property("tags", [unreal.Name(CASERMA), unreal.Name(FASE_MURA)])
        return a

    # (20/11, v0.2.7.1) la campanella nuova della chat 3D (V:/Texture/valdorso/campanella: bronzo, con il battaglio e la
    # corda) al posto di quella di ferro: e' un attore del C++ (AValdorsoCampanella), le guardie la suonano con E. Porta
    # con se' il posto della guardia nella garitta (voce "garitta", guardia_in_piedi): li' si fa il turno in garitta.
    classe_campanella = getattr(unreal, "ValdorsoCampanella", None)
    pezzi_campanella = {}
    if classe_campanella is not None and os.path.exists(CAMPANELLA + "/glb/SM_Campanella_Caserma.glb"):
        vecchia_cartella = CARTELLA
        CARTELLA = CAMPANELLA
        try:
            pezzi_campanella = importa(["SM_Campanella_Caserma", "SM_Campanella_Battaglio"], materiali())
        finally:
            CARTELLA = vecchia_cartella
    elif classe_campanella is None:
        avviso("caserma: manca la classe del C++ ValdorsoCampanella (compila): resta la campanella di prima, che non suona")
    garitta_guardia = None
    for p in posizioni:
        gi = p.get("guardia_in_piedi") if p.get("pezzo") == "SM_Garitta" else None
        if gi and gi.get("mondo_cm"):
            garitta_guardia = unreal.Vector(gi["mondo_cm"][0] + angolo.x, gi["mondo_cm"][1] + angolo.y, float(gi["mondo_cm"][2]))

    conti = {}
    grata = None
    da_fare_dopo = []
    for p in posizioni:
        m = pezzi.get(p["pezzo"])
        # (secondo controllo) la campanella nuova non ha bisogno del modello di quella vecchia
        if m is None and not (p["pezzo"] == "SM_Campanella" and pezzi_campanella.get("SM_Campanella_Caserma") is not None):
            continue
        gp = p["posizione_cm"]
        dove = unreal.Vector(gp[0] + angolo.x, gp[1] + angolo.y, float(gp[2]))
        yaw = float(p["yaw"])
        nome, pezzo = p["nome"], p["pezzo"]
        if pezzo == "SM_Campanella" and pezzi_campanella.get("SM_Campanella_Caserma") is not None:
            # stessa posizione e quota, girata di 180 (la vecchia sporgeva verso +Y, la nuova verso -Y)
            dove_c, gira_c = dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 180.0)
            if campanella_tenuta is not None:
                dove_c, gira_c = campanella_tenuta
                scrivi("campanella: tengo il posto di adesso (%.1f, %.1f, %.1f), yaw %.1f (nei dati era %.1f, %.1f, %.1f)"
                       % (dove_c.x, dove_c.y, dove_c.z, gira_c.yaw, dove.x, dove.y, dove.z))
            ca = attori.spawn_actor_from_class(classe_campanella, dove_c, gira_c)
            if ca:
                # (il modello e' la radice dell'attore: solo il modello e la scala, senza toccarne il posto)
                cm = ca.get_editor_property("modello")
                cm.set_editor_property("static_mesh", pezzi_campanella["SM_Campanella_Caserma"])
                ca.set_actor_scale3d(unreal.Vector(1.0, sy, 1.0))
                bt = ca.get_editor_property("battaglio")
                if pezzi_campanella.get("SM_Campanella_Battaglio") is not None:
                    mesh_su(bt, pezzi_campanella["SM_Campanella_Battaglio"], 1.0)
                    # (la radice ha la scala Y = sy: il posto del battaglio va scritto nello stesso verso)
                    bt.set_relative_location(unreal.Vector(0.0, -45.0 * sy, -7.0), False, False)
                if garitta_guardia is not None:
                    ca.set_editor_property("garitta", garitta_guardia)
                    scrivi("campanella nuova messa; la guardia in garitta sta in (%.0f, %.0f, %.0f)"
                           % (garitta_guardia.x, garitta_guardia.y, garitta_guardia.z))
                else:
                    avviso("caserma: nei dati manca guardia_in_piedi della garitta: niente turno in garitta")
                mio(ca, "campanella")
                conti["SM_Campanella_Caserma"] = 1
                continue
            avviso("caserma: la campanella nuova non si e' messa: resta quella di prima, se c'e'")
            if m is None:
                continue
        if pezzo == "SM_Recinto_Grata":
            # come nelle mura: la grata del C++ sta nel piano Y-Z, quindi l'attore e' girato di 90 gradi e il modello di -90
            grata = attori.spawn_actor_from_class(classe_grata, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 90.0))
            if grata:
                grata.set_editor_property("modello", m)
                grata.set_editor_property("larghezza", 258.0)
                grata.set_editor_property("altezza", 330.0)
                grata.set_editor_property("corsa", float(p.get("corsa_cm", 335)))
                mesh_su(grata.get_editor_property("ferro"), m, sy, -90.0)
                mio(grata, "grata")
        elif pezzo == "SM_Leva":
            da_fare_dopo.append((p, m, dove, yaw))
        elif pezzo == "SM_Torre_Porticina":
            # "yaw da 90 a 180": se il secondo numero e' piu' grande del primo gira nel verso +1
            num = [float(v) for v in re.findall(r"-?\d+(?:\.\d+)?", str(p.get("apre", "")))]
            verso = 1 if len(num) < 2 or num[1] > num[0] else -1
            porta = porta_vera(classe_porta, m, dove, yaw, verso, "Chiave_Caserma", nome, sy)
            if porta:
                mio(porta, "porta del corpo di guardia")
        elif pezzo == "SM_Lanterna_Muro":
            a = metti_mesh(m, dove, yaw, nome, sy)
            if a:
                mio(a, nome.replace("_", " "))
                try:
                    a.get_component_by_class(unreal.StaticMeshComponent).set_collision_profile_name("NoCollision")
                except Exception:  # noqa: BLE001
                    pass
                l = attori.spawn_actor_from_class(unreal.PointLight, al_mondo(dove, yaw, luce),
                                                  unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0)) if LANTERNE_CON_LUCE else None
                if l:
                    lc = l.get_component_by_class(unreal.PointLightComponent)
                    lc.set_mobility(unreal.ComponentMobility.MOVABLE)
                    try:
                        lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
                    except Exception:  # noqa: BLE001
                        pass
                    lc.set_intensity(LUCE_INTENSITA)
                    lc.set_attenuation_radius(LUCE_RAGGIO_FUORI)
                    lc.set_light_color(unreal.LinearColor(LUCE_COLORE[0], LUCE_COLORE[1], LUCE_COLORE[2], 1.0))
                    lc.set_cast_shadows(False)
                    mio(l, nome.replace("_", " ") + " luce")
        else:
            a = metti_mesh(m, dove, yaw, nome, sy)
            if a:
                mio(a, nome.replace("_", " "))
        conti[pezzo] = conti.get(pezzo, 0) + 1
    # la leva dopo la grata (deve conoscerla). Senza lucchetto: e' la porta del corpo di guardia a essere chiusa a chiave
    for p, m, dove, yaw in da_fare_dopo:
        if grata is None:
            avviso("la leva non ha la grata: non la metto")
            continue
        leva = attori.spawn_actor_from_class(classe_leva, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + 90.0))
        if leva:
            leva.set_editor_property("grata", grata)
            leva.set_editor_property("chiave", unreal.Name("None"))
            leva.get_editor_property("perno").set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
            mesh_su(leva.get_editor_property("asta"), m, sy, -90.0)
            base = leva.get_editor_property("base")
            base.set_relative_location(unreal.Vector(0.0, 0.0, -25.0), False, False)
            base.set_relative_scale3d(unreal.Vector(0.4, 0.3, 0.5))
            base.set_visibility(False, True)
            mio(leva, "leva della grata")
    scrivi("messi: " + ", ".join("%s %d" % (n.replace("SM_", ""), c) for n, c in sorted(conti.items())))
    # le cose di oggi che finiscono sotto il muretto (entro 60 cm dalla sua linea): si scrivono, non si toccano
    sotto = set()
    muri = [a for a in attori.get_all_level_actors() if a and a.actor_has_tag(CASERMA)
            and a.get_actor_label().startswith(("Caserma ~ muretto", "Caserma ~ portale"))]
    for b in attori.get_all_level_actors():
        if not b or b.actor_has_tag(CASERMA) or b.is_temporarily_hidden_in_editor():
            continue
        o, e = b.get_actor_bounds(False)
        if max(e.x, e.y) > 1500 or max(e.x, e.y) < 5:
            continue
        for mu in muri:
            mo, me = mu.get_actor_bounds(False)
            if abs(o.x - mo.x) < e.x + me.x and abs(o.y - mo.y) < e.y + me.y and abs(o.z - mo.z) < e.z + me.z + 100:
                sotto.add(b.get_actor_label())
                break
    scrivi("cose che toccano il muretto (da guardare): " + (", ".join(sorted(sotto)[:30]) or "niente"))
    mostra_fase(3)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("FATTO e salvato. Poi 'Rete: le cose che si usano sempre caricate' e 'PNG: panche, letti e porte'. "
           "In Play: Valdorso.Villaggio.Fase 3, Valdorso.Zaino.Dai Chiave_Caserma")


ALLOGGI = "ValdorsoAlloggiNuovi"
ALLOGGI_DATI = "Valdorso_caserma_milizia.json"
# le cose di oggi degli alloggi e della torre che vanno via (messe da crea_villaggio.py): i letti al piano terra, le
# luci, le porte senza modello e la scala a pioli della torre
ALLOGGI_VIA = ("Alloggi_della_milizia letto", "Alloggi_della_milizia luce", "Alloggi_della_milizia porta",
               "Torre_di_guardia_della_milizia porta", "Torre_di_guardia_della_milizia scala")
COPERCHI = {"SM_Baule_Piccolo": ("SM_Baule_Piccolo_Coperchio", (0.0, 22.0, 42.0)),
            "SM_Baule_Grande": ("SM_Baule_Grande_Coperchio", (0.0, 30.0, 50.0))}


# (16/11 notte, foto di Fra) le panche dei tavoli messe dal villaggio erano in fila sullo stesso lato: la panca e' lunga
# lungo la sua Y come il tavolo, quindi va una per lato lungo (X del tavolo -+85). (tavolo, etichetta delle sue panche)
TAVOLI_E_PANCHE = (("Tavolo della mensa 0", "Mensa_della_milizia panca"),
                   ("Tavolo della mensa 1", "Mensa_della_milizia panca"),
                   ("Tavolo della caserma 0", "Caserma_della_milizia panca"))


def sistema_panche():
    per_nome = tutti_per_nome()
    usate = set()
    fatte = 0
    for tavolo, etichetta in TAVOLI_E_PANCHE:
        t = per_nome.get(tavolo)
        if t is None:
            continue
        c, _ = t.get_actor_bounds(False)
        yaw_t = t.get_actor_rotation().yaw
        modello = re.compile(r"^%s\d*$" % re.escape(etichetta))
        panche = [a for a in attori.get_all_level_actors()
                  if a and a not in usate and modello.match(a.get_actor_label()) and a.actor_has_tag("ValdorsoVillaggio")]
        panche.sort(key=lambda a: (a.get_actor_location().x - c.x) ** 2 + (a.get_actor_location().y - c.y) ** 2)
        for a, lato in zip(panche[:2], (-85.0, 85.0)):
            dove = al_mondo(unreal.Vector(c.x, c.y, a.get_actor_location().z), yaw_t, (lato, 0.0, 0.0))
            a.modify()
            a.set_actor_location(dove, False, False)
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_t + (0.0 if lato < 0 else 180.0)), False)
            usate.add(a)
            fatte += 1
    scrivi("panche rimesse ai due lati lunghi dei tavoli (mensa, caserma della fase 2): %d" % fatte)


CELLE_FASI = "ValdorsoCelleFasi"
CELLE_FASI_DATI = "Valdorso_celle_fasi.json"
# (17/11, v0.2.7, deciso da Fra: la prigione in tutte e tre le fasi, sempre nella zona delle guardie) chi fa da ancora:
# la cella della fase 2 sta dentro la caserma della fase 2 (attore del villaggio); la gabbia della fase 1 e' all'aperto
CELLE_ANCORE = {"SM_Cella_Caserma_Fase2": "Caserma_della_milizia"}


def telecamera_passa(a):
    """(17/11, foto di Fra: nella gabbia la telecamera finiva addosso al colono) Le sbarre non fermano la telecamera: resta
    alla sua distanza, dietro e sopra, e guarda dentro attraverso le sbarre. Il colono le urta come prima."""
    if a is None:
        return
    for comp in a.get_components_by_class(unreal.PrimitiveComponent):
        try:
            comp.set_collision_response_to_channel(unreal.CollisionChannel.ECC_CAMERA, unreal.CollisionResponseType.ECR_IGNORE)
        except Exception as ex:  # noqa: BLE001
            avviso("%s: la telecamera non passa (%s)" % (a.get_actor_label(), ex))
            return


def fai_celle_fasi():
    """(17/11, v0.2.7) Le celle delle fasi 1 e 2 (dati della chat 3D, V:/Texture/valdorso/mura/Valdorso_celle_fasi.json):
    la gabbia di legno della milizia (fase 1) e la cella nella caserma (fase 2). Per ognuna: il modello, la porta vera
    con la Chiave_Prigione e una AValdorsoCella (il C++ ci porta chi e' arrestato). Nella fase 3 ci sono le celle degli
    alloggi (fai_alloggi). Si puo' rilanciare: toglie e rimette le sue cose."""
    dati = leggi(CELLE_FASI_DATI)
    if not dati:
        scrivi("celle delle fasi 1 e 2: niente (manca %s)" % CELLE_FASI_DATI)
        return
    angolo = angolo_paesaggio()
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_cella = getattr(unreal, "ValdorsoCella", None)
    if angolo is None or not classe_porta or not classe_cella:
        avviso("celle delle fasi 1 e 2: manca il paesaggio o il C++ (ValdorsoPorta, ValdorsoCella): compila")
        return
    celle = dati["celle"]
    nomi = set()
    for c in celle.values():
        nomi.add(c["pezzo"])
        nomi.add(c["porta"]["pezzo"])
    pezzi = importa(sorted(nomi), materiali())
    sy = numero_specchio() or 1.0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(CELLE_FASI):
            attori.destroy_actor(a)
    per_nome = tutti_per_nome()
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    fatte = 0
    for chiave, c in celle.items():
        fase = "ValdorsoFase %d-%d" % (int(c["fase"][0]), int(c["fase"][1]))
        m = pezzi.get(c["pezzo"])
        mp = pezzi.get(c["porta"]["pezzo"])
        if m is None or mp is None:
            avviso("%s: manca il modello (%s o %s)" % (chiave, c["pezzo"], c["porta"]["pezzo"]))
            continue
        ancora = CELLE_ANCORE.get(c["pezzo"])
        if ancora:
            # dentro un edificio del villaggio: stesso posto e stessi gradi dell'attore (scala 1: e' un pezzo come le mura)
            b = per_nome.get(ancora)
            if b is None:
                avviso("%s: nel livello manca \"%s\"" % (chiave, ancora))
                continue
            o = b.get_actor_location()
            yaw0 = b.get_actor_rotation().yaw
        else:
            # all'aperto: X e Y dalla Pianta; il pavimento 8 cm sopra il terreno piu' alto sotto i quattro angoli
            pm = c["posizione_mondo_cm"]
            yaw0 = float(c.get("gradi", 0))
            base = unreal.Vector(pm[0] + angolo.x, pm[1] + angolo.y, float(pm[2]))
            sc = c["scatola_cm"]
            quote = []
            for cx, cy in ((sc["min"][0], sc["min"][1]), (sc["min"][0], sc["max"][1]), (sc["max"][0], sc["min"][1]),
                           (sc["max"][0], sc["max"][1]), (0.0, 0.0)):
                w = al_mondo(base, yaw0, (cx, cy, 0.0))
                q = terreno(mondo, w.x, w.y, base.z)
                if q is not None:
                    quote.append(q)
            z = (max(quote) + 8.0) if quote else base.z
            if quote and abs(z - base.z) > 15.0:
                scrivi("%s: pavimento a %.1f (i dati dicevano %.1f): seguo il terreno vero" % (chiave, z, base.z))
            o = unreal.Vector(base.x, base.y, z)

        def mio(a, nome, fase=fase):
            a.set_actor_label(nome)
            a.set_folder_path("Valle/Caserma/Celle")
            a.set_editor_property("tags", [unreal.Name(CELLE_FASI), unreal.Name(fase)])
            return a

        etichetta = "Cella ~ %s" % chiave
        prima = set(attori.get_all_level_actors())
        try:
            a = metti_mesh(m, o, yaw0, etichetta, sy)
            if a is None:
                continue
            mio(a, etichetta)
            telecamera_passa(a)
            p = c["porta"]
            num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(p.get("apre", "")))
            verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
            porta = porta_vera(classe_porta, mp, al_mondo(o, yaw0, p["cardine_cm"]), yaw0 + float(p.get("yaw", 0)), verso,
                               "Chiave_Prigione", etichetta + " porta", sy)
            if porta:
                mio(porta, etichetta + " porta")
                telecamera_passa(porta)
            pp = c["prigioniero_cm"]
            sc = c["scatola_cm"]
            ca = attori.spawn_actor_from_class(classe_cella, al_mondo(o, yaw0, pp),
                                               unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0))
            if ca:
                mio(ca, etichetta + " segnaposto")
                ca.set_editor_property("numero", 1)
                ca.set_editor_property("centro_scatola", unreal.Vector(
                    (sc["min"][0] + sc["max"][0]) / 2.0 - pp[0], (sc["min"][1] + sc["max"][1]) / 2.0 - pp[1],
                    (sc["min"][2] + sc["max"][2]) / 2.0 - pp[2]))
                ca.set_editor_property("mezza_scatola", unreal.Vector(
                    (sc["max"][0] - sc["min"][0]) / 2.0, (sc["max"][1] - sc["min"][1]) / 2.0,
                    (sc["max"][2] - sc["min"][2]) / 2.0))
                # l'uscita all'aperto, alla quota del terreno vero
                u = al_mondo(o, yaw0, c.get("uscita_cm", (0.0, 0.0, 0.0)))
                q = terreno(mondo, u.x, u.y, o.z)
                ca.set_editor_property("uscita", unreal.Vector(u.x, u.y, q if q is not None else o.z))
                fatte += 1
        except Exception as ex:  # noqa: BLE001
            avviso("%s: non messa (%s)" % (chiave, ex))
            # (secondo controllo) niente pezzi a meta' nel livello: via tutto quello che e' nato per questa cella
            for x in attori.get_all_level_actors():
                if x and x not in prima:
                    try:
                        attori.destroy_actor(x)
                    except Exception:  # noqa: BLE001
                        pass
    scrivi("celle delle fasi 1 e 2 (gabbia della milizia, cella della caserma): %d su %d" % (fatte, len(celle)))


def fai_alloggi():
    """(16/11 sera, v0.2.6, deciso da Fra) La caserma della milizia dentro, fase 3: gli Alloggi rifatti (sala, ufficio
    della capitana, prigione con tre celle; sopra la camerata) e la Torre di guardia a piani con la scala a chiocciola
    e la porta verso la camerata. Dati della chat 3D: V:/Texture/valdorso/mura/Valdorso_caserma_milizia.json (arredi nel
    sistema di ogni edificio). I due edifici restano gli attori del villaggio (stesso posto): gli si cambia il modello.
    Si puo' rilanciare: toglie e rimette le sue cose. "Torna come prima" NON rifa' l'interno vecchio."""
    dati = leggi(ALLOGGI_DATI)
    if not dati:
        avviso("manca %s/%s" % (CARTELLA, ALLOGGI_DATI))
        return
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_panca = getattr(unreal, "ValdorsoPanca", None)
    if not classe_porta:
        avviso("manca la classe del C++ ValdorsoPorta: compila")
        return
    letto = unreal.load_asset("/Game/Fab/Letto/BP_Letto")
    classe_letto = letto.generated_class() if letto else None
    mat = materiali()
    materiali_interni()
    nomi = set(dati["edifici"].keys())
    for e in dati["edifici"].values():
        for ar in e["arredi"]:
            pz = str(ar.get("pezzo") or "")
            if pz.startswith("SM_"):
                nomi.add(pz)
                if pz in COPERCHI:
                    nomi.add(COPERCHI[pz][0])
    pezzi = importa(sorted(nomi), mat)
    mancano = [n for n in dati["edifici"] if n not in pezzi]
    if mancano:
        avviso("non importati: %s: non tocco niente" % ", ".join(mancano))
        return
    sy = numero_specchio() or 1.0
    per_nome = tutti_per_nome()
    edifici = {}
    for nome_pezzo in dati["edifici"]:
        b = per_nome.get(nome_pezzo[3:])
        cb = b.get_component_by_class(unreal.StaticMeshComponent) if b else None
        if cb is None:
            avviso("nel livello manca \"%s\" (apri L_Valle): non tocco niente" % nome_pezzo[3:])
            return
        edifici[nome_pezzo] = (b, cb)
    via = 0
    vecchie = re.compile(r"^(%s)\d*$" % "|".join(re.escape(v) for v in ALLOGGI_VIA))
    for a in attori.get_all_level_actors():
        if not a:
            continue
        if a.actor_has_tag(ALLOGGI) or (vecchie.match(a.get_actor_label()) and a.actor_has_tag("ValdorsoVillaggio")):
            attori.destroy_actor(a)
            via += 1
    scrivi("tolte %d cose di prima (letti, luci, porte, scala a pioli, o il lancio di prima)" % via)

    def mio(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path("Valle/Caserma/Dentro")
        a.set_editor_property("tags", [unreal.Name(ALLOGGI), unreal.Name(FASE_MURA)])
        return a

    conti = {}
    for nome_pezzo, e in dati["edifici"].items():
        b, cb = edifici[nome_pezzo]
        nome_b = nome_pezzo[3:]
        if cb.get_editor_property("static_mesh") != pezzi[nome_pezzo]:
            cb.set_editor_property("static_mesh", pezzi[nome_pezzo])
        # (i materiali messi a mano sull'attore di prima non valgono per il modello nuovo)
        try:
            cb.empty_override_materials()
        except Exception:  # noqa: BLE001
            pass
        # (16/11 notte, errore di Claude corretto, foto di Fra) gli attori del villaggio hanno la scala Y = -1 (i modelli
        # del villaggio arrivano specchiati); i modelli nuovi sono come quelli delle mura (correzione sy): con la scala
        # vecchia l'edificio usciva specchiato (portico dalla parte sbagliata, porta della torre contro il muro)
        b.set_actor_scale3d(unreal.Vector(1.0, sy, 1.0))
        scrivi("%s: modello nuovo (scala Y %+.0f)" % (nome_b, sy))
        o = b.get_actor_location()
        yaw0 = b.get_actor_rotation().yaw
        for ar in e["arredi"]:
            ruolo = ar.get("ruolo")
            nome = "%s %s" % (nome_b, ar["nome"])
            dove = al_mondo(o, yaw0, ar["posizione_cm"])
            yaw = yaw0 + float(ar.get("yaw", 0))
            rot = unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw)
            a = None
            try:
                if ruolo in ("porta", "porta_cella"):
                    m = pezzi.get(ar.get("pezzo"))
                    if m is None:
                        avviso("%s: manca il modello %s" % (nome, ar.get("pezzo")))
                        continue
                    # "yaw da 0 a +90": se il secondo numero e' piu' grande del primo gira nel verso +1
                    num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(ar.get("apre", "")))
                    verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
                    # le celle con la chiave della prigione, l'ufficio con quella della caserma
                    chiave = "Chiave_Prigione" if ruolo == "porta_cella" else ("Chiave_Caserma" if ar.get("a_chiave") else None)
                    # (16/11 notte) la chat 3D scrive anche quale chiave: "caserma" o "prigione"
                    chiave = {"caserma": "Chiave_Caserma", "prigione": "Chiave_Prigione"}.get(str(ar.get("chiave")), chiave)
                    a = porta_vera(classe_porta, m, dove, yaw, verso, chiave, nome, sy)
                elif ruolo == "letto":
                    if classe_letto is None:
                        avviso("manca /Game/Fab/Letto/BP_Letto: niente letti")
                        continue
                    a = attori.spawn_actor_from_class(classe_letto, dove, rot)
                elif ruolo == "panca":
                    if classe_panca is None:
                        continue
                    a = attori.spawn_actor_from_class(classe_panca, dove, rot)
                    if a and "Trave" in mat:
                        for comp in a.get_components_by_class(unreal.StaticMeshComponent):
                            comp.set_material(0, mat["Trave"])
                elif ruolo == "tavolo":
                    asset = unreal.load_asset(str(ar.get("pezzo")))
                    if not isinstance(asset, unreal.StaticMesh):
                        avviso("%s: manca %s" % (nome, ar.get("pezzo")))
                        continue
                    # come crea_villaggio.py ("modo scatola"): la posizione e' il centro in basso della scatola del modello
                    bb = asset.get_bounding_box()
                    cx, cy = (bb.min.x + bb.max.x) / 2.0, (bb.min.y + bb.max.y) / 2.0
                    a = attori.spawn_actor_from_object(asset, al_mondo(dove, yaw, (-cx, -cy, -bb.min.z)), rot)
                elif ruolo in ("scrivania", "baule") or (ruolo == "sedia" and ar.get("pezzo")):
                    m = pezzi.get(ar.get("pezzo"))
                    if m is None:
                        avviso("%s: manca il modello %s" % (nome, ar.get("pezzo")))
                        continue
                    a = metti_mesh(m, dove, yaw, nome, sy)
                    cop = COPERCHI.get(ar.get("pezzo"))
                    if a and cop and pezzi.get(cop[0]):
                        c2 = metti_mesh(pezzi[cop[0]], al_mondo(dove, yaw, cop[1]), yaw, nome + " coperchio", sy)
                        if c2:
                            mio(c2, nome + " coperchio")
                elif ruolo == "luce":
                    a = attori.spawn_actor_from_class(unreal.PointLight, dove, rot)
                    if a:
                        lc = a.get_component_by_class(unreal.PointLightComponent)
                        lc.set_mobility(unreal.ComponentMobility.MOVABLE)
                        try:
                            lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
                        except Exception:  # noqa: BLE001
                            pass
                        lc.set_intensity(float(ar.get("intensita", 4.0)))
                        # corte e senza ombre: ogni stanza ha la sua, e non devono passare troppo dai solai
                        lc.set_attenuation_radius(float(ar.get("raggio", 600.0)))
                        lc.set_light_color(unreal.LinearColor(1.0, 0.62, 0.32, 1.0))
                        lc.set_cast_shadows(False)
                else:
                    # (un posto senza modello)
                    conti["solo il posto (%s)" % ruolo] = conti.get("solo il posto (%s)" % ruolo, 0) + 1
                    continue
            except Exception as ex:  # noqa: BLE001
                avviso("%s (%s): %s" % (nome, ruolo, ex))
                # (secondo controllo) una cosa messa a meta' non resta nel livello senza la sua etichetta
                if a is not None:
                    try:
                        attori.destroy_actor(a)
                    except Exception:  # noqa: BLE001
                        pass
                continue
            if a is None:
                avviso("%s (%s): non messo" % (nome, ruolo))
                continue
            mio(a, nome)
            conti[ruolo] = conti.get(ruolo, 0) + 1
        # (16/11 notte, v0.2.6) le celle vere: un attore AValdorsoCella nel punto del prigioniero, girato come
        # l'edificio, con la scatola dell'interno nel suo sistema e il punto dove si esce a fine pena (sotto il portico,
        # davanti all'ingresso). Il C++ (AValdorsoPlayerState) ci porta chi e' arrestato e ce lo tiene.
        classe_cella = getattr(unreal, "ValdorsoCella", None)
        if e.get("celle") and classe_cella is None:
            avviso("manca la classe del C++ ValdorsoCella (compila): le celle restano solo stanze")
        ingresso = e.get("ingresso", {}).get("vano_cm", [-715, -595])
        uscita = al_mondo(o, yaw0, ((ingresso[0] + ingresso[1]) / 2.0, -560.0, 0.0))
        for c in e.get("celle", []):
            sc = c["scatola_cm"]
            a1, a2 = al_mondo(o, yaw0, sc["min"]), al_mondo(o, yaw0, sc["max"])
            pr = al_mondo(o, yaw0, c["prigioniero_cm"])
            if classe_cella is not None:
                try:
                    ca = attori.spawn_actor_from_class(classe_cella, pr, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0))
                    if ca:
                        mio(ca, "%s cella %s" % (nome_b, c["cella"]))
                        pp = c["prigioniero_cm"]
                        ca.set_editor_property("numero", int(c["cella"]))
                        ca.set_editor_property("centro_scatola", unreal.Vector(
                            (sc["min"][0] + sc["max"][0]) / 2.0 - pp[0], (sc["min"][1] + sc["max"][1]) / 2.0 - pp[1],
                            (sc["min"][2] + sc["max"][2]) / 2.0 - pp[2]))
                        ca.set_editor_property("mezza_scatola", unreal.Vector(
                            (sc["max"][0] - sc["min"][0]) / 2.0, (sc["max"][1] - sc["min"][1]) / 2.0,
                            (sc["max"][2] - sc["min"][2]) / 2.0))
                        ca.set_editor_property("uscita", uscita)
                        conti["celle del C++"] = conti.get("celle del C++", 0) + 1
                except Exception as ex:  # noqa: BLE001
                    avviso("cella %s: non messa (%s)" % (c["cella"], ex))
            scrivi("cella %s: scatola (%.0f, %.0f, %.0f)-(%.0f, %.0f, %.0f), prigioniero (%.0f, %.0f, %.0f)"
                   % (c["cella"], min(a1.x, a2.x), min(a1.y, a2.y), a1.z, max(a1.x, a2.x), max(a1.y, a2.y), a2.z,
                      pr.x, pr.y, pr.z))
    scrivi("messi: " + ", ".join("%s %d" % (n, c) for n, c in sorted(conti.items())))
    # le altre cose della fase 3 che si trovano dentro i due edifici (da guardare: i muri dentro sono cambiati)
    dentro = set()
    for b, _ in edifici.values():
        bo, be = b.get_actor_bounds(False)
        for x in attori.get_all_level_actors():
            if not x or x == b or x.actor_has_tag(ALLOGGI) or x.is_temporarily_hidden_in_editor():
                continue
            fasi = [str(t) for t in x.get_editor_property("tags") if str(t).startswith("ValdorsoFase ")]
            if fasi:
                try:
                    da, fino = [int(v) for v in fasi[0][len("ValdorsoFase "):].split("-")]
                except ValueError:
                    continue
                if not (da <= 3 and (fino == 0 or fino >= 3)):
                    continue
            xo, xe = x.get_actor_bounds(False)
            if max(xe.x, xe.y) > 1500 or max(xe.x, xe.y, xe.z) < 5:
                continue
            if abs(xo.x - bo.x) < be.x and abs(xo.y - bo.y) < be.y and abs(xo.z - bo.z) < be.z:
                dentro.add(x.get_actor_label())
    scrivi("altre cose della fase 3 dentro alloggi e torre (da guardare): " + (", ".join(sorted(dentro)[:40]) or "niente"))
    try:
        sistema_panche()
    except Exception as ex:  # noqa: BLE001
        avviso("panche della mensa non sistemate (%s)" % ex)
    try:
        fai_celle_fasi()
    except Exception as ex:  # noqa: BLE001
        avviso("celle delle fasi 1 e 2 non messe (%s)" % ex)
    mostra_fase(3)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("FATTO e salvato. Poi 'Rete: le cose che si usano sempre caricate' e 'PNG: panche, letti e porte'. "
           "In Play: Valdorso.Villaggio.Fase 3, Valdorso.Zaino.Dai Chiave_Caserma (ufficio), Chiave_Prigione (celle); "
           "Valdorso.Cella.Secondi 30 e Valdorso.Colpa.Cella per provare la prigione")


def mostra_fase(fase):
    """Nell'editor fa vedere solo le cose di una fase (come "Villaggio: mostra la fase N"): dopo aver messo cose nuove
    l'editor le mostrava tutte insieme e sembrava che le strade vecchie ci fossero ancora (foto di Fra, 16/11)."""
    for a in attori.get_all_level_actors():
        if not a:
            continue
        for t in a.get_editor_property("tags"):
            x = str(t)
            if x.startswith("ValdorsoFase "):
                try:
                    da, fino = [int(v) for v in x[len("ValdorsoFase "):].split("-")]
                except ValueError:
                    break
                a.set_is_temporarily_hidden_in_editor(not (da <= fase and (fino == 0 or fase <= fino)))
                break
    scrivi("nell'editor ora si vede la fase %d (per cambiare: 'Villaggio: mostra la fase N')" % fase)


def fai_strade():
    """(16/11 sera, v0.2.6) Le strade della chat 3D, le cose spostate dalla fase 3 e le maschere del terreno, lette da
    Villaggio_3000.json. Non si rifa' il villaggio intero (rifarebbe anche la cappella e le mura vecchie): i pezzi di
    strada hanno tutti la stessa origine delle Strade del villaggio e ne prendono posizione, materiale e impostazioni."""
    f = STRADE + "/Villaggio_3000.json"
    if not os.path.exists(f):
        avviso("manca %s" % f)
        return
    with open(f, "r", encoding="utf-8") as g:
        cose = json.load(g)["cose"]
    solo2 = sum(1 for a in attori.get_all_level_actors()
                if a and a.get_actor_label().startswith(SOLO_FASE2) and fase_solo_2(a, True))
    scrivi("lanterne di legno delle porte larghe: solo nella fase 2 (%d cose cambiate ora)" % solo2)
    saltati = []
    for nome_base, asset_base, inizi, con_collisione in GRUPPI:
        saltati.append(nome_base)
        per_nome = tutti_per_nome()
        base = per_nome.get(nome_base)
        cb = base.get_component_by_class(unreal.StaticMeshComponent) if base else None
        if cb is None or cb.get_editor_property("static_mesh") is None:
            avviso("nel livello manca \"%s\" (apri L_Valle): salto il suo gruppo" % nome_base)
            continue
        gruppo = [c for c in cose if c.get("tipo") == "mesh" and str(c.get("asset", "")).startswith(inizi)]
        mancanti = [c["asset"] for c in gruppo if not os.path.exists("%s/%s.glb" % (STRADE, c["asset"]))]
        if mancanti:
            avviso("mancano in %s: %s (salto il gruppo di %s)" % (STRADE, ", ".join(mancanti), nome_base))
            continue
        saltati.pop()
        imp = impostazioni(cb.get_editor_property("static_mesh"))   # prima di reimportare
        strumenti.import_asset_tasks([compito("%s/%s.glb" % (STRADE, c["asset"]), STRADE_PEZZI) for c in gruppo])
        nomi = [c["nome"] for c in gruppo if c["asset"] != asset_base]
        via = 0
        for a in attori.get_all_level_actors():
            if a and a.get_actor_label() in nomi:
                attori.destroy_actor(a)
                via += 1
        for c in gruppo:
            m = cerca_e_metti_a_posto(c["asset"], STRADE_PEZZI, sposta=False)
            if m is None:
                avviso("%s non importato" % c["asset"])
                continue
            applica(m, imp)
            if c["asset"] == asset_base:
                if cb.get_editor_property("static_mesh") != m:
                    cb.set_editor_property("static_mesh", m)
                scrivi("%s: modello aggiornato" % c["nome"])
                continue
            a = attori.spawn_actor_from_object(m, base.get_actor_location(), base.get_actor_rotation())
            if a is None:
                avviso("non riesco a mettere %s" % c["nome"])
                continue
            fase = c.get("fase", [1, 0])
            come(a, base, c["nome"], "%d-%d" % (fase[0], fase[1]))
            piena = con_collisione(c)
            if not piena:
                a.get_component_by_class(unreal.StaticMeshComponent).set_collision_profile_name("NoCollision")
            scrivi("%s: messa (fasi %d-%d%s)" % (c["nome"], fase[0], fase[1], "" if piena else ", senza collisione"))
        if via:
            scrivi("%s: tolti %d pezzi del lancio di prima" % (nome_base, via))

    # le cose spostate dalla fase 3: l'originale fino alla fase 2, una copia spostata dalla fase 3
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(STRADE_NUOVE):
            attori.destroy_actor(a)
    per_nome = tutti_per_nome()
    voci = {}
    for c in cose:
        voci.setdefault(c["nome"], c)
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    spostate = 0
    for c in cose:
        if SEGNO_FASE3 not in c["nome"] or str(c.get("asset", "")).startswith(TUTTI_GLI_INIZI):
            continue
        vecchia = c["nome"].replace(SEGNO_FASE3, "")
        if "Lanterne" in saltati and vecchia.startswith("Luce lanterna "):
            # (secondo controllo) il palo non si e' spostato: la sua luce resta dov'e'
            avviso("%s: non spostata (i lampioni non sono stati aggiornati)" % vecchia)
            continue
        prima, a = voci.get(vecchia), per_nome.get(vecchia)
        if prima is None or a is None:
            avviso("non trovo %s (per %s)" % (vecchia, c["nome"]))
            continue
        if per_nome.get(c["nome"]) is not None:
            # (secondo controllo) c'e' gia' (messa da crea_villaggio.py, che legge lo stesso json): niente doppioni
            fase_solo_2(a, True)
            scrivi("%s c'e' gia': non la copio" % c["nome"])
            continue
        if a.actor_has_tag(SPENTA):
            avviso("%s e' spenta: non la copio" % vecchia)
            continue
        d = [c["pos"][i] - prima["pos"][i] for i in range(3)]
        fase_solo_2(a, True)
        copia = attori.duplicate_actor(a, mondo, unreal.Vector(d[0], d[1], d[2]))
        if copia is None:
            avviso("non riesco a copiare %s" % vecchia)
            continue
        tags = [str(t) for t in copia.get_editor_property("tags")]
        tags = [t for t in tags if not t.startswith("ValdorsoFase ") and not t.startswith(PRIMA) and t != CAMBIATA]
        copia.set_editor_property("tags", [unreal.Name(t) for t in tags + ["ValdorsoFase 3-0", STRADE_NUOVE]])
        copia.set_actor_label(c["nome"])
        # (secondo controllo) fuori dai modelli semplici da lontano (HLOD), o da lontano si vedrebbero tutte e due
        for x in (a, copia):
            for cmp_ in x.get_components_by_class(unreal.StaticMeshComponent):
                try:
                    cmp_.set_editor_property("enable_auto_lod_generation", False)
                except Exception:  # noqa: BLE001
                    pass
        spostate += 1
        scrivi("%s: dalla fase 3 spostata di (%+.0f, %+.0f, %+.0f) cm; quella di prima fino alla fase 2"
               % (vecchia, d[0], d[1], d[2]))
        # che cosa c'e' gia' dove va una casa (alberi, lanterne...): lo si scrive, non si tocca
        if c.get("tipo") == "mesh" and c.get("sezione") == "Villaggio":
            l = copia.get_actor_location()
            vicine = []
            for b in attori.get_all_level_actors():
                if not b or b == copia or b == a or b.actor_has_tag(STRADE_NUOVE):
                    continue
                o, e = b.get_actor_bounds(False)
                if max(e.x, e.y) > 3000:
                    continue
                if abs(o.x - l.x) < 600 + e.x and abs(o.y - l.y) < 600 + e.y:
                    vicine.append(b.get_actor_label())
            scrivi("   vicino a %s (entro 6 m): %s" % (c["nome"], ", ".join(sorted(set(vicine))[:25]) or "niente"))
    scrivi("cose spostate dalla fase 3: %d" % spostate)

    # le maschere del terreno: le rilegge il materiale della valle (come alla fine di crea_villaggio.py)
    valle = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()),
                         "Python", "usati", "crea_materiale_valle.py")
    try:
        with open(valle, "r", encoding="utf-8") as g:
            exec(compile(g.read(), valle, "exec"), {"__name__": "__main__"})
        scrivi("materiale della valle rifatto (T_ValleMaschere e T_SenzaErba nuove)")
    except Exception as e:  # noqa: BLE001
        avviso("materiale della valle non rifatto (%s): lanciare a mano usati/crea_materiale_valle.py" % e)
    mostra_fase(3)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. Poi 'PNG: panche, letti e porte' (le porte delle case spostate).")


# ------------------------------------------------------------------------------------------------ gradini da soglia
# (17/11, v0.2.7) Il collaudo dei passaggi (nuovi/collauda_passaggi.py) ha trovato una cinquantina di case con il
# pavimento che finisce a 80-90 cm dalla porta e scende di 20-96 cm sul terreno, senza gradino. La chat 3D ha fatto un
# kit: SM_Gradino_Soglia_1..6 (alzate di 18 cm, pedata 30, larghi 140; origine a terra al centro del lato che tocca la
# casa, scendono verso +X; Z dell'origine = Z del pavimento - N x 18). "Mura: 7" legge le porte segnate dal collaudo
# (Saved/Claude/collaudo_passaggi.json), rimisura da se' il bordo del pavimento e il salto fuori da ogni porta e mette
# il gradino giusto, con la fase della porta. Si puo' rilanciare: toglie e rimette i suoi gradini.

GRADINI = "ValdorsoGradiniSoglia"
GRADINI_CARTELLA = "Valle/Villaggio/Gradini"
GRADINO_ALZATA = 18.0
GRADINO_MINIMO = 20.0          # sotto questo salto non serve un gradino
GRADINO_TERRA = ("Landscape", "Strade", "Piazza", "Strada")   # su che cosa puo' appoggiare un gradino


def fase_di_attore(a):
    for t in a.get_editor_property("tags"):
        x = str(t)
        if x.startswith("ValdorsoFase "):
            try:
                da, fino = [int(v) for v in x[len("ValdorsoFase "):].split("-")]
                return da, fino, x
            except ValueError:
                return None
    return None


def linea_colono(mondo, a, b, ignora):
    """Una linea con il profilo del colono (Pawn): la tupla del colpo o None."""
    try:
        r = unreal.SystemLibrary.line_trace_single_by_profile(mondo, a, b, "Pawn", False, ignora,
                                                              unreal.DrawDebugTrace.NONE, True)
    except Exception:  # noqa: BLE001
        r = unreal.SystemLibrary.line_trace_single(mondo, a, b, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, ignora,
                                                   unreal.DrawDebugTrace.NONE, True)
    if r is None:
        return None
    if isinstance(r, tuple):
        if len(r) == 2 and isinstance(r[0], bool):
            if not r[0] or r[1] is None:
                return None
            r = r[1]
        else:
            return r if r and r[0] else None
    t = r.to_tuple()
    return t if t and t[0] else None


def chi_e(t):
    a = t[9] if len(t) > 9 else None
    if a is None:
        return ""
    return a.get_class().get_name() + " " + a.get_actor_label()


def misura_soglia(mondo, cx, cy, base, dx, dy, ignora):
    """Dal centro della porta verso (dx, dy): dove finisce il pavimento e quanto si scende.
    Ritorna (distanza del bordo, quota del pavimento, salto, su che cosa si scende) oppure None se non c'e' un salto
    verso il terreno entro 1,5 m."""
    t = linea_colono(mondo, unreal.Vector(cx, cy, base + 120.0), unreal.Vector(cx, cy, base - 150.0), ignora)
    if t is None:
        return None
    z = t[4].z
    s = 10.0
    while s <= 150.0:
        x, y = cx + dx * s, cy + dy * s
        t = linea_colono(mondo, unreal.Vector(x, y, z + 60.0), unreal.Vector(x, y, z - 250.0), ignora)
        if t is None or t[3] < 1.0:
            return None                      # il vuoto, o un muro: qui un gradino non serve
        zn = t[4].z
        if zn - z > 45.0:
            return None
        if z - zn > 12.0:
            # il bordo: si guarda il terreno 15 cm piu' in la' (dove appoggia il primo gradino in basso)
            sotto = chi_e(t)
            t2 = linea_colono(mondo, unreal.Vector(x + dx * 15.0, y + dy * 15.0, z + 60.0),
                              unreal.Vector(x + dx * 15.0, y + dy * 15.0, z - 250.0), ignora)
            if t2 is not None and t2[3] >= 1.0 and (t2[4].z <= zn or not any(k in sotto for k in GRADINO_TERRA)):
                zn = min(zn, t2[4].z)
                sotto = chi_e(t2) or sotto
            if any(k in sotto for k in GRADINO_TERRA):
                return s, z, z - zn, sotto
            # scende su un pezzo della casa (uno zoccolo, un suo scalino): si va avanti da li'
            zn = t[4].z
        z = zn
        s += 2.0
    return None


def fai_gradini():
    """(17/11, v0.2.7) "Mura: 7. i gradini davanti alle porte": vedi sopra."""
    cartella = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude")
    f = os.path.join(cartella, "collaudo_passaggi.json")
    if not os.path.exists(f):
        avviso("manca %s: lancia prima 'Per Claude: collauda i passaggi'" % f)
        return
    with open(f, "r", encoding="utf-8") as g:
        collaudo = json.load(g).get("porte", [])
    # (secondo controllo) tutte le porte del collaudo, non solo quelle segnate: dopo il primo giro le porte sistemate
    # tornano OK, e rilanciando si toglierebbero i loro gradini. Chi non ha un salto sul terreno resta senza gradino.
    segnate = {}
    for r in collaudo:
        segnate.setdefault(r["porta"], r)
    scrivi("porte del collaudo: %d" % len(segnate))
    pezzi = importa(["SM_Gradino_Soglia_%d" % n for n in range(1, 7)], materiali())
    if len(pezzi) < 6:
        avviso("gradini da soglia: mancano dei pezzi del kit (%d su 6): niente" % len(pezzi))
        return
    tutti = [a for a in attori.get_all_level_actors() if a]
    tolti = 0
    for a in tutti:
        if a.actor_has_tag(GRADINI):
            attori.destroy_actor(a)
            tolti += 1
    if tolti:
        scrivi("tolti %d gradini messi prima" % tolti)
        tutti = [a for a in attori.get_all_level_actors() if a]
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    if mondo is None or classe_porta is None:
        avviso("gradini: manca il mondo o la classe C++ ValdorsoPorta (compila e riapri l'editor)")
        return
    per_nome = {}
    porte = []
    con_fase = []
    for a in tutti:
        per_nome.setdefault(a.get_actor_label(), a)
        if isinstance(a, classe_porta) or a.get_class().get_name() in ("ValdorsoGrata", "ValdorsoCella"):
            porte.append(a)
        fa = fase_di_attore(a)
        if fa is not None:
            try:
                o, e = a.get_actor_bounds(False)
                con_fase.append((a, fa, o.x, o.y, e.x, e.y))
            except Exception:  # noqa: BLE001
                con_fase.append((a, fa, 0.0, 0.0, 1e9, 1e9))
    messi = 0
    conti = {}
    nuovi = []
    for nome in sorted(segnate):
        r = segnate[nome]
        porta = per_nome.get(nome)
        if porta is None:
            avviso("gradini: nel livello non trovo la porta '%s'" % nome)
            continue
        # le porte delle mura, delle celle e degli alloggi hanno gia' i loro gradini; le capanne si guardano a parte
        if (porta.actor_has_tag(ETICHETTA) or porta.actor_has_tag(CELLE_FASI) or porta.actor_has_tag(ALLOGGI)
                or porta.actor_has_tag(CASERMA) or porta.actor_has_tag(PASSO_REALE) or nome.startswith("Capanna")):
            continue
        cx, cy, base = [float(v) for v in r["mondo_cm"]]
        yaw = math.radians(float(r["passaggio_yaw"]))
        fp = fase_di_attore(porta)
        fase = fp[0] if fp else 3
        ignora = list(porte) + nuovi
        for a, fa, ox, oy, ex, ey in con_fase:
            if not (fa[0] <= fase and (fa[1] == 0 or fase <= fa[1])):
                if abs(ox - cx) - ex <= 600.0 and abs(oy - cy) - ey <= 600.0 and a not in ignora:
                    ignora.append(a)
        trovato = None
        for verso in (1.0, -1.0):
            dx, dy = math.cos(yaw) * verso, math.sin(yaw) * verso
            m = misura_soglia(mondo, cx, cy, base, dx, dy, ignora)
            if m is not None and m[2] > GRADINO_MINIMO and (trovato is None or m[2] > trovato[0][2]):
                trovato = (m, dx, dy)
        if trovato is None:
            continue
        (bordo, pavimento, salto, sotto), dx, dy = trovato
        n = int(math.ceil(salto / GRADINO_ALZATA))
        # (secondo controllo) se il terreno scende ancora, al piede del gradino il salto e' piu' grande: si rimisura
        # li' (una volta) e, se serve, si prende il pezzo con un'alzata in piu'
        piede = bordo + 30.0 * min(n, 6) - 10.0
        tp = linea_colono(mondo, unreal.Vector(cx + dx * piede, cy + dy * piede, pavimento + 60.0),
                          unreal.Vector(cx + dx * piede, cy + dy * piede, pavimento - 300.0), ignora)
        if tp is not None and tp[3] >= 1.0 and any(k in chi_e(tp) for k in GRADINO_TERRA):
            salto = max(salto, pavimento - tp[4].z)
            n = int(math.ceil(salto / GRADINO_ALZATA))
        if n > 6:
            avviso("gradini: %s ha un salto di %.0f cm, piu' dei 108 del kit: metto il _6, da guardare" % (nome, salto))
            n = 6
        lungo = 5.0 + 30.0 * n
        x, y = cx + dx * (bordo - 2.0), cy + dy * (bordo - 2.0)
        # c'e' posto davanti? una linea a 40 cm sopra il pavimento, lunga come il gradino piu' mezzo metro
        t = linea_colono(mondo, unreal.Vector(x + dx * 5.0, y + dy * 5.0, pavimento + 40.0),
                         unreal.Vector(x + dx * (lungo + 50.0), y + dy * (lungo + 50.0), pavimento + 40.0), ignora)
        davanti = ""
        if t is not None and "Landscape" not in chi_e(t):
            davanti = "; ATTENZIONE: davanti a %.0f cm c'e' %s" % (t[3], chi_e(t))
        a = attori.spawn_actor_from_object(pezzi["SM_Gradino_Soglia_%d" % n],
                                           unreal.Vector(x, y, pavimento - n * GRADINO_ALZATA),
                                           unreal.Rotator(roll=0.0, pitch=0.0, yaw=math.degrees(math.atan2(dy, dx))))
        if a is None:
            avviso("gradini: non riesco a mettere il gradino di %s" % nome)
            continue
        a.set_actor_label("Gradino ~ %s" % nome)
        a.set_folder_path(GRADINI_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(GRADINI)] + ([unreal.Name(fp[2])] if fp else []))
        messi += 1
        nuovi.append(a)
        conti[n] = conti.get(n, 0) + 1
        scrivi("  %s: salto %.0f cm su %s, bordo a %.0f cm dalla porta -> SM_Gradino_Soglia_%d%s%s"
               % (nome, salto, sotto, bordo, n, " (%s)" % fp[2] if fp else "", davanti))
    scrivi("gradini messi: %d (%s)" % (messi, ", ".join("_%d: %d" % (k, conti[k]) for k in sorted(conti))))
    # (17/11) la lanterna della caserma della fase 2 stava davanti alla porta, ora anche davanti al gradino: nei dati
    # del villaggio e' stata spostata di 1,5 m a est; qui si portano li' anche le due cose gia' nel livello
    try:
        with open(STRADE + "/Villaggio_3000.json", "r", encoding="utf-8-sig") as g:
            cose = json.load(g).get("cose", [])
        angolo = angolo_paesaggio()
        for c in cose:
            if c.get("nome") in ("Lanterna della caserma", "Lanterna della caserma luce 0") and angolo is not None:
                a = per_nome.get(c["nome"])
                if a is None:
                    continue
                dove = a.get_actor_location()
                nx, ny = angolo.x + float(c["pos"][0]), angolo.y + float(c["pos"][1])
                if abs(dove.x - nx) > 1.0 or abs(dove.y - ny) > 1.0:
                    a.modify()       # (17/11 sera) senza, lo spostamento non si salvava e alla riapertura tornava com'era
                    a.set_actor_location(unreal.Vector(nx, ny, dove.z), False, False)
                    scrivi("  %s spostata di (%+.0f, %+.0f) cm, come nei dati del villaggio" % (c["nome"], nx - dove.x, ny - dove.y))
    except Exception as e:  # noqa: BLE001
        avviso("lanterna della caserma non spostata (%s)" % e)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. Ora rilancia 'Per Claude: collauda i passaggi' per vedere che cosa resta.")


# ------------------------------------------------------------------------------------------------ scale di fuori
# (17/11, v0.2.7) Tre porte nostre (Mulino, Casermetta_della_Guardia, Torre_del_passo) stanno 3-4 m sopra il terreno
# senza scala: il collaudo dei passaggi le dava BLOCCO. Tools/Generatori/scale_esterne.py fa per ognuna una scala di
# legno (ballatoio + rampa lungo la facciata fino al terreno vero) e scrive V:/Texture/valdorso/mura/
# Valdorso_scale_esterne.json. "Mura: 8" le importa e le mette: l'origine sul bordo del pavimento davanti alla porta
# (rimisurato qui), +X verso fuori. Si puo' rilanciare: toglie e rimette le sue scale.

TEMPIO_IN_PIU = ("SM_Tempio_Fase2_Dentro", "SM_Tempio_Fase3_Dentro", "SM_Tempio_Fase2_Sagrato", "SM_Tempio_Fase3_Sagrato")
TEMPIO_DENTRO_DATI = "Valdorso_tempio_dentro.json"
PONTI_DATI = "Valdorso_ponti.json"


def fai_ponti():
    """(17/11 sera, v0.2.7) "Mura: 9. i ponti veri sul fiume": i due ponti della chat 3D (SM_Ponte_Mulino, SM_Ponte_Nord)
    al posto dei nostri, sugli stessi attori del villaggio: stessa origine e stesso yaw. Gli attori del villaggio hanno
    la scala Y = -1, i pezzi della chat 3D no: la scala diventa (1, sy, 1), come per gli alloggi."""
    dati = leggi(PONTI_DATI)
    if not dati or not dati.get("pezzi"):
        scrivi("ponti: niente (manca %s)" % PONTI_DATI)
        return
    angolo = angolo_paesaggio()
    pezzi = importa(sorted(dati["pezzi"]), materiali())
    sy = numero_specchio() or 1.0
    per_nome = tutti_per_nome()
    fatti = 0
    for asset, d in sorted(dati["pezzi"].items()):
        m = pezzi.get(asset)
        b = per_nome.get(d.get("nome"))
        if m is None or b is None:
            avviso("ponti: manca il modello %s o nel livello non c'e' '%s'" % (asset, d.get("nome")))
            continue
        cb = b.get_component_by_class(unreal.StaticMeshComponent)
        if cb is None:
            avviso("ponti: '%s' non ha un modello" % d.get("nome"))
            continue
        dove = b.get_actor_location()
        yaw = b.get_actor_rotation().yaw
        o = d.get("origine_mondo_cm")
        if angolo is not None and o:
            scarto = math.hypot(dove.x - (angolo.x + o[0]), dove.y - (angolo.y + o[1]))
            dy = (yaw - float(d.get("yaw", yaw)) + 180.0) % 360.0 - 180.0
            scrivi("  %s: scarto dall'origine dei dati %.1f cm in pianta, %.1f cm in quota, %.1f gradi di yaw"
                   % (d["nome"], scarto, dove.z - o[2], dy))
            if scarto > 5.0 or abs(dove.z - o[2]) > 5.0 or abs(dy) > 0.5:
                avviso("ponti: %s non sta dove dicono i dati: lascio il ponte di prima" % d["nome"])
                continue
        b.modify()
        cb.set_editor_property("static_mesh", m)
        b.set_actor_scale3d(unreal.Vector(1.0, sy, 1.0))
        for i in range(len(m.get_editor_property("static_materials"))):
            cb.set_material(i, m.get_material(i))
        fatti += 1
        scrivi("  %s: ora e' %s" % (d["nome"], asset))
    scrivi("ponti cambiati: %d su %d" % (fatti, len(dati["pezzi"])))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato.")


SCALE_FUORI = "ValdorsoScaleFuori"
SCALE_FUORI_DATI = "Valdorso_scale_esterne.json"
CAPANNE_RIFATTE = (("Capanna di Nonna Edda", "SM_Palude_CapannaEdda"),
                   ("Capanna di Orlando il Muto", "SM_Villaggio_CapannaOrlando"))


def fai_scale():
    dati = leggi(SCALE_FUORI_DATI)
    if not dati or not dati.get("scale"):
        scrivi("scale di fuori: niente (manca %s)" % SCALE_FUORI_DATI)
        return
    angolo = angolo_paesaggio()
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    if angolo is None or mondo is None or classe_porta is None:
        avviso("scale di fuori: manca il paesaggio o la classe C++ ValdorsoPorta")
        return
    pezzi = importa(sorted(set(sc["pezzo"] for sc in dati["scale"])), materiali())
    sy = numero_specchio() or 1.0
    tutti = [a for a in attori.get_all_level_actors() if a]
    tolte = 0
    for a in tutti:
        if a.actor_has_tag(SCALE_FUORI):
            attori.destroy_actor(a)
            tolte += 1
    if tolte:
        scrivi("tolte %d scale messe prima" % tolte)
        tutti = [a for a in attori.get_all_level_actors() if a]
    per_nome = {}
    porte = []
    for a in tutti:
        per_nome.setdefault(a.get_actor_label(), a)
        if isinstance(a, classe_porta):
            porte.append(a)
    messe = 0
    for sc in dati["scale"]:
        m = pezzi.get(sc["pezzo"])
        porta = per_nome.get(sc["porta"])
        if m is None or porta is None:
            avviso("scale di fuori: manca il modello %s o la porta '%s'" % (sc["pezzo"], sc["porta"]))
            continue
        if porta.actor_has_tag(SPENTA):
            # (18/11 sera) la casermetta e la torre del passo di prima sono spente ("Mura: 11"): niente scala
            scrivi("scale di fuori: '%s' e' spenta, la sua scala non si mette" % sc["porta"])
            continue
        yaw = float(sc["yaw"])
        dx, dy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        ox, oy = angolo.x + float(sc["origine_pianta_cm"][0]), angolo.y + float(sc["origine_pianta_cm"][1])
        pav = float(sc["origine_pianta_cm"][2])
        # si rimisura: il pavimento 40 cm prima del bordo dei dati, poi in fuori a passi di 2 cm finche' finisce
        bordo = None
        t = linea_colono(mondo, unreal.Vector(ox - dx * 40.0, oy - dy * 40.0, pav + 100.0),
                         unreal.Vector(ox - dx * 40.0, oy - dy * 40.0, pav - 100.0), porte)
        if t is not None and t[3] >= 1.0 and abs(t[4].z - pav) <= 30.0:
            z = t[4].z
            d = -40.0
            while d <= 60.0:
                t2 = linea_colono(mondo, unreal.Vector(ox + dx * d, oy + dy * d, z + 40.0),
                                  unreal.Vector(ox + dx * d, oy + dy * d, z - 40.0), porte)
                if t2 is None or t2[3] < 1.0 or abs(t2[4].z - z) > 12.0:
                    bordo = d - 2.0
                    break
                d += 2.0
            if bordo is not None:
                scrivi("  %s: pavimento misurato a z %.1f (dati %.1f), bordo a %+.0f cm da quello dei dati"
                       % (sc["porta"], z, pav, bordo))
                pav = z
        if bordo is None:
            avviso("scale di fuori: %s: non riesco a rimisurare il bordo del pavimento, uso i dati" % sc["porta"])
            bordo = 0.0
        dove = unreal.Vector(ox + dx * bordo, oy + dy * bordo, pav)
        a = attori.spawn_actor_from_object(m, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        if a is None:
            avviso("scale di fuori: non riesco a mettere la scala di %s" % sc["porta"])
            continue
        if sy < 0:
            a.set_actor_scale3d(unreal.Vector(1.0, -1.0, 1.0))
        a.set_actor_label("Scala ~ %s" % sc["porta"])
        a.set_folder_path("Valle/Villaggio/Scale di fuori")
        fp = fase_di_attore(porta)
        a.set_editor_property("tags", [unreal.Name(SCALE_FUORI)] + ([unreal.Name(fp[2])] if fp else []))
        messe += 1
        scrivi("  %s: %s, %d gradini verso %+d, scende %.0f cm" % (sc["porta"], sc["pezzo"], int(sc["gradini"]),
                                                                  int(sc["verso_rampa"]), float(sc["scende_cm"])))
    scrivi("scale di fuori messe: %d su %d" % (messe, len(dati["scale"])))
    # (17/11) le due capanne su pali: il generatore le ha rifatte con la gronda piu' alta davanti alla porta
    # (Tools/Generatori/villaggio_edifici.py, capanna_palafitta); qui si reimportano tenendo materiali e impostazioni
    for nome, asset in CAPANNE_RIFATTE:
        try:
            f = "%s/%s.glb" % (STRADE, asset)
            b = per_nome.get(nome)
            cb = b.get_component_by_class(unreal.StaticMeshComponent) if b else None
            vecchio = cb.get_editor_property("static_mesh") if cb else None
            if not os.path.exists(f) or vecchio is None:
                avviso("capanne: manca %s o nel livello non c'e' '%s'" % (f, nome))
                continue
            imp = impostazioni(vecchio)
            strumenti.import_asset_tasks([compito(f, STRADE_PEZZI)])
            m = cerca_e_metti_a_posto(asset, STRADE_PEZZI, sposta=False)
            if m is None:
                avviso("capanne: %s non importato" % asset)
                continue
            applica(m, imp)
            if cb.get_editor_property("static_mesh") != m:
                cb.set_editor_property("static_mesh", m)
            scrivi("  %s: modello reimportato (%s)" % (nome, asset))
        except Exception as e:  # noqa: BLE001
            avviso("capanne: %s non rifatta (%s)" % (nome, e))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. Ora rilancia 'Per Claude: collauda i passaggi'.")


# ------------------------------------------------------------------------------------------------ la locanda nuova
# (17/11 notte, v0.2.7) "Mura: 10. la locanda nuova di Bruno". Il modello della chat 3D (SM_Locanda_Livia: sala con
# bancone e camino, cucina, retro dell'oste, cinque camere, la stanza grande con la vasca) va sull'attore del villaggio
# "Locanda_di_Bruno", stesso posto e stesso yaw: la porta cade dov'era (locale (-150, -500), prima (-150, -480)).
# - le cose vecchie dentro (letti, panche, tavoli, botti, "Vita Locanda_di_Bruno") si spengono con la fase 99;
# - la porta "Locanda_di_Bruno porta" resta la stessa (la usano i cammini dei PNG), spostata sulla soglia nuova e
#   allargata al vano di 140 x 240;
# - porte delle camere, letti, bauli, targhette, vasca, scrittoio, cassaforte dai dati (Valdorso_locande.json, arredi);
# - la sala: quattro tavoli con due panche ciascuno (sala_arredi);
# - il baule del colono va al suo posto nuovo. Bruno, il gatto e i posti della sera li rimettono i loro script
#   (metti_png.py, crea_volti.py, crea_gatto.py, giornate_vive.py), che hanno gia' i punti nuovi: vanno rilanciati dopo.
# Si puo' rilanciare: toglie e rimette le sue cose (etichetta LOCANDA_NUOVA).

LOCANDE = "V:/Texture/valdorso/locande"
LOCANDA_NUOVA = "ValdorsoLocandaNuova"
LOCANDA_VECCHIE = ("Locanda_di_Bruno letto", "Locanda_di_Bruno panca", "Tavolo della locanda 0", "Tavolo della locanda 1",
                   "Botte della locanda 0", "Botte della locanda 1", "Botte della locanda 2", "Vita Locanda_di_Bruno")
LOCANDA_TAVOLO = "/Game/Fab/Mercato_Tenda1/table_002"
TAVOLO_LUNGO = 140.0          # cm: il tavolo della sala in pianta (18/11: piu' piccolo)
TAVOLO_LARGO = 70.0
PANCA_DAL_TAVOLO = 65.0       # cm dal centro del tavolo al centro della panca
ZOCCOLO_FONDO = 400.0         # cm di zoccolo sotto la fondazione della locanda
# (18/11 notte) la chat 3D ha riempito di pietra la fascia sotto i muri nel modello (Valdorso-locanda-correzioni-18-11):
# lo zoccolo provvisorio non serve piu'. Quello messo prima lo toglie il passo 0 (ha l'etichetta della locanda nuova).
ZOCCOLO_SERVE = False
LETTO_CONTATO = 220.0         # cm: la lunghezza del letto con cui la chat 3D ha contato le camere (18/11)


def ingombro_mesh(a):
    """Centro e mezzo ingombro (nel mondo) dei soli modelli di un attore: senza le scatole invisibili (dove ci si sdraia,
    dove si clicca), che get_actor_bounds conterebbe."""
    lo = hi = None
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        if c.get_editor_property("static_mesh") is None:
            continue
        r = unreal.SystemLibrary.get_component_bounds(c)
        ce, ex = r[0], r[1]
        p0 = (ce.x - ex.x, ce.y - ex.y, ce.z - ex.z)
        p1 = (ce.x + ex.x, ce.y + ex.y, ce.z + ex.z)
        lo = p0 if lo is None else tuple(min(u, v) for u, v in zip(lo, p0))
        hi = p1 if hi is None else tuple(max(u, v) for u, v in zip(hi, p1))
    if lo is None:
        return a.get_actor_bounds(False)
    return (unreal.Vector((lo[0] + hi[0]) / 2.0, (lo[1] + hi[1]) / 2.0, (lo[2] + hi[2]) / 2.0),
            unreal.Vector((hi[0] - lo[0]) / 2.0, (hi[1] - lo[1]) / 2.0, (hi[2] - lo[2]) / 2.0))


MISURE_LETTO = {}             # lungo e largo (cm) del letto vero, misurati da metti_letto


def metti_letto(classe_letto, mondo, dove, yaw, nome):
    """Un letto vero (BP_Letto) dove i dati della chat 3D mettono il loro (centro 'dove', testa a +Y del pezzo girato
    di 'yaw'). Rende l'attore (o None)."""
    # (18/11 notte, Fra: "letti troppo nel muro") il nostro letto (BP_Letto) non ha l'origine nel mezzo, e' piu'
    # lungo di quello dei dati e ha il cuscino dalla parte -Y (nei dati la testa e' a +Y, contro il muro).
    # 1) Si prova girato di 180 (cuscino al muro) con il MEZZO del modello dove dicono i dati; ma dal letto si
    #    scende sempre dalla sua +X (AValdorsoLetto::TrasformaUscita, 110 cm): se li' c'e' un muro si tiene il
    #    verso dei dati (secondo controllo: nelle camere 1 e 5 e da Bruno si scenderebbe dentro il muro).
    # 2) Se e' piu' lungo dei 220 cm contati dalla chat 3D scivola verso i piedi, fin dove c'e' posto.
    # (18/11 sera) Le misure si prendono con il letto dritto (yaw 0) e poi lo si gira: cosi' vale anche per i letti messi
    # di sbieco (il quartiere del passo e' girato di 37 gradi, e li' la scatola del mondo sarebbe piu' grande del letto).
    a = attori.spawn_actor_from_class(classe_letto, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    if a:
        c0, e0 = ingombro_mesh(a)
        q0 = a.get_actor_location()
        fx, fy = c0.x - q0.x, c0.y - q0.y          # dal punto dell'attore al mezzo del modello, nel sistema del letto
        lungo_letto = 2.0 * e0.y
        MISURE_LETTO["lungo"], MISURE_LETTO["largo"] = max(2.0 * e0.x, 2.0 * e0.y), min(2.0 * e0.x, 2.0 * e0.y)
        if e0.x > e0.y:
            avviso("%s: il modello del letto e' lungo lungo la sua X (%.0f x %.0f): il verso potrebbe essere sbagliato"
                   % (nome, 2.0 * e0.x, 2.0 * e0.y))
            lungo_letto = 2.0 * e0.x

        def metti_girato(gradi, scivola=0.0, sx=0.0, sy_=0.0):
            r = math.radians(gradi)
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=gradi), False)
            a.set_actor_location(unreal.Vector(dove.x - (fx * math.cos(r) - fy * math.sin(r)) + sx * scivola,
                                               dove.y - (fx * math.sin(r) + fy * math.cos(r)) + sy_ * scivola, q0.z),
                                 False, False)

        def libero_verso(dx, dy, quanto):
            """Quanti cm liberi dal mezzo del letto in quella direzione (al massimo 'quanto'), a 100 cm da terra."""
            da = unreal.Vector(dove.x, dove.y, dove.z + 100.0)
            t = linea_colono(mondo, da, unreal.Vector(dove.x + dx * quanto, dove.y + dy * quanto, dove.z + 100.0), [a])
            return quanto if t is None else float(t[3])

        verso = yaw + 180.0
        metti_girato(verso)
        girato = True
        ga = math.radians(verso)
        if libero_verso(math.cos(ga), math.sin(ga), 150.0) < 150.0:
            # dalla parte dove si scende c'e' qualcosa: il verso dei dati
            verso = yaw
            metti_girato(verso)
            girato = False
            ga = math.radians(verso)
            if libero_verso(math.cos(ga), math.sin(ga), 150.0) < 150.0:
                avviso("%s: non c'e' posto per scendere ne' da una parte ne' dall'altra (da guardare)" % nome)
        ang = math.radians(yaw)
        tx, ty = -math.sin(ang), math.cos(ang)          # dove sta la testa nei dati (il muro), nel mondo
        in_piu = max(0.0, (lungo_letto - LETTO_CONTATO) / 2.0) + 3.0
        # (secondo controllo) nelle camere 4 e 5 il letto sta di traverso fra due muri: non oltre il posto che c'e'
        posto_ai_piedi = libero_verso(-tx, -ty, lungo_letto / 2.0 + 60.0) - lungo_letto / 2.0
        in_piu = max(0.0, min(in_piu, posto_ai_piedi - 2.0))
        posto_in_testa = libero_verso(tx, ty, lungo_letto / 2.0 + 60.0) - lungo_letto / 2.0
        if posto_in_testa + in_piu < 0.0:
            avviso("%s: il letto (%.0f cm) non ci sta: entra nel muro di %.0f cm (da dire alla chat 3D)"
                   % (nome, lungo_letto, -(posto_in_testa + in_piu)))
        metti_girato(verso, in_piu, -tx, -ty)
        scrivi("  %s: lungo %.0f cm, %s, verso i piedi di %.0f cm (posto: %.0f in testa, %.0f ai piedi)"
               % (nome, lungo_letto, "cuscino al muro" if girato else "verso dei dati (si scende dall'altra parte)",
                  in_piu, posto_in_testa, posto_ai_piedi))
    return a


def fai_locanda():
    global CARTELLA
    f = LOCANDE + "/Valdorso_locande.json"
    if not os.path.exists(f):
        avviso("locanda: manca %s" % f)
        return
    with open(f, "r", encoding="utf-8-sig") as g:
        dati = json.load(g)
    e = dati.get("edifici", {}).get("SM_Locanda_Livia")
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_panca = getattr(unreal, "ValdorsoPanca", None)
    if not e or classe_porta is None or classe_panca is None:
        avviso("locanda: mancano i dati di SM_Locanda_Livia o le classi C++ ValdorsoPorta / ValdorsoPanca")
        return
    letto = unreal.load_asset("/Game/Fab/Letto/BP_Letto")
    classe_letto = letto.generated_class() if letto else None
    mat = materiali()
    materiali_interni()
    nomi = {"SM_Locanda_Livia"}
    for ar in e["arredi"]:
        if ar.get("pezzo"):
            nomi.add(ar["pezzo"])
            if ar["pezzo"] in COPERCHI:
                nomi.add(COPERCHI[ar["pezzo"]][0])
        if ar.get("coperchio"):
            nomi.add(ar["coperchio"])
    # i pezzi che ci sono gia' (porte, bauli e scrittoio della caserma) non si reimportano: si usano quelli. Il modello
    # della locanda si reimporta sempre (la chat 3D lo ha cambiato il 17/11).
    gia = {}
    da_importare = []
    for n in sorted(nomi):
        m = None if n == "SM_Locanda_Livia" else unreal.load_asset("%s/%s" % (PEZZI, n))
        if isinstance(m, unreal.StaticMesh):
            gia[n] = m
        else:
            da_importare.append(n)
    vecchia = CARTELLA
    CARTELLA = LOCANDE
    try:
        pezzi = importa(da_importare, mat)
    finally:
        CARTELLA = vecchia
    pezzi.update(gia)
    if pezzi.get("SM_Locanda_Livia") is None:
        avviso("locanda: il modello SM_Locanda_Livia non c'e': niente")
        return
    sy = numero_specchio() or 1.0
    per_nome = tutti_per_nome()
    b = per_nome.get("Locanda_di_Bruno")
    cb = b.get_component_by_class(unreal.StaticMeshComponent) if b else None
    if cb is None:
        avviso("locanda: nel livello non c'e' 'Locanda_di_Bruno'")
        return

    def mia(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path("Valle/Villaggio/Locanda nuova")
        a.set_editor_property("tags", [unreal.Name(LOCANDA_NUOVA)])
        return a

    # 0. via le cose messe da un lancio di prima
    tolte = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(LOCANDA_NUOVA):
            attori.destroy_actor(a)
            tolte += 1
    if tolte:
        scrivi("tolte %d cose messe prima" % tolte)
    # 1. il modello nuovo sull'attore del villaggio (scala (1, sy, 1), come gli alloggi)
    m = pezzi["SM_Locanda_Livia"]
    b.modify()
    cb.set_editor_property("static_mesh", m)
    for i in range(len(m.get_editor_property("static_materials"))):
        cb.set_material(i, m.get_material(i))
    b.set_actor_scale3d(unreal.Vector(1.0, sy, 1.0))
    o = b.get_actor_location()
    yaw0 = b.get_actor_rotation().yaw
    # (18/11 notte, Fra: "e' ancora sollevata da terra") il pavimento stava a 15-45 cm sopra il prato. Si abbassa fin dove
    # il terreno lo permette: il punto piu' alto del prato sotto i muri, piu' 4 cm (piu' giu' il prato entrerebbe in sala).
    z_prima = o.z
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    fuori0 = re.findall(r"\d+(?:\.\d+)?", str(e.get("misure_cm", {}).get("fuori", "")))
    mx0, my0 = (float(fuori0[0]) / 2.0, float(fuori0[1]) / 2.0) if len(fuori0) >= 2 else (750.0, 500.0)
    quote = []
    for i in range(9):
        for j in range(7):
            w = al_mondo(o, yaw0, (-mx0 + 2.0 * mx0 * i / 8.0, -my0 + 2.0 * my0 * j / 6.0, 0.0))
            q = terreno(mondo, w.x, w.y, o.z)
            if q is not None:
                quote.append(q)
    if len(quote) >= 40:
        nuova_z = max(quote) + 4.0
        scrivi("terreno sotto la locanda: da %.0f a %.0f; pavimento da %.0f a %.0f (%+.0f cm)"
               % (min(quote), max(quote), o.z, nuova_z, nuova_z - o.z))
        if abs(nuova_z - o.z) >= 80.0:
            avviso("locanda: il terreno e' a %+.0f cm dal pavimento, troppo: non la sposto (da guardare)" % (nuova_z - o.z))
        elif abs(nuova_z - o.z) > 1.0:
            if nuova_z - o.z < -20.0:
                avviso("locanda: scende di %.0f cm: guardare che la piazza davanti alla porta non resti piu' alta della soglia"
                       % (o.z - nuova_z))
            b.set_actor_location(unreal.Vector(o.x, o.y, nuova_z), False, False)
            o = b.get_actor_location()
            # (secondo controllo) i gradini davanti alla porta erano misurati sul pavimento di prima: si tolgono, e
            # "Mura: 7" li rifa' dopo il collaudo
            sg = e.get("ingresso", {}).get("centro_soglia_cm", [-150, -500, 0])
            ws = al_mondo(o, yaw0, sg)
            for g in attori.get_all_level_actors():
                if g and g.actor_has_tag(GRADINI):
                    pg = g.get_actor_location()
                    if math.hypot(pg.x - ws.x, pg.y - ws.y) < 300.0:
                        scrivi("tolto %s (era per il pavimento di prima)" % g.get_actor_label())
                        attori.destroy_actor(g)
    else:
        avviso("locanda: non riesco a misurare il terreno sotto (%d punti): resta alla quota di prima" % len(quote))
    scrivi("Locanda_di_Bruno: modello nuovo SM_Locanda_Livia a (%.0f, %.0f, %.0f), yaw %.0f" % (o.x, o.y, o.z, yaw0))
    # 1b. (18/11, Fra: "locanda sollevata") il terreno scende verso est piu' del metro di fondazione del modello: sotto
    # ci va uno zoccolo di pietra largo come l'edificio, che scende altri 4 metri (sotto terra non si vede)
    cubo = unreal.load_asset("/Engine/BasicShapes/Cube")
    # (secondo controllo) largo come i MURI, non come l'ingombro del modello (che comprende le gronde: 790 x 550 contro
    # 750 x 500): "fuori": "1500 x 1000", con l'origine al centro. La z e' il fondo della fondazione.
    ing_p = dati.get("pezzi", {}).get("SM_Locanda_Livia", {}).get("ingombro_cm", {})
    fuori = re.findall(r"\d+(?:\.\d+)?", str(e.get("misure_cm", {}).get("fuori", "")))
    mx, my = (float(fuori[0]) / 2.0, float(fuori[1]) / 2.0) if len(fuori) >= 2 else (750.0, 500.0)
    ix, iy, iz = [-mx, mx], [-my, my], ing_p.get("z", [-100, 1328])
    if ZOCCOLO_SERVE and cubo is not None:
        # (18/11 notte, dalla foto di Fra) la fondazione del modello e' piu' stretta dei muri: sotto il filo dei muri si
        # vedeva il vuoto. Lo zoccolo parte quindi da 1 cm sotto il pavimento (non dal fondo della fondazione) e sporge
        # 3 cm dai muri, come un basamento.
        ix, iy = [ix[0] - 3.0, ix[1] + 3.0], [iy[0] - 3.0, iy[1] + 3.0]
        centro = ((ix[0] + ix[1]) / 2.0, (iy[0] + iy[1]) / 2.0, -1.0 - ZOCCOLO_FONDO / 2.0)
        zc = attori.spawn_actor_from_object(cubo, al_mondo(o, yaw0, centro), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0))
        if zc:
            zc.set_actor_scale3d(unreal.Vector((ix[1] - ix[0]) / 100.0, (iy[1] - iy[0]) / 100.0, ZOCCOLO_FONDO / 100.0))
            pietra = mat.get("Pietra") or mat.get("Muro")
            if pietra is not None:
                zc.get_component_by_class(unreal.StaticMeshComponent).set_material(0, pietra)
            mia(zc, "Locanda_di_Bruno zoccolo")
            scrivi("zoccolo di pietra sotto la locanda: da 1 a %.0f cm sotto il pavimento, 3 cm fuori dai muri" % (1.0 + ZOCCOLO_FONDO))
    # 2. le cose vecchie dentro si spengono
    # (secondo controllo) i letti e le panche vecchi si tolgono del tutto, come negli alloggi: spenti resterebbero nel
    # livello, e le giornate dei PNG (giornate_vive.py) li sceglierebbero ancora come panca e letto piu' vicini
    spente = 0
    via = 0
    for a in attori.get_all_level_actors():
        if not a or a.actor_has_tag(LOCANDA_NUOVA):
            continue
        n = a.get_actor_label()
        if n in ("Locanda_di_Bruno letto", "Locanda_di_Bruno panca"):
            attori.destroy_actor(a)
            via += 1
        elif n in LOCANDA_VECCHIE and not a.actor_has_tag(MAI):
            spegni(a, True)
            spente += 1
    scrivi("cose vecchie della locanda: %d letti e panche tolti, %d spente (fase 99)" % (via, spente))
    # 3. la porta d'ingresso: la stessa di prima, sulla soglia nuova, larga e alta come il vano
    porta = per_nome.get("Locanda_di_Bruno porta")
    ing = e.get("ingresso", {})
    soglia = ing.get("centro_soglia_cm", [-150, -500, 0])
    if porta is not None:
        porta.modify()
        # nel mezzo del muro (il muro va da y -500 a -440): la soglia dei dati e' sul filo di fuori
        dove = al_mondo(o, yaw0, (soglia[0], soglia[1] + 30.0, soglia[2]))
        porta.set_actor_location(dove, False, False)
        # (secondo controllo) non si scala l'attore (con l'anta che gira si storcerebbe): si allarga l'anta e si sposta
        # la cerniera. Di serie: cerniera a (0, -50, 0), anta cubo 100 x 6 x 210 con il centro a (0, 50, 105).
        largo = float(ing.get("larghezza_cm", 140))
        alto = float(ing.get("altezza_cm", 240))
        porta.set_actor_scale3d(unreal.Vector(1.0, 1.0, 1.0))
        cerniera = porta.get_editor_property("cerniera")
        anta = porta.get_editor_property("anta")
        cerniera.modify()
        anta.modify()
        cerniera.set_relative_location(unreal.Vector(0.0, -largo / 2.0, 0.0), False, False)
        anta.set_relative_scale3d(unreal.Vector(0.06, largo / 100.0, alto / 100.0))
        anta.set_relative_location(unreal.Vector(0.0, largo / 2.0, alto / 2.0), False, False)
        scrivi("porta d'ingresso sulla soglia nuova (%.0f, %.0f), %s x %s cm" % (dove.x, dove.y, ing.get("larghezza_cm", 140),
                                                                              ing.get("altezza_cm", 240)))
    else:
        avviso("locanda: non trovo 'Locanda_di_Bruno porta'")
    # 4. gli arredi dai dati
    conti = {}
    letti_messi = []
    bauli_messi = []
    for ar in e["arredi"]:
        ruolo = ar.get("ruolo")
        nome = "Locanda_di_Bruno %s" % ar["nome"]
        dove = al_mondo(o, yaw0, ar["posizione_cm"])
        yaw = yaw0 + float(ar.get("yaw", 0))
        a = None
        coperchio_messo = None
        try:
            if ruolo == "porta":
                if ar["nome"] == "porta_ingresso":
                    continue          # resta la porta di prima (vedi 3)
                mp = pezzi.get(ar.get("pezzo"))
                if mp is None:
                    avviso("%s: manca il modello %s" % (nome, ar.get("pezzo")))
                    continue
                num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(ar.get("apre", "")))
                verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
                # (20/11, v0.2.7.1) le cinque camere hanno la chiave (ValdorsoLocanda.h: Bruno la da' per una notte)
                cam = re.match(r"porta_camera_(\d+)$", str(ar["nome"]))
                chiave_camera = "Chiave_Camera_%d" % int(cam.group(1)) if cam and 1 <= int(cam.group(1)) <= 5 else None
                a = porta_vera(classe_porta, mp, dove, yaw, verso, chiave_camera, nome, sy)
                if chiave_camera and a is not None:
                    conti["porte a chiave"] = conti.get("porte a chiave", 0) + 1
                    # da dentro si esce sempre: il punto della stanza e' il suo letto (dai dati)
                    letto_c = next((x for x in e["arredi"] if x.get("nome") == "letto_camera_%d" % int(cam.group(1))), None)
                    if letto_c is not None:
                        try:
                            a.set_editor_property("punto_dentro", al_mondo(o, yaw0, letto_c["posizione_cm"]))
                        except Exception:  # noqa: BLE001
                            avviso("%s: manca PuntoDentro nel C++ (compila e rilancia): da dentro servirebbe la chiave" % nome)
                    else:
                        avviso("%s: non trovo il suo letto nei dati: da dentro servirebbe la chiave" % nome)
            elif ruolo == "letto":
                if classe_letto is None:
                    avviso("manca /Game/Fab/Letto/BP_Letto: niente letti")
                    continue
                a = metti_letto(classe_letto, mondo, dove, yaw, nome)
            elif ar.get("pezzo"):
                mp = pezzi.get(ar["pezzo"])
                if mp is None:
                    avviso("%s: manca il modello %s" % (nome, ar["pezzo"]))
                    continue
                a = metti_mesh(mp, dove, yaw, nome, sy)
                cop = COPERCHI.get(ar["pezzo"])
                if cop is None and ar.get("coperchio"):
                    # (secondo controllo) dove sta il coperchio sulla cassa lo dicono i dati del pezzo
                    su = dati.get("pezzi", {}).get(ar["coperchio"], {}).get("posizione_sulla_cassa_cm", [0.0, 0.0, 0.0])
                    cop = (ar["coperchio"], (float(su[0]), float(su[1]), float(su[2])))
                if a and cop and pezzi.get(cop[0]):
                    c2 = metti_mesh(pezzi[cop[0]], al_mondo(dove, yaw, cop[1]), yaw, nome + " coperchio", sy)
                    if c2:
                        mia(c2, nome + " coperchio")
                        coperchio_messo = c2
            else:
                conti["solo il posto (%s)" % ruolo] = conti.get("solo il posto (%s)" % ruolo, 0) + 1
                continue
        except Exception as ex:  # noqa: BLE001
            avviso("%s (%s): %s" % (nome, ruolo, ex))
            if a is not None:
                try:
                    attori.destroy_actor(a)
                except Exception:  # noqa: BLE001
                    pass
            continue
        if a is None:
            avviso("non riesco a mettere %s" % nome)
            continue
        mia(a, nome)
        conti[ruolo] = conti.get(ruolo, 0) + 1
        if ruolo == "letto":
            letti_messi.append(a)
        elif ruolo == "baule":
            bauli_messi.append((a, coperchio_messo))
    # 4b. (18/11 notte, Fra: "letti e bauli troppo attaccati") il nostro letto vero (BP_Letto) e' piu' grande di quello dei
    # dati: dove un baule entra nel letto si sposta quanto basta (piu' 6 cm), dal lato dove deve muoversi di meno
    scostati = 0
    for cassa, cop in bauli_messi:
        try:
            co, ce = ingombro_mesh(cassa)
            for lt in letti_messi:
                lo, le = ingombro_mesh(lt)
                if abs(co.z - lo.z) > 150.0:
                    continue
                px = (ce.x + le.x) - abs(co.x - lo.x)
                py = (ce.y + le.y) - abs(co.y - lo.y)
                if px <= -6.0 or py <= -6.0:
                    continue          # gia' staccati di almeno 6 cm
                if min(px, py) > 80.0:
                    avviso("%s e' tutto dentro un letto (%.0f cm): lo lascio, da guardare" % (cassa.get_actor_label(), min(px, py)))
                    continue
                if px < py:
                    sposta = unreal.Vector((px + 6.0) * (1.0 if co.x >= lo.x else -1.0), 0.0, 0.0)
                else:
                    sposta = unreal.Vector(0.0, (py + 6.0) * (1.0 if co.y >= lo.y else -1.0), 0.0)
                for pezzo in (cassa, cop):
                    if pezzo is not None:
                        q = pezzo.get_actor_location()
                        pezzo.set_actor_location(unreal.Vector(q.x + sposta.x, q.y + sposta.y, q.z), False, False)
                scostati += 1
                scrivi("  %s staccato dal letto di (%+.0f, %+.0f) cm" % (cassa.get_actor_label(), sposta.x, sposta.y))
                break
        except Exception as ex:  # noqa: BLE001
            avviso("baule e letto: %s" % ex)
    if scostati:
        scrivi("bauli staccati dai letti: %d" % scostati)
    # 5. la sala: i tavoli e le panche.
    # (18/11, Fra: "tavoli piu' piccoli, sembra troppo ingombrante") il tavolo si stringe a 140 x 70 in pianta (alto come
    # prima), la panca si accorcia a 140 e si avvicina (a 65 dal centro del tavolo invece di 85), e la fila davanti
    # all'ingresso sta 10 cm piu' verso il fondo (nei dati): davanti alla porta restano piu' di 150 cm liberi.
    tavolo = unreal.load_asset(LOCANDA_TAVOLO)
    sala = e.get("sala_arredi", {})
    misure_tavolo = sala.get("tavolo_cm") or [TAVOLO_LARGO, TAVOLO_LUNGO]
    tavolo_largo, tavolo_lungo = float(min(misure_tavolo)), float(max(misure_tavolo))
    panca_dal_tavolo = float(sala.get("panche_a_cm", PANCA_DAL_TAVOLO))
    for t in sala.get("tavoli", []):
        yaw = yaw0 + float(t.get("yaw", 0))
        # (18/11 notte) la chat 3D ha rifatto i dati con queste misure (fila davanti all'ingresso gia' a y -200): i centri
        # si prendono dai dati cosi' come sono
        ct = list(t["centro_cm"])
        dove = al_mondo(o, yaw0, ct)
        if isinstance(tavolo, unreal.StaticMesh):
            bb = tavolo.get_bounding_box()
            lx, ly = max(bb.max.x - bb.min.x, 1.0), max(bb.max.y - bb.min.y, 1.0)
            # il lato lungo del tavolo corre lungo le panche (Y): se il modello e' lungo in X si gira di 90
            gira_tavolo = 90.0 if lx > ly else 0.0
            lungo, corto = max(lx, ly), min(lx, ly)
            s_lungo, s_corto = min(1.0, tavolo_lungo / lungo), min(1.0, tavolo_largo / corto)
            scala = unreal.Vector(s_lungo, s_corto, 1.0) if lx > ly else unreal.Vector(s_corto, s_lungo, 1.0)
            cx, cy = (bb.min.x + bb.max.x) / 2.0 * scala.x, (bb.min.y + bb.max.y) / 2.0 * scala.y
            a = attori.spawn_actor_from_object(tavolo, al_mondo(dove, yaw + gira_tavolo, (-cx, -cy, -bb.min.z)),
                                               unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + gira_tavolo))
            if a:
                a.set_actor_scale3d(scala)
                mia(a, "Locanda_di_Bruno %s" % t["nome"])
                conti["tavolo"] = conti.get("tavolo", 0) + 1
                if conti["tavolo"] == 1:
                    scrivi("tavolo: il modello e' %.0f x %.0f cm, messo a %.0f x %.0f" % (lx, ly, lx * scala.x, ly * scala.y))
        for pa in t.get("panche", []):
            # (secondo controllo) chi siede guarda il tavolo: il davanti della panca e' la sua +X, quindi quella a est si gira
            dxp, dyp = pa["centro_cm"][0] - t["centro_cm"][0], pa["centro_cm"][1] - t["centro_cm"][1]
            if abs(dxp) < abs(dyp):
                # (secondo controllo) una panca in testa al tavolo (oggi non ce ne sono): resta dove dicono i dati
                avviso("locanda: la panca %s di %s non e' sul lato lungo: la lascio dove dicono i dati" % (pa.get("lato", ""), t["nome"]))
                a = attori.spawn_actor_from_class(classe_panca, al_mondo(o, yaw0, pa["centro_cm"]),
                                                  unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + float(pa.get("yaw", 0))))
                if a:
                    mia(a, "Locanda_di_Bruno %s panca %s" % (t["nome"], pa.get("lato", "")))
                    conti["panca"] = conti.get("panca", 0) + 1
                continue
            est = dxp > 0
            gira = 180.0 if est else 0.0
            cp = (ct[0] + (panca_dal_tavolo if est else -panca_dal_tavolo), ct[1], pa["centro_cm"][2])
            a = attori.spawn_actor_from_class(classe_panca, al_mondo(o, yaw0, cp),
                                              unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + gira))
            if a:
                a.set_actor_scale3d(unreal.Vector(1.0, tavolo_lungo / 180.0, 1.0))
                if "Trave" in mat:
                    for comp in a.get_components_by_class(unreal.StaticMeshComponent):
                        comp.set_material(0, mat["Trave"])
                mia(a, "Locanda_di_Bruno %s panca %s" % (t["nome"], pa.get("lato", "")))
                conti["panca"] = conti.get("panca", 0) + 1
    if not isinstance(tavolo, unreal.StaticMesh):
        avviso("locanda: manca %s: la sala ha le panche ma non i tavoli" % LOCANDA_TAVOLO)
    # 6. il baule del colono al posto nuovo (con i suoi pezzi, che lo seguono)
    baule = per_nome.get("Il baule del colono")
    bc = sala.get("baule_colono", {}).get("cm")
    if baule is not None and bc:
        prima = baule.get_actor_location()
        nuovo_posto = al_mondo(o, yaw0, (bc[0], bc[1] - 5.0, 0.0))
        # (secondo controllo) in z si muove solo di quanto e' scesa la locanda: il baule sta a 40 cm dal pavimento
        # (crea_volti.py), non a 0
        dx, dy, dz = nuovo_posto.x - prima.x, nuovo_posto.y - prima.y, o.z - z_prima
        if abs(dx) > 1.0 or abs(dy) > 1.0 or abs(dz) > 1.0:
            mossi = 0
            for a in attori.get_all_level_actors():
                if a and a.get_actor_label().startswith("Il baule del colono"):
                    q = a.get_actor_location()
                    a.modify()
                    a.set_actor_location(unreal.Vector(q.x + dx, q.y + dy, q.z + dz), False, False)
                    mossi += 1
            scrivi("baule del colono spostato di (%+.0f, %+.0f) cm, con %d pezzi" % (dx, dy, mossi - 1))
    scrivi("messi: " + ", ".join("%s %d" % (k, conti[k]) for k in sorted(conti)))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. ORA, in questo ordine: 'PNG: metti Gaspare... Bruno...', 'Volti: ...', 'Gatto della locanda', "
           "'Rete', 'PNG: panche, letti e porte', 'Per Claude: collauda i passaggi', e alla fine 'Mura: 7' (i gradini).")


# ---------------------------------------------------------------------------------------------------------------------
# (18/11 sera, v0.2.7) IL POSTO DI GUARDIA DEL PASSO PER LA GUARDIA REALE (deciso da Fra il 18/11; pezzi della chat 3D,
# Valdorso-passo-guardia-reale-18-11.zip in V:/Texture/valdorso/passo). Voce "Mura: 11".
#   - il portale di pietra (SM_Passo_Portale) prende il posto del portale di legno SULLO STESSO ATTORE "Porta del passo"
#     (cosi' gli script delle persone, che lo cercano per nome, continuano a valere);
#   - la GRATA al posto della sbarra (Fra, 18/11; come nelle Cronache): AValdorsoGrata, alzata dall'alba al tramonto;
#     la leva ha un lucchetto con una chiave che i coloni non hanno (Chiave_Passo): la muovono solo le guardie del Re;
#   - muri merlati, torretta di vedetta, quartiere (corpo di guardia e alloggio della capitana) con porte, letti, tavolo,
#     baule, scrittoio e sedia; braciere, panche, rastrelliera, lanterne;
#   - le cose di prima (palizzata, torre, casermetta, fuoco, lanterne, brande) si SPENGONO (fase 99), non si cancellano;
#   - la stalla del mulo e le botti si spostano a ovest della strada.
# Si puo' rilanciare: toglie e rimette le sue cose (etichetta PASSO_REALE).
PASSO = "V:/Texture/valdorso/passo"
PASSO_DATI = "Valdorso_passo_guardia_reale.json"
PASSO_REALE = "ValdorsoPassoReale"
PASSO_CARTELLA = "Valle/Passo/Guardia Reale"
PASSO_PORTA = "Porta del passo"
PASSO_VECCHIE = ("Palizzata del passo 1", "Palizzata del passo 2", "Torre_del_passo", "Torre_del_passo porta",
                 "Torre_del_passo scala", "Scala ~ Torre_del_passo porta", "Casermetta_della_Guardia",
                 "Casermetta_della_Guardia porta", "Scala ~ Casermetta_della_Guardia porta", "Campo della Guardia",
                 "Luce del fuoco della Guardia", "Lanterne del passo")
PASSO_VECCHIE_INIZI = ("Luce lanterna del passo", "Gradino ~ Torre_del_passo", "Gradino ~ Casermetta_della_Guardia")
PASSO_VIA = ("Branda della Guardia", "Panca della Guardia")     # queste si tolgono (vedi fai_passo, passo 2)
PASSO_ORA_MATTINA = 6.0        # la grata si alza
PASSO_ORA_SERA = 20.0          # e si abbassa ("aperto dall'alba al tramonto", la bacheca)
PASSO_STALLA = (1700.0, -750.0)                 # lungo, traverso (cm): dove va la stalla del mulo
PASSO_STALLA_GIRA = 180.0                       # la stalla si gira: il lato aperto verso la strada, non verso la roccia
# dietro la stalla (a ovest), non davanti al suo lato aperto; sono cinque (villaggio.py, guardia())
PASSO_BOTTI = ((1560.0, -1000.0), (1660.0, -1030.0), (1760.0, -1000.0), (1860.0, -1030.0), (1960.0, -1000.0))
PASSO_D = (-0.80105, -0.59860)                  # lungo il passo, verso la valle (villaggio.py, guardia())
PASSO_N = (0.59860, -0.80105)                   # di traverso


def luce_calda(dove, nome, intensita, raggio):
    l = attori.spawn_actor_from_class(unreal.PointLight, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    if l is None:
        return None
    lc = l.get_component_by_class(unreal.PointLightComponent)
    lc.set_mobility(unreal.ComponentMobility.MOVABLE)
    try:
        lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    except Exception:  # noqa: BLE001
        pass
    lc.set_intensity(intensita)
    lc.set_attenuation_radius(raggio)
    lc.set_light_color(unreal.LinearColor(LUCE_COLORE[0], LUCE_COLORE[1], LUCE_COLORE[2], 1.0))
    lc.set_cast_shadows(False)
    l.set_actor_label(nome)
    return l


def fai_passo():
    global CARTELLA
    f = PASSO + "/" + PASSO_DATI
    if not os.path.exists(f):
        avviso("passo: manca %s" % f)
        return
    with open(f, "r", encoding="utf-8-sig") as g:
        dati = json.load(g)
    pz = dati["pezzi"]
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_grata = getattr(unreal, "ValdorsoGrata", None)
    classe_leva = getattr(unreal, "ValdorsoLeva", None)
    classe_panca = getattr(unreal, "ValdorsoPanca", None)
    if classe_porta is None or classe_grata is None or classe_leva is None:
        avviso("passo: mancano le classi del C++ (ValdorsoPorta, ValdorsoGrata, ValdorsoLeva): compila")
        return
    letto = unreal.load_asset("/Game/Fab/Letto/BP_Letto")
    classe_letto = letto.generated_class() if letto else None
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    per_nome = tutti_per_nome()
    porta = per_nome.get(PASSO_PORTA)
    cporta = porta.get_component_by_class(unreal.StaticMeshComponent) if porta else None
    if cporta is None:
        avviso("passo: nel livello non c'e' '%s' (sei in L_Valle?)" % PASSO_PORTA)
        return
    mat = materiali()
    materiali_interni()
    # i pezzi del passo si reimportano sempre; quelli del kit che ci sono gia' (porte, baule, scrittoio, sedia, lanterna,
    # leva) si usano cosi' come sono
    del_passo = sorted(n for n in pz if n.startswith("SM_Passo_"))
    vecchia = CARTELLA
    CARTELLA = PASSO
    try:
        pezzi = importa(del_passo, mat)
    finally:
        CARTELLA = vecchia
    for n in ("SM_Porta_Esterna", "SM_Porta_Camera", "SM_Baule_Grande", "SM_Baule_Grande_Coperchio", "SM_Scrittoio",
              "SM_Sedia", "SM_Lanterna_Muro", "SM_Leva"):
        m = unreal.load_asset("%s/%s" % (PEZZI, n))
        if isinstance(m, unreal.StaticMesh):
            pezzi[n] = m
        else:
            avviso("passo: manca il pezzo %s (lo mette 'Mura: 10' o 'Mura: 5'): quella cosa si salta" % n)
    if any(pezzi.get(n) is None for n in ("SM_Passo_Portale", "SM_Passo_Grata")):
        avviso("passo: mancano il portale o la grata: niente")
        return
    sy = numero_specchio() or 1.0
    conti = {}

    def mio(a, nome, fase=None):
        a.set_actor_label(nome)
        a.set_folder_path(PASSO_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(PASSO_REALE)] + ([unreal.Name(fase)] if fase else []))
        return a

    def v(p):
        return unreal.Vector(float(p[0]), float(p[1]), float(p[2]))

    def pezzo_intero(nome_pezzo, etichetta):
        d = pz.get(nome_pezzo, {})
        m = pezzi.get(nome_pezzo)
        if m is None or "origine_mondo_cm" not in d:
            avviso("passo: %s non messo (manca il modello o l'origine)" % nome_pezzo)
            return None
        a = metti_mesh(m, v(d["origine_mondo_cm"]), float(d["yaw"]), etichetta, sy)
        if a:
            mio(a, etichetta)
            conti["pezzi grandi"] = conti.get("pezzi grandi", 0) + 1
        return a

    # 0. via le cose messe da un lancio di prima
    tolte = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(PASSO_REALE):
            attori.destroy_actor(a)
            tolte += 1
    if tolte:
        scrivi("tolte %d cose messe prima" % tolte)

    # 1. il portale sull'attore di sempre
    dp = pz["SM_Passo_Portale"]
    o_dati = v(dp["origine_mondo_cm"])
    o_ora = porta.get_actor_location()
    scarto = math.hypot(o_ora.x - o_dati.x, o_ora.y - o_dati.y)
    if scarto > 50.0 or abs(o_ora.z - o_dati.z) > 50.0:
        avviso("passo: '%s' e' a %.0f cm (e %.0f in altezza) dall'origine dei dati: i pezzi nuovi non combacerebbero. Niente."
               % (PASSO_PORTA, scarto, o_ora.z - o_dati.z))
        return
    porta.modify()
    cporta.modify()
    cporta.set_editor_property("static_mesh", pezzi["SM_Passo_Portale"])
    for i in range(cporta.get_num_materials()):
        cporta.set_material(i, pezzi["SM_Passo_Portale"].get_material(i))
    porta.set_actor_location(o_dati, False, False)
    porta.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(dp["yaw"])), False)
    porta.set_actor_scale3d(unreal.Vector(1.0, sy, 1.0))
    scrivi("'%s': ora e' SM_Passo_Portale, a (%.0f, %.0f, %.0f), yaw %.2f (era a %.1f cm da li')"
           % (PASSO_PORTA, o_dati.x, o_dati.y, o_dati.z, float(dp["yaw"]), scarto))

    # 2. le cose di prima si spengono (fase 99: nel gioco spariscono, con la collisione)
    spente = []
    tolte_vecchie = []
    for a in attori.get_all_level_actors():
        if not a or a.actor_has_tag(PASSO_REALE):
            continue
        n = a.get_actor_label()
        if n.startswith(PASSO_VIA):
            # (secondo controllo) le brande e la panca di prima si TOLGONO: spente resterebbero scelte dagli abitanti
            # per dormire e sedersi (giornate_vive.py), come i letti vecchi della locanda
            attori.destroy_actor(a)
            tolte_vecchie.append(n)
            continue
        if n in PASSO_VECCHIE or n.startswith(PASSO_VECCHIE_INIZI):
            spegni(a, True)
            try:
                a.set_editor_property("enable_auto_lod_generation", False)
            except Exception:  # noqa: BLE001
                pass
            # (18/11 sera, foto di Fra) la scala a pioli della torre di prima restava in vista nell'editor: non e' fatta
            # di modelli normali. Si nascondono tutti i pezzi che si vedono, non solo i modelli
            for pc in a.get_components_by_class(unreal.PrimitiveComponent):
                try:
                    pc.modify()
                    pc.set_visibility(False, True)
                    pc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
                except Exception:  # noqa: BLE001
                    pass
            for lc in a.get_components_by_class(unreal.LightComponent):
                lc.modify()
                lc.set_visibility(False, True)
            spente.append(n)
    scrivi("cose di prima spente (%d): %s" % (len(spente), ", ".join(sorted(spente)) or "nessuna"))
    if tolte_vecchie:
        scrivi("brande e panca di prima tolte: %s" % ", ".join(sorted(tolte_vecchie)))
    mancano = [n for n in PASSO_VECCHIE if n not in spente]
    if mancano:
        scrivi("  (non trovate, forse gia' tolte: %s)" % ", ".join(mancano))

    # 3. muri, torretta, quartiere
    pezzo_intero("SM_Passo_Muro_Ovest", "Passo ~ muro ovest")
    pezzo_intero("SM_Passo_Muro_Est", "Passo ~ muro est")
    pezzo_intero("SM_Passo_Torretta", "Passo ~ torretta di vedetta")
    pezzo_intero("SM_Passo_Quartiere", "Passo ~ quartiere della Guardia Reale")

    # 4. la grata (al posto della sbarra) e la sua leva
    gr = dp.get("grata", {})
    grata = None
    try:
        ch = gr["chiusa"]
        # come nelle mura: la grata del C++ sta nel piano Y-Z, quindi l'attore e' girato di 90 gradi e il modello di -90
        grata = attori.spawn_actor_from_class(classe_grata, v(ch["mondo_cm"]),
                                              unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(ch["yaw_mondo"]) + 90.0))
        if grata:
            grata.set_editor_property("modello", pezzi["SM_Passo_Grata"])
            grata.set_editor_property("larghezza", 520.0)
            grata.set_editor_property("altezza", 595.0)
            grata.set_editor_property("corsa", float(gr.get("corsa_cm", 595)))
            grata.set_editor_property("giorno_e_notte", True)
            grata.set_editor_property("ora_mattina", PASSO_ORA_MATTINA)
            grata.set_editor_property("ora_sera", PASSO_ORA_SERA)
            mesh_su(grata.get_editor_property("ferro"), pezzi["SM_Passo_Grata"], sy, -90.0)
            mio(grata, "Passo ~ grata del portale")
            conti["grata"] = 1
    except Exception as ex:  # noqa: BLE001
        avviso("passo: la grata: %s" % ex)
    lv = gr.get("leva", {}).get("perno")
    if grata and lv and pezzi.get("SM_Leva"):
        try:
            # (30/11, foto di Fra) tirata, l'asta entrava nella torre: col modello specchiato (scala Y -1) il verso della
            # rotazione era al contrario di quello della chat 3D ("si tira verso la valle"). Attore girato di 180 gradi in
            # piu' e modello di 180 in meno: si vede uguale, ma l'asta gira dall'altra parte.
            leva = attori.spawn_actor_from_class(classe_leva, v(lv["mondo_cm"]),
                                                 unreal.Rotator(roll=0.0, pitch=0.0, yaw=float(lv["yaw_mondo"]) + 270.0))
            if leva:
                leva.set_editor_property("grata", grata)
                # il lucchetto: una chiave che nessun colono ha (la grata la muovono le guardie del Re, con l'ora)
                leva.set_editor_property("chiave", unreal.Name("Chiave_Passo"))
                leva.get_editor_property("perno").set_relative_location(unreal.Vector(0.0, 0.0, 0.0), False, False)
                mesh_su(leva.get_editor_property("asta"), pezzi["SM_Leva"], sy, 90.0)
                base = leva.get_editor_property("base")
                base.set_relative_location(unreal.Vector(0.0, 0.0, -25.0), False, False)
                base.set_relative_scale3d(unreal.Vector(0.4, 0.3, 0.5))
                base.set_visibility(False, True)
                mio(leva, "Passo ~ leva della grata")
                conti["leva"] = 1
        except Exception as ex:  # noqa: BLE001
            avviso("passo: la leva: %s" % ex)

    # 5. le lanterne di ferro con la loro luce, e le luci dentro la torretta
    lanterna = pezzi.get("SM_Lanterna_Muro")
    for j, lt in enumerate(dati.get("lanterne_SM_Lanterna_Muro", [])):
        if lanterna is None:
            break
        a = metti_mesh(lanterna, v(lt["mondo_cm"]), float(lt["yaw_mondo"]), "Passo ~ lanterna %d" % (j + 1), sy)
        if a is None:
            continue
        mio(a, "Passo ~ lanterna %d" % (j + 1))
        try:
            a.get_component_by_class(unreal.StaticMeshComponent).set_collision_profile_name("NoCollision")
        except Exception:  # noqa: BLE001
            pass
        conti["lanterne"] = conti.get("lanterne", 0) + 1
        if LANTERNE_CON_LUCE and lt.get("luce"):
            l = luce_calda(v(lt["luce"]["mondo_cm"]), "Passo ~ luce lanterna %d" % (j + 1), LUCE_INTENSITA, LUCE_RAGGIO_FUORI)
            if l:
                mio(l, "Passo ~ luce lanterna %d" % (j + 1))
    for j, ld in enumerate(pz.get("SM_Passo_Torretta", {}).get("luci_dentro", [])):
        l = luce_calda(v(ld["mondo_cm"]), "Passo ~ luce della torretta %d" % (j + 1), LUCE_INTENSITA, LUCE_RAGGIO_DENTRO)
        if l:
            mio(l, "Passo ~ luce della torretta %d" % (j + 1))

    # 6. il cortile: braciere (con il suo fuoco), panche, rastrelliera
    for nome_pezzo, etichetta in (("SM_Passo_Braciere", "Passo ~ braciere"), ("SM_Passo_Panca", "Passo ~ panca"),
                                  ("SM_Passo_Rastrelliera", "Passo ~ rastrelliera"),
                                  # (19/11) il banco da campo di Livia: registro dei turni e cassetta del soldo
                                  ("SM_Passo_Banco_Livia", "Passo ~ banco di Livia")):
        m = pezzi.get(nome_pezzo)
        for j, ps in enumerate(pz.get(nome_pezzo, {}).get("posa", [])):
            if m is None:
                break
            nome = etichetta if len(pz[nome_pezzo]["posa"]) == 1 else "%s %d" % (etichetta, j + 1)
            a = metti_mesh(m, v(ps["origine_mondo_cm"]), float(ps["yaw"]), nome, sy)
            if a:
                mio(a, nome)
                conti["arredi del cortile"] = conti.get("arredi del cortile", 0) + 1
            # (18/11 sera) i posti a sedere delle panche di pietra (dati della chat 3D): sopra il modello va una panca del
            # C++ (AValdorsoPanca) che non si vede, con i posti dei dati. La panca del C++ e' lunga lungo la sua Y e ci si
            # siede guardando la sua +X; quella di pietra e' lunga lungo la sua X.
            posti = ps.get("posti") or []
            if a and posti and classe_panca is not None:
                try:
                    guarda = float(posti[0]["yaw_mondo"])
                    pa = attori.spawn_actor_from_class(classe_panca, v(ps["origine_mondo_cm"]),
                                                       unreal.Rotator(roll=0.0, pitch=0.0, yaw=guarda))
                    if pa:
                        # dove sta ogni posto lungo la Y della panca del C++ (dal suo centro)
                        rg = math.radians(guarda)
                        yx, yy = -math.sin(rg), math.cos(rg)
                        o_p = ps["origine_mondo_cm"]
                        lungo_y = sorted((float(q["mondo_cm"][0]) - o_p[0]) * yx + (float(q["mondo_cm"][1]) - o_p[1]) * yy
                                         for q in posti)
                        pa.set_editor_property("posti", lungo_y)
                        for comp in pa.get_components_by_class(unreal.StaticMeshComponent):
                            comp.set_visibility(False, True)
                        mio(pa, nome + " (posti a sedere)")
                        conti["panche da sedersi"] = conti.get("panche da sedersi", 0) + 1
                except Exception as ex:  # noqa: BLE001
                    avviso("passo: i posti di %s: %s" % (nome, ex))
    fuoco = pz.get("SM_Passo_Braciere", {}).get("luce")
    if fuoco:
        l = luce_calda(v(fuoco["mondo_cm"]), "Passo ~ fuoco del braciere", LUCE_INTENSITA * 4.0, 1100.0)
        if l:
            mio(l, "Passo ~ fuoco del braciere")

    # 7. le porte della torretta e del quartiere, e gli arredi del quartiere
    def porta_dai_dati(d, nome, chiave):
        m = pezzi.get(str(d.get("pezzo")))
        if m is None:
            avviso("passo: %s: manca il modello %s" % (nome, d.get("pezzo")))
            return
        # "yaw da 0 a +90": se il secondo numero e' piu' grande del primo gira nel verso +1
        num = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", str(d.get("apre", "")).split("yaw")[-1])]
        verso = 1 if len(num) < 2 or num[1] > num[0] else -1
        p = porta_vera(classe_porta, m, v(d["mondo_cm"]), float(d["yaw_mondo"]), verso, chiave, nome, sy)
        if p:
            mio(p, nome)
            conti["porte"] = conti.get("porte", 0) + 1

    tp = pz.get("SM_Passo_Torretta", {}).get("porta")
    if tp:
        porta_dai_dati(tp, "Passo ~ torretta porta", "Chiave_Passo" if tp.get("a_chiave") else None)
    ar = pz.get("SM_Passo_Quartiere", {}).get("arredi", {})
    letti_messi, bauli_messi = [], []
    for chiave_dati, d in ar.items():
        if not isinstance(d, dict):
            continue
        nome = "Passo ~ quartiere %s" % chiave_dati.replace("_", " ")
        pezzo = str(d.get("pezzo", ""))
        a = None
        try:
            if chiave_dati.startswith("porta_"):
                # (secondo controllo) a chiave solo dove lo dicono i dati: l'alloggio della capitana (una chiave che i
                # coloni non hanno). Nel corpo di guardia e sulla torretta si entra, come nella torre di prima.
                porta_dai_dati(d, nome, "Chiave_Passo" if d.get("a_chiave") else None)
                continue
            dove, yaw = v(d["mondo_cm"]), float(d["yaw_mondo"])
            if pezzo.startswith("letto"):
                if classe_letto is None:
                    avviso("passo: manca /Game/Fab/Letto/BP_Letto: niente %s" % nome)
                    continue
                a = metti_letto(classe_letto, mondo, dove, yaw, nome)
                if a:
                    letti_messi.append((a, yaw))
            elif pezzo.startswith("tavolo"):
                tavolo = unreal.load_asset(LOCANDA_TAVOLO)
                if not isinstance(tavolo, unreal.StaticMesh):
                    avviso("passo: manca %s: niente tavolo" % LOCANDA_TAVOLO)
                    continue
                bb = tavolo.get_bounding_box()
                lx, ly = max(bb.max.x - bb.min.x, 1.0), max(bb.max.y - bb.min.y, 1.0)
                # nei dati il tavolo e' lungo lungo la sua Y (come in sala), girato di 'yaw'
                gira_tavolo = 90.0 if lx > ly else 0.0
                s_lungo, s_corto = min(1.0, TAVOLO_LUNGO / max(lx, ly)), min(1.0, TAVOLO_LARGO / min(lx, ly))
                scala = unreal.Vector(s_lungo, s_corto, 1.0) if lx > ly else unreal.Vector(s_corto, s_lungo, 1.0)
                cx, cy = (bb.min.x + bb.max.x) / 2.0 * scala.x, (bb.min.y + bb.max.y) / 2.0 * scala.y
                a = attori.spawn_actor_from_object(tavolo, al_mondo(dove, yaw + gira_tavolo, (-cx, -cy, -bb.min.z)),
                                                   unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw + gira_tavolo))
                if a:
                    a.set_actor_scale3d(scala)
                # le due panche ai posti dei dati, lunghe come il tavolo, con il davanti (+X) verso il tavolo
                for j, po in enumerate(d.get("posti", [])):
                    if classe_panca is None:
                        break
                    pp = v(po["mondo_cm"])
                    verso_tavolo = math.degrees(math.atan2(dove.y - pp.y, dove.x - pp.x))
                    pa = attori.spawn_actor_from_class(classe_panca, pp, unreal.Rotator(roll=0.0, pitch=0.0, yaw=verso_tavolo))
                    if pa:
                        pa.set_actor_scale3d(unreal.Vector(1.0, TAVOLO_LUNGO / 180.0, 1.0))
                        if "Trave" in mat:
                            for comp in pa.get_components_by_class(unreal.StaticMeshComponent):
                                comp.set_material(0, mat["Trave"])
                        mio(pa, "%s panca %d" % (nome, j + 1))
                        conti["panche"] = conti.get("panche", 0) + 1
            elif pezzi.get(pezzo) is not None:
                a = metti_mesh(pezzi[pezzo], dove, yaw, nome, sy)
                cop = COPERCHI.get(pezzo)
                if a and cop and pezzi.get(cop[0]):
                    c2 = metti_mesh(pezzi[cop[0]], al_mondo(dove, yaw, cop[1]), yaw, nome + " coperchio", sy)
                    if c2:
                        mio(c2, nome + " coperchio")
                    bauli_messi.append((a, c2, pezzi[pezzo], yaw))
            else:
                avviso("passo: %s: non so mettere '%s'" % (nome, pezzo))
                continue
        except Exception as ex:  # noqa: BLE001
            avviso("passo: %s: %s" % (nome, ex))
            if a is not None:
                try:
                    attori.destroy_actor(a)
                except Exception:  # noqa: BLE001
                    pass
            continue
        if a is None:
            avviso("passo: non riesco a mettere %s" % nome)
            continue
        mio(a, nome)
        conti["arredi del quartiere"] = conti.get("arredi del quartiere", 0) + 1

    # 7b. (secondo controllo) il nostro letto e' piu' grande di quello dei dati: un baule che ci entra si stacca di 6 cm.
    # Si conta negli assi del letto (il quartiere e' girato di 37 gradi: le scatole del mondo qui non valgono).
    for cassa, cop, mesh_cassa, yaw_cassa in bauli_messi:
        try:
            bbc = mesh_cassa.get_bounding_box()
            hx, hy = (bbc.max.x - bbc.min.x) / 2.0, (bbc.max.y - bbc.min.y) / 2.0
            cc = ingombro_mesh(cassa)[0]
            for lt, yaw_letto in letti_messi:
                cb = ingombro_mesh(lt)[0]
                rb = math.radians(yaw_letto)
                ux, uy = -math.sin(rb), math.cos(rb)          # lungo il letto
                wx, wy = math.cos(rb), math.sin(rb)           # di traverso
                th = math.radians(yaw_cassa - yaw_letto)
                eu = hx * abs(math.sin(th)) + hy * abs(math.cos(th))
                ew = hx * abs(math.cos(th)) + hy * abs(math.sin(th))
                du = (cc.x - cb.x) * ux + (cc.y - cb.y) * uy
                dw = (cc.x - cb.x) * wx + (cc.y - cb.y) * wy
                pu = MISURE_LETTO.get("lungo", 220.0) / 2.0 + eu - abs(du)
                pw = MISURE_LETTO.get("largo", 110.0) / 2.0 + ew - abs(dw)
                if pu <= -6.0 or pw <= -6.0 or min(pu, pw) > 80.0:
                    continue
                if pu < pw:
                    k = (pu + 6.0) * (1.0 if du >= 0 else -1.0)
                    mx, my = ux * k, uy * k
                else:
                    k = (pw + 6.0) * (1.0 if dw >= 0 else -1.0)
                    mx, my = wx * k, wy * k
                for pezzo_mosso in (cassa, cop):
                    if pezzo_mosso is not None:
                        q = pezzo_mosso.get_actor_location()
                        pezzo_mosso.set_actor_location(unreal.Vector(q.x + mx, q.y + my, q.z), False, False)
                scrivi("  %s staccato dal letto di %.0f cm" % (cassa.get_actor_label(), math.hypot(mx, my)))
                break
        except Exception as ex:  # noqa: BLE001
            avviso("passo: baule e letto: %s" % ex)

    # 8. la stalla del mulo e le botti: a ovest della strada (dove stavano tocca la terrazza del quartiere)
    def al_passo(lungo, traverso):
        return (o_dati.x + PASSO_D[0] * lungo + PASSO_N[0] * traverso, o_dati.y + PASSO_D[1] * lungo + PASSO_N[1] * traverso)

    def sposta(a, lungo, traverso):
        q = a.get_actor_location()
        t0 = terreno(mondo, q.x, q.y, q.z)
        x, y = al_passo(lungo, traverso)
        t1 = terreno(mondo, x, y, o_dati.z)
        if t1 is None:
            avviso("passo: %s: non trovo il terreno nel posto nuovo: resta dov'e'" % a.get_actor_label())
            return False
        a.modify()
        a.set_actor_location(unreal.Vector(x, y, t1 + ((q.z - t0) if t0 is not None else 0.0)), False, False)
        return True

    per_nome = tutti_per_nome()
    stalla = per_nome.get("Stalla del mulo")
    if stalla is not None:
        qs = stalla.get_actor_location()
        if sposta(stalla, PASSO_STALLA[0], PASSO_STALLA[1]):
            if not stalla.actor_has_tag("ValdorsoStallaGirata"):
                # (secondo controllo) una volta sola: rilanciando non rigira
                rs = stalla.get_actor_rotation()
                stalla.set_actor_rotation(unreal.Rotator(roll=rs.roll, pitch=rs.pitch, yaw=rs.yaw + PASSO_STALLA_GIRA), False)
                stalla.set_editor_property("tags", list(stalla.get_editor_property("tags")) + [unreal.Name("ValdorsoStallaGirata")])
            ns = stalla.get_actor_location()
            dx, dy, dz = ns.x - qs.x, ns.y - qs.y, ns.z - qs.z
            # con la stalla vanno le sue cose (il mulo, la mangiatoia: tutto cio' che comincia con il suo nome)
            con = 0
            for a in attori.get_all_level_actors():
                if a and a != stalla and a.get_actor_label().startswith(("Stalla del mulo", "Mulo")) \
                        and not a.actor_has_tag(PASSO_REALE):
                    q = a.get_actor_location()
                    if math.hypot(q.x - qs.x, q.y - qs.y) < 600.0:
                        a.modify()
                        a.set_actor_location(unreal.Vector(q.x + dx, q.y + dy, q.z + dz), False, False)
                        con += 1
            scrivi("stalla del mulo spostata a ovest della strada (lungo %.0f, traverso %.0f), con %d sue cose"
                   % (PASSO_STALLA[0], PASSO_STALLA[1], con))
    botti = sorted((a for a in attori.get_all_level_actors() if a and a.get_actor_label().startswith("Botte della Guardia")),
                   key=lambda a: a.get_actor_label())
    mosse = 0
    for a, (lu, tr) in zip(botti, PASSO_BOTTI):
        if sposta(a, lu, tr):
            mosse += 1
    if len(botti) > len(PASSO_BOTTI):
        avviso("passo: le botti sono %d ma i posti nuovi %d: le ultime restano dove sono (da spostare a mano)"
               % (len(botti), len(PASSO_BOTTI)))
    if botti:
        scrivi("botti della Guardia spostate accanto alla stalla: %d su %d" % (mosse, len(botti)))

    # 9. (18/11 sera) niente erba sotto il portale e lungo la strada del cortile: la maschera T_SenzaErba (in
    # V:/Texture/valdorso/villaggio) ha il rettangolo nuovo; il materiale della valle la rilegge e l'erba si ricalcola
    valle = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()),
                         "Python", "usati", "crea_materiale_valle.py")
    try:
        with open(valle, "r", encoding="utf-8") as g:
            exec(compile(g.read(), valle, "exec"), {"__name__": "__main__"})
        unreal.SystemLibrary.execute_console_command(mondo, "grass.FlushCache")
        scrivi("materiale della valle rifatto (T_SenzaErba con il passo) ed erba ricalcolata")
    except Exception as ex:  # noqa: BLE001
        avviso("passo: materiale della valle non rifatto (%s): lanciare a mano usati/crea_materiale_valle.py" % ex)

    scrivi("messi: " + ", ".join("%s %d" % (k, n) for k, n in sorted(conti.items())))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. ORA, in questo ordine: 'PNG: metti Gaspare, le guardie del passo...', 'Volti: ...', 'Rete', "
           "'PNG: panche, letti e porte', 'Per Claude: collauda i passaggi', 'Mura: 7' (i gradini). "
           "Se un giorno si rilancia 'crea il villaggio' (o la sua parte 'Guardia'), dopo va rilanciata questa voce.")


# ------------------------------------------------------------------------------------------------------------------
# (19/11, v0.2.7) "Mura: 12. i registri della ronda". I pezzi della chat 3D (V:/Texture/valdorso/ronda): una cassetta
# di ferro con il libro, su un palo. Quattro nel villaggio: locanda, forgia, mulino (accanto alla porta, fuori dai
# 120 cm davanti) e tempio (accanto alla pietra dei segni, che c'e' in tutte e tre le fasi). Sono attori del C++
# (AValdorsoRegistroRonda): la guardia di ronda li firma con E. Si puo' rilanciare: toglie quelli di prima.
# Chi firma sta a -Y del pezzo (75 cm), quindi il pezzo si gira con la sua -Y verso fuori.
RONDA = "V:/Texture/valdorso/ronda"
CAMPANELLA = "V:/Texture/valdorso/campanella"
RONDA_ETICHETTA = "ValdorsoRegistroRonda"
RONDA_CARTELLA = "Valle/Villaggio/Ronda"
# (tappa, come si chiama negli avvisi, edificio, porta, di lato preferito: +1 a destra di chi esce, -1 a sinistra)
RONDA_PORTE = (
    ("Locanda", "la locanda di Bruno", "Locanda_di_Bruno", "Locanda_di_Bruno porta", 1),
    ("Forgia", "la forgia di Marta", "Fucina_di_Marta", "Fucina_di_Marta porta", 1),
    ("Mulino", "il mulino", "Mulino", "Mulino porta", 1),
)
RONDA_FUORI = 75.0          # dal filo della porta verso fuori (il pezzo e' profondo 48)
RONDA_DI_LATO = 140.0       # dal bordo dell'anta
# il tempio: 170 cm a ovest della pietra dei segni (14820, 40298), girato verso la piazza (fuori = +Y del mondo)
RONDA_TEMPIO = ("Tempio", "il tempio", 14650.0, 40298.0, 5509.0, 0.0, 1.0)


def per_nome_vuoto():
    return "Locanda_di_Bruno" not in tutti_per_nome()


def fai_ronda():
    global CARTELLA
    classe = getattr(unreal, "ValdorsoRegistroRonda", None)
    if classe is None:
        avviso("ronda: manca la classe del C++ ValdorsoRegistroRonda: compila, poi rilancia")
        return
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    mat = materiali()
    if not mat:
        # (secondo controllo) senza i materiali il pezzo resta anche senza collisione, e con E non si troverebbe
        avviso("ronda: mancano i materiali del villaggio (MI_Villaggio_...): niente")
        return
    if per_nome_vuoto():
        avviso("ronda: nel livello non vedo il villaggio (sei in L_Valle, con il villaggio caricato?): niente")
        return
    vecchia = CARTELLA
    CARTELLA = RONDA
    try:
        pezzi = importa(["SM_Registro_Ronda_Palo"], mat)
    finally:
        CARTELLA = vecchia
    palo = pezzi.get("SM_Registro_Ronda_Palo")
    if palo is None:
        avviso("ronda: manca SM_Registro_Ronda_Palo in %s/glb: niente" % RONDA)
        return
    tolti = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(RONDA_ETICHETTA):
            attori.destroy_actor(a)
            tolti += 1
    if tolti:
        scrivi("tolti %d registri messi prima" % tolti)
    per_nome = tutti_per_nome()

    def libero(x, y, z, pende=25.0):
        """Vero se in quel punto, e a 35 cm tutto intorno, sotto c'e' solo il prato o il selciato (niente gradini,
        panche, muri). (19/11, dopo il primo lancio) la piazza e le strade sono modelli, non prato: vanno bene, purche'
        piane (entro 25 cm dalla quota del punto)."""
        for dx, dy in ((0, 0), (35, 0), (-35, 0), (0, 35), (0, -35)):
            c = linea_colono(mondo, unreal.Vector(x + dx, y + dy, z + 260.0), unreal.Vector(x + dx, y + dy, z - 300.0), [])
            if c is None:
                return False, "sotto non c'e' niente"
            chi = c[9]
            nome = chi.get_actor_label() if chi else ""
            prato = chi is not None and "Landscape" in chi.get_class().get_name()
            selciato = nome.startswith(("Piazza", "Strada", "Via ", "Sagrato"))
            if not (prato or selciato):
                return False, "c'e' %s" % (nome or "qualcosa")
            if abs(c[4].z - z) > pende:
                return False, "non e' piano (%.0f cm)" % (c[4].z - z)
        return True, ""

    def suolo(x, y, z_vicino, da=300.0):
        """La quota di dove si cammina in quel punto (prato o selciato), cercata da 3 m sopra a 8 m sotto."""
        c = linea_colono(mondo, unreal.Vector(x, y, z_vicino + da), unreal.Vector(x, y, z_vicino - 800.0), [])
        return c[4].z if c is not None else terreno(mondo, x, y, z_vicino)

    def metti(tappa, luogo, x, y, z_vicino, fx, fy):
        """Mette il registro in (x, y) con il davanti (dove sta chi firma) verso (fx, fy)."""
        z = suolo(x, y, z_vicino, 100.0)
        if z is None:
            avviso("ronda: %s: non trovo il terreno in (%.0f, %.0f): non messo" % (tappa, x, y))
            return None
        yaw = math.degrees(math.atan2(fx, -fy))      # la -Y del pezzo verso (fx, fy)
        a = attori.spawn_actor_from_class(classe, unreal.Vector(x, y, z), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
        if a is None:
            avviso("ronda: %s: non riesco a metterlo" % tappa)
            return None
        c = a.get_editor_property("modello")
        c.set_editor_property("static_mesh", palo)
        a.set_editor_property("tappa", unreal.Name(tappa))
        a.set_editor_property("luogo", luogo)
        a.set_actor_label("Registro della ronda ~ %s" % tappa)
        a.set_folder_path(RONDA_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(RONDA_ETICHETTA)])
        scrivi("%s: registro in (%.0f, %.0f, %.0f), yaw %.1f; chi firma sta in (%.0f, %.0f)"
               % (tappa, x, y, z, yaw, x + fx * 75.0, y + fy * 75.0))
        return a

    messi = 0
    for tappa, luogo, n_casa, n_porta, lato_preferito in RONDA_PORTE:
        casa, porta = per_nome.get(n_casa), per_nome.get(n_porta)
        if casa is None or porta is None:
            avviso("ronda: %s: non trovo '%s' o '%s' nel livello: saltato" % (tappa, n_casa, n_porta))
            continue
        pc, pp = casa.get_actor_location(), porta.get_actor_location()
        # il verso "fuori": dal centro della casa alla porta, raddrizzato sull'asse della casa piu' vicino
        yc = math.radians(casa.get_actor_rotation().yaw)
        assi = [(math.cos(yc + k * math.pi / 2.0), math.sin(yc + k * math.pi / 2.0)) for k in range(4)]
        vx, vy = pp.x - pc.x, pp.y - pc.y
        fx, fy = max(assi, key=lambda t: t[0] * vx + t[1] * vy)
        lx, ly = -fy, fx
        # quanto e' larga l'anta (lungo il muro)
        larga = 100.0
        try:
            o, e = porta.get_actor_bounds(True)
            larga = max(80.0, min(240.0, 2.0 * (abs(e.x * lx) + abs(e.y * ly))))
            # il centro vero dell'anta (l'attore sta sulla cerniera)
            cx, cy = o.x, o.y
        except Exception:  # noqa: BLE001
            cx, cy = pp.x, pp.y
        fatto = False
        prove = []
        # (19/11, dopo il secondo lancio) la porta del mulino e' in alto, in cima alla scala di fuori ("Mura: 8"), e
        # intorno il terreno pende. Li' il registro va a terra contro il muro, sotto la porta e di lato (dalla parte
        # senza la scala: sotto i gradini c'e' la scala e il posto viene scartato): il terreno si cerca da sotto il
        # pianerottolo, e puo' pendere di piu' (lo zoccolo scende 30 cm sotto terra).
        scala = per_nome.get("Scala ~ " + n_porta)
        fuori_base, lato_base, salto, da, pende = RONDA_FUORI, larga / 2.0 + RONDA_DI_LATO, 120.0, 300.0, 25.0
        fuori_prove = (fuori_base, fuori_base + 40.0)
        ripiego = None
        if scala is not None:
            salto, da, pende = 900.0, -80.0, 45.0
            # (19/11, dopo il terzo lancio) contro il muro del mulino il terreno scende di 70 cm in 75: si cerca anche
            # piu' in fuori, dove spiana (li' stanno Teodoro e Agnese). Se proprio niente va bene, si mette nel posto
            # libero che pende meno (ripiego), e lo si dice.
            fuori_prove = (fuori_base, 150.0, 230.0, 310.0, 400.0, 500.0)
            scrivi("%s: la porta ha la scala di fuori: il registro va a terra, sotto, di lato" % tappa)
        for lato in (lato_preferito, -lato_preferito):
            for di_lato in (0.0, 60.0, 120.0, 200.0, 300.0):
                for fuori in fuori_prove:
                    d = lato_base + di_lato
                    x = cx + fx * fuori + lx * d * lato
                    y = cy + fy * fuori + ly * d * lato
                    z = suolo(x, y, pp.z, da)
                    if z is None:
                        prove.append("(%.0f, %.0f): niente terreno" % (x, y))
                        continue
                    if abs(z - pp.z) > salto:
                        prove.append("(%.0f, %.0f): il terreno e' a %.0f cm dalla soglia" % (x, y, z - pp.z))
                        continue
                    ok, perche = libero(x, y, z, pende)
                    if not ok:
                        prove.append("(%.0f, %.0f): %s" % (x, y, perche))
                        continue
                    # anche il posto di chi firma deve essere libero
                    ok, perche = libero(x + fx * 75.0, y + fy * 75.0, z, pende + 15.0)
                    if not ok:
                        prove.append("(%.0f, %.0f): davanti %s" % (x, y, perche))
                        if scala is not None and "piano" in perche:
                            zd = suolo(x + fx * 75.0, y + fy * 75.0, z, 100.0)
                            scende = abs((zd if zd is not None else z - 999.0) - z)
                            if ripiego is None or scende < ripiego[0]:
                                ripiego = (scende, x, y, z, d, fuori)
                        continue
                    if metti(tappa, luogo, x, y, z, fx, fy):
                        messi += 1
                        scrivi("  (a %.0f cm dal centro della porta, di lato; %.0f cm fuori dal muro; anta larga %.0f)"
                               % (d, fuori, larga))
                    fatto = True
                    break
                if fatto:
                    break
            if fatto:
                break
        if not fatto and ripiego is not None:
            scende, x, y, z, d, fuori = ripiego
            if metti(tappa, luogo, x, y, z, fx, fy):
                messi += 1
                fatto = True
                avviso("ronda: %s: nessun posto piano: messo dove pende meno (davanti scende di %.0f cm), a %.0f cm di lato "
                       "e %.0f fuori dal muro: guarda la foto" % (tappa, scende, d, fuori))
        if not fatto:
            avviso("ronda: %s: nessun posto libero accanto alla porta. Provati: %s" % (tappa, "; ".join(prove)))

    tappa, luogo, x, y, zv, fx, fy = RONDA_TEMPIO
    z = suolo(x, y, zv)
    if z is not None:
        ok, perche = libero(x, y, z)
        if not ok:
            avviso("ronda: Tempio: nel posto scelto %s: lo metto lo stesso, guarda la foto" % perche)
    if metti(tappa, luogo, x, y, zv, fx, fy):
        messi += 1

    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato: %d registri su 4. Il tempio va guardato in tutte e tre le fasi ('Villaggio: mostra la fase N')."
           % messi)



def pietra_delle_mura():
    """Sui modelli delle mura gia' importati, lo slot della pietra di fuori prende la pietra da castello (o torna quella
    del villaggio se le texture vere sono spente). Poi i pezzi gia' nel livello che avevano una copia del materiale."""
    g = unreal.load_asset("%s/MI_Villaggio_Pietra" % MATERIALI)
    nuovo = CASTELLO_MI[0] or g
    if nuovo is None:
        avviso("manca MI_Villaggio_Pietra: non tocco le mura")
        return 0
    da = [m for m in (g, unreal.load_asset("%s/MI_Mura_PietraCastello" % MATERIALI)
                      if libreria.does_asset_exist("%s/MI_Mura_PietraCastello" % MATERIALI) else None) if m is not None]
    cambiati = {}
    for percorso in libreria.list_assets(PEZZI, recursive=True, include_folder=False):
        nome = percorso.split(".")[0].rsplit("/", 1)[-1]
        if not nome.startswith(CASTELLO_SU):
            continue
        mesh = unreal.load_asset(percorso)
        if not isinstance(mesh, unreal.StaticMesh):
            continue
        slot = []
        for i, sm in enumerate(mesh.get_editor_property("static_materials")):
            ns = str(sm.get_editor_property("material_slot_name")).lower()
            if "pietra" not in ns or ns in SLOT_ESATTI or ns in INTERNI or "dentro" in ns or "pavimento" in ns:
                continue
            if mesh.get_material(i) != nuovo and mesh.get_material(i) in da:
                mesh.set_material(i, nuovo)
                slot.append(i)
        if slot:
            libreria.save_loaded_asset(mesh)
            cambiati[mesh.get_path_name()] = (mesh, slot)
    # i pezzi nel livello: se un componente ha una copia sua della pietra vecchia, prende quella nuova
    nel_livello = 0
    for a in attori.get_all_level_actors():
        for comp in a.get_components_by_class(unreal.StaticMeshComponent):
            mesh = comp.get_editor_property("static_mesh")
            if mesh is None or not mesh.get_name().startswith(CASTELLO_SU):
                continue
            for i, sm in enumerate(mesh.get_editor_property("static_materials")):
                ns = str(sm.get_editor_property("material_slot_name")).lower()
                if "pietra" not in ns or ns in SLOT_ESATTI or ns in INTERNI or "dentro" in ns or "pavimento" in ns:
                    continue
                try:
                    if comp.get_material(i) in da and comp.get_material(i) != nuovo:
                        a.modify()
                        comp.modify()
                        comp.set_material(i, nuovo)
                        nel_livello += 1
                except Exception:  # noqa: BLE001
                    pass
    scrivi("pietra delle mura: %s su %d modelli cambiati adesso (%d copie nel livello)"
           % (nuovo.get_name(), len(cambiati), nel_livello))
    # (25/11 notte) il conto vero: quale pietra ha oggi ogni modello di pietra che sta nel livello (mura, torri, recinto,
    # caserma, tempio...). «0 modelli cambiati» vuol dire solo che erano gia' a posto: qui si vede chi ha che cosa.
    try:
        per_materiale = {}
        for a in attori.get_all_level_actors():
            for comp in a.get_components_by_class(unreal.StaticMeshComponent):
                mesh = comp.get_editor_property("static_mesh")
                if mesh is None or not mesh.get_path_name().startswith(PEZZI + "/"):
                    continue
                for i, sm in enumerate(mesh.get_editor_property("static_materials")):
                    ns = str(sm.get_editor_property("material_slot_name")).lower()
                    if "pietra" not in ns or "dentro" in ns or "pavimento" in ns:
                        continue
                    usato = comp.get_material(i)
                    per_materiale.setdefault(usato.get_name() if usato is not None else "nessuno", set()).add(mesh.get_name())
        for nome_mat in sorted(per_materiale):
            nomi = sorted(per_materiale[nome_mat])
            scrivi("  pietra di fuori = %s: %d modelli (%s%s)" % (nome_mat, len(nomi), ", ".join(nomi[:14]),
                                                              ", ..." if len(nomi) > 14 else ""))
    except Exception as e:  # noqa: BLE001
        avviso("conto delle pietre non fatto (%s)" % e)
    return len(cambiati)


def fai_texture(accese=True):
    """«Mura: 13» (accese) e «Mura: 14» (spente): le texture vere degli interni e la pietra da castello sulle mura."""
    spente = file_vere_spente()
    if accese:
        nomi = [v[0] for v in VERE.values()] + [CASTELLO[0]]
        compiti = []
        for n in nomi:
            for suff in ("_C", "_N"):
                f = "%s/%s%s.png" % (TEXTURE_VERE, n, suff)
                if os.path.exists(f):
                    compiti.append(compito(f, TEXTURE_VERE_DEST))
                else:
                    avviso("manca il file %s" % f)
        scrivi("importo %d texture vere..." % len(compiti))
        strumenti.import_asset_tasks(compiti)
        for n in nomi:
            t = "%s/%s_N" % (TEXTURE_VERE_DEST, n)
            tn = unreal.load_asset(t) if libreria.does_asset_exist(t) else None
            if isinstance(tn, unreal.Texture2D):
                try:
                    tn.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                    tn.set_editor_property("srgb", False)
                    libreria.save_loaded_asset(tn)
                except Exception as e:  # noqa: BLE001
                    avviso("%s_N: non riesco a segnarla come rilievo (%s)" % (n, e))
            if not (libreria.does_asset_exist("%s/%s_C" % (TEXTURE_VERE_DEST, n)) and isinstance(tn, unreal.Texture2D)):
                avviso("la texture %s non e' arrivata in %s: quel materiale resta com'era" % (n, TEXTURE_VERE_DEST))
        if os.path.exists(spente):
            os.remove(spente)
    else:
        os.makedirs(os.path.dirname(spente), exist_ok=True)
        with open(spente, "w", encoding="utf-8") as f:
            f.write("le texture vere sono spente («Mura: 14»); «Mura: 13» le riaccende\n")
    mat = materiali()
    if not mat:
        return
    materiali_interni()
    vere = [s_ for s_ in VERE if texture_vera(VERE[s_][0]) is not None]
    scrivi("interni con la texture vera: %s" % (", ".join(sorted(vere)) or "nessuno (texture del villaggio)"))
    pietra_delle_mura()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. Le texture vere sono %s. Da guardare: una torre da fuori e da dentro, la caserma dentro "
           "(camerata, ufficio, prigione), il tempio dentro. Se non piacciono: «Mura: %s»."
           % (("ACCESE", "14. texture vere: torna a quelle di prima") if accese
              else ("SPENTE", "13. texture vere degli interni e pietra da castello")))


# ---------------------------------------------------------------------------------------------------------------------
# (02/12, v0.2.8 voce 13) L'OSTERIA DI POSTA, fuori dalle mura sulla strada (Design: 6 brande, 3 camere, stalla dei
# muli e fienile; piu' economica e rude). Il modello e' della chat 3D (SM_Osteria_Posta, consegna del 16/11, in
# V:/Texture/valdorso/locande; dati in Valdorso_locande.json). Voci del menu:
#   "Mura: 15. l'osteria di posta (dove guardo adesso)"   il CENTRO dell'osteria va sul punto di prato che sta in mezzo
#                                          allo schermo; la porta e il portone della stalla guardano verso la
#                                          telecamera. Quindi: ci si mette in volo sopra la strada, si guarda il prato
#                                          dove la si vuole (dall'alto, in diagonale) e si lancia.
#   "Mura: 15b. rifai l'osteria nello stesso posto"       come sopra, ma nel posto dell'ultima volta (Saved/Claude/
#                                          osteria_posto.json): serve quando cambia lo script, non il posto.
# Che cosa fa: toglie gli alberi del bosco sotto l'edificio e davanti (li segna in Saved/Claude/osteria_alberi.json: al
# lancio dopo li rimette, cosi' se l'osteria si sposta il prato di prima riha i suoi alberi), appoggia il pavimento 4 cm
# sopra il punto piu' alto del prato sotto i muri, mette porta, portone, porte delle camere, letti, bauli, due tavoli
# con le panche e le luci. E' di tutte le fasi del villaggio (non ha l'etichetta di una fase).
# (03/12) Mette anche l'ostessa dietro il bancone (PNG con il dialogo "Ostessa") e chiude a chiave le tre camere.
# NON fa ancora: l'erba sotto il pavimento
# (la maschera T_SenzaErba), i gradini se il prato scende davanti alla porta (lo scrive nel resoconto).
OSTERIA = "ValdorsoOsteriaPosta"
OSTERIA_NOME = "Osteria_di_posta"
OSTERIA_CARTELLA = "Valle/Osteria di posta"
OSTERIA_POSTO = "osteria_posto.json"
OSTERIA_ALBERI = "osteria_alberi.json"
OSTERIA_CONTORNO = "Valdorso_osteria_contorno.json"   # (02/12 notte) insegna, abbeveratoio, palo dei muli (chat 3D)
OSTERIA_MARGINE = 600.0        # cm senza alberi intorno ai muri (dietro e ai lati)
OSTERIA_DAVANTI = 1000.0       # cm senza alberi davanti (verso la strada)
# (03/12) il C++ ora ha gli oggetti Chiave_Osteria_1..3 e l'ostessa che li da' (ValdorsoLocanda.h): le camere si chiudono
OSTERIA_CHIAVI = True
OSTERIA_OSTESSA = ("Ostessa", "Gemma, l'ostessa della posta")     # Id del dialogo e nome nell'Outliner
# (04/12) L'OSTERIA RIFATTA dalla chat 3D (zip Valdorso-osteria-nuova-04-12, dopo il «sembra una scuola» di Fra): pianta
# non piu' rettangolare (corpo x -950..100, stalla x 100..950 piu' bassa, portico davanti, legnaia dietro), sala con i
# tavoli, l'oste e le luci nei dati (sala_arredi), camerata da 4 brande, tre camere (grande, 2, 3), e il CORTILE con la
# staccionata, il cancello, il pozzo e il resto (cortile.pezzi). Insegna, abbeveratoio e palo ora stanno nel cortile:
# Valdorso_osteria_contorno.json si legge solo se nei dati il cortile non c'e'.
# Le chiavi: camera «grande» = Chiave_Osteria_1, «2» = _2, «3» = _3 (la camerata resta aperta).
OSTERIA_CAMERE = {"grande": 1, "1": 1, "2": 2, "3": 3}
# (08/12) le due panche sotto il portico sono blocchi del modello (x, y del centro e lunghezza, misurati sul .glb):
# sopra ci va una nostra panca vera, con il disegno spento, cosi' ci si siede con il tasto ma si vede quella del modello
OSTERIA_PANCHE_PORTICO = ((-752.5, -425.0, 145.0), (-435.0, -425.0, 100.0))
OSTERIA_MASCHERA = (-12247.0, 18570.0, -174.2)      # il posto per cui e' dipinta la macchia in T_SenzaErba.png (x, y, yaw)
OSTERIA_OSTE = (-550.0, 255.0, -90.0)      # se i dati non lo dicono: dietro il bancone, guarda la sala
# le luci che i dati non hanno (di sopra e nella stalla); quelle della sala vengono da sala_arredi.luci_cm
OSTERIA_LUCI = (("stalla", (500.0, 0.0, 240.0)), ("camerata", (-600.0, -260.0, 324.0 + 190.0)),
                ("corridoio", (-500.0, -10.0, 324.0 + 190.0)))


def file_claude(nome):
    cartella = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude")
    os.makedirs(cartella, exist_ok=True)
    return os.path.join(cartella, nome)


def punto_guardato(mondo):
    """Il punto di paesaggio in mezzo allo schermo dell'editor: (punto, posizione della telecamera) o (None, motivo).
    Si cammina lungo lo sguardo a passi di 5 metri finche' si finisce sotto il prato, poi si stringe."""
    ok, pos, rot = camera_editor()
    if not ok or pos is None or rot is None:
        return None, "non riesco a leggere la telecamera dell'editor"
    p, y = math.radians(rot.pitch), math.radians(rot.yaw)
    d = (math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p))
    if d[2] > -0.17:
        return None, "la telecamera guarda troppo in piano (%.0f gradi): guarda il prato dall'alto, in diagonale" % rot.pitch

    def sopra(t):
        """Di quanti cm lo sguardo, dopo t cm, sta sopra il prato (None = li' non c'e' paesaggio)."""
        x, yy, z = pos.x + d[0] * t, pos.y + d[1] * t, pos.z + d[2] * t
        q = terreno(mondo, x, yy, z)
        return None if q is None else z - q

    prima_t = None
    t = 0.0
    while t <= 400000.0:
        s = sopra(t)
        if s is not None:
            if s <= 0.0:
                if prima_t is None:
                    return None, "la telecamera e' sotto il prato"
                a, b = prima_t, t
                for _ in range(14):
                    m = (a + b) / 2.0
                    sm = sopra(m)
                    if sm is None or sm > 0.0:
                        a = m
                    else:
                        b = m
                q = terreno(mondo, pos.x + d[0] * b, pos.y + d[1] * b, pos.z + d[2] * b)
                if q is None:
                    return None, "non trovo il prato in mezzo allo schermo"
                return unreal.Vector(pos.x + d[0] * b, pos.y + d[1] * b, q), pos
            prima_t = t
        t += 500.0
    return None, "in mezzo allo schermo non c'e' il prato (entro 4 km)"


def osteria_rimetti_alberi():
    """Rimette nel bosco gli alberi tolti dal lancio di prima (Saved/Claude/osteria_alberi.json)."""
    f = file_claude(OSTERIA_ALBERI)
    if not os.path.exists(f):
        return
    try:
        with open(f, "r", encoding="utf-8") as g:
            tolti = json.load(g)
    except Exception as ex:  # noqa: BLE001
        avviso("osteria: non leggo %s (%s): gli alberi di prima non tornano" % (OSTERIA_ALBERI, ex))
        return
    boschi = {}
    for b in attori.get_all_level_actors():
        if b and "ValdorsoBosco" in b.get_class().get_name():
            boschi[b.get_actor_label()] = b
    per_bosco = {}
    for r in tolti:
        per_bosco.setdefault(r.get("bosco"), []).append(r)
    rimessi = 0
    for nome, lista in per_bosco.items():
        b = boschi.get(nome)
        if b is None:
            avviso("osteria: non trovo piu' '%s': %d alberi non rimessi" % (nome, len(lista)))
            continue
        specie = list(b.get_editor_property("specie"))
        indice = {}
        for k, sp in enumerate(specie):
            mo = sp.get_editor_property("modello")
            if mo is not None:
                indice[mo.get_path_name()] = k
        aggiunte = {}
        for r in lista:
            k = indice.get(r.get("modello"))
            v = r.get("t") or []
            if k is None or len(v) != 10:
                continue
            tr = unreal.Transform(location=unreal.Vector(v[0], v[1], v[2]),
                                  rotation=unreal.Quat(v[3], v[4], v[5], v[6]).rotator(),
                                  scale=unreal.Vector(v[7], v[8], v[9]))
            aggiunte.setdefault(k, []).append(tr)
        if not aggiunte:
            continue
        for k, nuovi in aggiunte.items():
            dove = list(specie[k].get_editor_property("dove"))
            dove.extend(nuovi)
            specie[k].set_editor_property("dove", dove)
            rimessi += len(nuovi)
        b.modify()
        b.set_editor_property("specie", specie)
        b.ricostruisci()
    os.remove(f)
    scrivi("alberi tolti l'altra volta rimessi nel bosco: %d su %d" % (rimessi, len(tolti)))


def osteria_togli_alberi(o, yaw0, ingombro):
    """Toglie dal bosco gli alberi sotto l'osteria e intorno (rettangolo nel sistema del pezzo: ingombro = x0, x1, y0, y1
    di edificio e cortile, piu' i margini) e li segna nel file."""
    a = math.radians(yaw0)
    ca, sa = math.cos(a), math.sin(a)
    x0, x1 = ingombro[0] - OSTERIA_MARGINE, ingombro[1] + OSTERIA_MARGINE
    y0, y1 = ingombro[2] - OSTERIA_DAVANTI, ingombro[3] + OSTERIA_MARGINE
    tolti = []
    for b in attori.get_all_level_actors():
        if not b or "ValdorsoBosco" not in b.get_class().get_name():
            continue
        c = b.get_actor_location()
        if math.hypot(c.x - o.x, c.y - o.y) > 75000.0:       # un pezzo di bosco e' 750 x 750 m intorno al suo centro
            continue
        specie = list(b.get_editor_property("specie"))
        cambiato = False
        for sp in specie:
            mo = sp.get_editor_property("modello")
            dove = list(sp.get_editor_property("dove"))
            resta = []
            for t in dove:
                l = t.translation
                dx, dy = c.x + l.x - o.x, c.y + l.y - o.y
                lx, ly = dx * ca + dy * sa, -dx * sa + dy * ca
                if x0 <= lx <= x1 and y0 <= ly <= y1:
                    q, s = t.rotation, t.scale3d
                    tolti.append({"bosco": b.get_actor_label(), "modello": mo.get_path_name() if mo is not None else "",
                                  "t": [l.x, l.y, l.z, q.x, q.y, q.z, q.w, s.x, s.y, s.z]})
                else:
                    resta.append(t)
            if len(resta) != len(dove):
                sp.set_editor_property("dove", resta)
                cambiato = True
        if cambiato:
            b.modify()
            b.set_editor_property("specie", specie)
            b.ricostruisci()
    if tolti:
        with open(file_claude(OSTERIA_ALBERI), "w", encoding="utf-8") as g:
            json.dump(tolti, g)
    scrivi("alberi del bosco tolti sotto e intorno all'osteria: %d (%.0f m ai lati e dietro, %.0f m davanti)"
           % (len(tolti), OSTERIA_MARGINE / 100.0, OSTERIA_DAVANTI / 100.0))


def fai_osteria(dove_guardo):
    global CARTELLA
    f = LOCANDE + "/Valdorso_locande.json"
    if not os.path.exists(f):
        avviso("osteria: manca %s" % f)
        return
    with open(f, "r", encoding="utf-8-sig") as g:
        dati = json.load(g)
    e = dati.get("edifici", {}).get("SM_Osteria_Posta")
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_panca = getattr(unreal, "ValdorsoPanca", None)
    if not e or classe_porta is None or classe_panca is None:
        avviso("osteria: mancano i dati di SM_Osteria_Posta o le classi C++ ValdorsoPorta / ValdorsoPanca")
        return
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not any(isinstance(a, unreal.Landscape) for a in attori.get_all_level_actors()):
        avviso("osteria: nel livello aperto non c'e' il paesaggio. Apri L_Valle.")
        return

    # 0. il posto: dove guarda la telecamera, o quello dell'ultima volta
    file_posto = file_claude(OSTERIA_POSTO)
    if dove_guardo:
        punto, cam = punto_guardato(mondo)
        if punto is None:
            avviso("osteria: %s. Non ho messo niente." % cam)
            return
        verso_cam = math.degrees(math.atan2(cam.y - punto.y, cam.x - punto.x))
        # la porta guarda -Y del pezzo, che nel mondo e' la direzione (yaw - 90): deve essere quella della telecamera
        yaw0 = round(((verso_cam + 90.0 + 180.0) % 360.0) - 180.0, 1)
        cx, cy = round(punto.x, 0), round(punto.y, 0)
        z_vicino = punto.z
        scrivi("posto scelto con la telecamera: centro (%.0f, %.0f), porta verso %.0f gradi (la telecamera era a %.0f m)"
               % (cx, cy, verso_cam, math.hypot(cam.x - punto.x, cam.y - punto.y) / 100.0))
    else:
        if not os.path.exists(file_posto):
            avviso("osteria: non c'e' ancora un posto salvato: lancia prima «Mura: 15. l'osteria di posta (dove guardo adesso)»")
            return
        with open(file_posto, "r", encoding="utf-8") as g:
            posto = json.load(g)
        cx, cy, yaw0 = float(posto["x"]), float(posto["y"]), float(posto["yaw"])
        z_vicino = float(posto.get("z", 5500.0))
        scrivi("posto dell'ultima volta: centro (%.0f, %.0f), yaw %.1f" % (cx, cy, yaw0))

    # 1. i pezzi: quelli che ci sono gia' (porte, bauli della locanda di Bruno) si usano, gli altri si importano
    letto = unreal.load_asset("/Game/Fab/Letto/BP_Letto")
    classe_letto = letto.generated_class() if letto else None
    mat = materiali()
    materiali_interni()
    nomi = {"SM_Osteria_Posta"}
    for ar in e["arredi"]:
        if ar.get("ruolo") == "letto":
            continue                      # i letti sono i nostri (BP_Letto), come alla locanda di Bruno
        if ar.get("pezzo"):
            nomi.add(ar["pezzo"])
            if ar["pezzo"] in COPERCHI:
                nomi.add(COPERCHI[ar["pezzo"]][0])
        if ar.get("coperchio"):
            nomi.add(ar["coperchio"])
    # il contorno (insegna, abbeveratoio con l'acqua, palo dei muli): pezzi e posti proposti dalla chat 3D. La porta tra
    # sala e stalla non si prende da qui: sta gia' negli arredi (Valdorso_locande.json, voce porta_sala_stalla).
    contorno = []
    fc = LOCANDE + "/" + OSTERIA_CONTORNO
    cortile = e.get("cortile", {}).get("pezzi", [])
    if cortile:
        for c in cortile:
            if c.get("pezzo") and "posizione_cm" in c:
                contorno.append((c.get("nome", c["pezzo"]), c))
                nomi.add(c["pezzo"])
    elif os.path.exists(fc):
        try:
            with open(fc, "r", encoding="utf-8-sig") as g:
                dc = json.load(g)
            for chi, c in sorted(dc.get("posizioni_proposte_nell_osteria", {}).items()):
                if chi == "porta_sala_stalla" or not c.get("pezzo") or "posizione_cm" not in c:
                    continue
                contorno.append((chi, c))
                nomi.add(c["pezzo"])
        except Exception as ex:  # noqa: BLE001
            avviso("osteria: non leggo %s (%s): niente insegna, abbeveratoio e palo" % (OSTERIA_CONTORNO, ex))
    else:
        scrivi("(%s non c'e': niente insegna, abbeveratoio e palo dei muli)" % OSTERIA_CONTORNO)
    gia = {}
    da_importare = []
    for n in sorted(nomi):
        # (04/12) il modello dell'osteria si reimporta sempre (la chat 3D lo ha rifatto), come la locanda di Bruno
        m = None
        if n != "SM_Osteria_Posta" and libreria.does_asset_exist("%s/%s" % (PEZZI, n)):
            m = unreal.load_asset("%s/%s" % (PEZZI, n))
        if isinstance(m, unreal.StaticMesh):
            gia[n] = m
        else:
            da_importare.append(n)
    pezzi = {}
    if da_importare:
        vecchia = CARTELLA
        CARTELLA = LOCANDE
        try:
            pezzi = importa(da_importare, mat)
        finally:
            CARTELLA = vecchia
    pezzi.update(gia)
    modello = pezzi.get("SM_Osteria_Posta")
    if modello is None:
        avviso("osteria: il modello SM_Osteria_Posta non c'e': niente")
        return
    sy = numero_specchio() or 1.0

    def mia(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path(OSTERIA_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(OSTERIA)])
        return a

    # 2. via le cose messe da un lancio di prima, e gli alberi tolti allora tornano al loro posto
    tolte = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(OSTERIA):
            attori.destroy_actor(a)
            tolte += 1
    if tolte:
        scrivi("tolte %d cose messe prima" % tolte)
    try:
        osteria_rimetti_alberi()
    except Exception as ex:  # noqa: BLE001
        avviso("osteria: alberi di prima non rimessi (%s)" % ex)

    # 3. la quota: il pavimento 4 cm sopra il punto piu' alto del prato sotto i muri
    # i muri (per la quota): corpo e stalla insieme stanno in x -950..950, y -400..400; l'ingombro vero (portico,
    # legnaia, gronde) e il cortile servono per gli alberi e per sapere che cosa c'e' sotto
    mx, my = 950.0, 400.0
    ing = dati.get("pezzi", {}).get("SM_Osteria_Posta", {}).get("ingombro_cm", {})
    ix, iy = ing.get("x", [-1040, 1040]), ing.get("y", [-450, 450])
    ingombro = [float(ix[0]), float(ix[1]), float(iy[0]), float(iy[1])]
    for c in cortile:
        p = c.get("posizione_cm")
        if p:
            ingombro = [min(ingombro[0], p[0] - 20.0), max(ingombro[1], p[0] + 20.0),
                        min(ingombro[2], p[1] - 20.0), max(ingombro[3], p[1] + 20.0)]
    base = unreal.Vector(cx, cy, 0.0)
    z_centro = terreno(mondo, cx, cy, z_vicino)
    if z_centro is None:
        avviso("osteria: non trovo il prato in (%.0f, %.0f). Non ho messo niente." % (cx, cy))
        return
    quote = []
    for i in range(11):
        for j in range(5):
            w = al_mondo(base, yaw0, (-mx + 2.0 * mx * i / 10.0, -my + 2.0 * my * j / 4.0, 0.0))
            q = terreno(mondo, w.x, w.y, z_centro)
            if q is not None:
                quote.append(q)
    if len(quote) < 40:
        avviso("osteria: non riesco a misurare il prato sotto i muri (%d punti su 55). Non ho messo niente." % len(quote))
        return
    pendenza = max(quote) - min(quote)
    o = unreal.Vector(cx, cy, max(quote) + 4.0)
    scrivi("prato sotto l'osteria: da %.0f a %.0f (scende di %.0f cm su 19 x 8 m); pavimento a %.0f"
           % (min(quote), max(quote), pendenza, o.z))
    if pendenza > 250.0:
        avviso("osteria: il prato qui scende di %.1f m: e' troppo in pendenza, meglio un posto piu' piano" % (pendenza / 100.0))

    # 4. gli alberi del bosco sotto e intorno
    try:
        osteria_togli_alberi(o, yaw0, ingombro)
    except Exception as ex:  # noqa: BLE001
        avviso("osteria: alberi non tolti (%s): da togliere a mano" % ex)
    # che cos'altro c'e' li' (rocce, lanterne, strade...): lo si scrive, non si tocca
    a0 = math.radians(yaw0)
    vicine = []
    for b in attori.get_all_level_actors():
        if not b or isinstance(b, unreal.Landscape):
            continue
        cn = b.get_class().get_name()
        if "Landscape" in cn or "ValdorsoBosco" in cn or "Light" in cn or "Fog" in cn or "Sky" in cn or "Volume" in cn:
            continue
        bo, be = b.get_actor_bounds(False)
        if max(be.x, be.y) > 3000.0 or max(be.x, be.y, be.z) < 1.0:
            continue
        dx, dy = bo.x - o.x, bo.y - o.y
        lx, ly = dx * math.cos(a0) + dy * math.sin(a0), -dx * math.sin(a0) + dy * math.cos(a0)
        r = max(be.x, be.y)
        if ingombro[0] - r < lx < ingombro[1] + r and ingombro[2] - r < ly < ingombro[3] + r and abs(bo.z - o.z) < 3000.0:
            vicine.append(b.get_actor_label())
    if vicine:
        avviso("osteria: sotto l'edificio o nel cortile ci sono gia': %s (da guardare)" % ", ".join(sorted(set(vicine))[:20]))

    # 5. l'edificio
    casa = metti_mesh(modello, o, yaw0, OSTERIA_NOME, sy)
    if casa is None:
        return
    mia(casa, OSTERIA_NOME)
    scrivi("%s: SM_Osteria_Posta a (%.0f, %.0f, %.0f), yaw %.1f" % (OSTERIA_NOME, o.x, o.y, o.z, yaw0))
    # se il prato scende piu' del metro di fondazione del modello, sotto ci va uno zoccolo di pietra
    if pendenza > 90.0:
        cubo = unreal.load_asset("/Engine/BasicShapes/Cube")
        zc = attori.spawn_actor_from_object(cubo, al_mondo(o, yaw0, (0.0, 0.0, -1.0 - ZOCCOLO_FONDO / 2.0)),
                                            unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0)) if cubo is not None else None
        if zc:
            zc.set_actor_scale3d(unreal.Vector((2.0 * mx + 6.0) / 100.0, (2.0 * my + 6.0) / 100.0, ZOCCOLO_FONDO / 100.0))
            pietra = mat.get("Pietra")
            if pietra is not None:
                zc.get_component_by_class(unreal.StaticMeshComponent).set_material(0, pietra)
            mia(zc, OSTERIA_NOME + " zoccolo")
            scrivi("zoccolo di pietra sotto l'osteria (il prato scende piu' di 90 cm)")
    # il salto davanti alla porta e al portone (se e' alto serve un gradino)
    for chi, dato in sorted(e.get("ingressi", {}).items()):
        if not isinstance(dato, dict) or "centro_soglia_cm" not in dato:
            continue
        sg = dato["centro_soglia_cm"]
        w = al_mondo(o, yaw0, (sg[0], sg[1] - 80.0, 0.0))
        q = terreno(mondo, w.x, w.y, o.z)
        if q is not None:
            salto = o.z - q
            scrivi("davanti all'ingresso «%s» il prato e' %.0f cm sotto il pavimento" % (chi, salto))
            # (04/12) se il salto e' alto ci vanno dei gradoni di pietra larghi come il vano piu' 40 cm, profondi 45,
            # con alzate uguali di non piu' di 20 cm (blocchi dritti che scendono un metro e mezzo sotto terra)
            salto_vero = salto + float(sg[2])          # dal pavimento di quell'ingresso (la stalla sta 5 cm piu' giu')
            if salto_vero > 25.0:
                quanti = max(1, int(math.ceil(salto_vero / 20.0)) - 1)
                alzata = salto_vero / (quanti + 1)
                largo = float(dato.get("larghezza_cm", 120)) + 40.0
                cubo_g = unreal.load_asset("/Engine/BasicShapes/Cube")
                messi_g = 0
                for k in range(quanti):
                    cima = float(sg[2]) - alzata * (k + 1)
                    pg = al_mondo(o, yaw0, (sg[0], sg[1] - 45.0 * k - 22.5, cima - 75.0))
                    g = attori.spawn_actor_from_object(cubo_g, pg, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0)) if cubo_g else None
                    if g:
                        g.set_actor_scale3d(unreal.Vector(largo / 100.0, 0.45, 1.5))
                        if mat.get("Pietra") is not None:
                            g.get_component_by_class(unreal.StaticMeshComponent).set_material(0, mat["Pietra"])
                        mia(g, "%s gradone %s %d" % (OSTERIA_NOME, chi, k + 1))
                        messi_g += 1
                scrivi("davanti all'ingresso «%s»: %d gradoni di pietra, alzate di %.0f cm" % (chi, messi_g, alzata))

    # 6. gli arredi dai dati
    conti = {}
    letti_messi = []
    bauli_messi = []
    for ar in e["arredi"]:
        ruolo = ar.get("ruolo")
        nome = "%s %s" % (OSTERIA_NOME, ar["nome"])
        dove = al_mondo(o, yaw0, ar["posizione_cm"])
        yaw = yaw0 + float(ar.get("yaw", 0))
        a = None
        coperchio_messo = None
        try:
            if ruolo == "porta":
                mp = pezzi.get(ar.get("pezzo"))
                if mp is None:
                    avviso("%s: manca il modello %s" % (nome, ar.get("pezzo")))
                    continue
                num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(ar.get("apre", "")))
                verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
                # (04/12) la camera sta nel campo "camera" della porta: grande, 2, 3 (la camerata non ha chiave)
                cam_n = OSTERIA_CAMERE.get(str(ar.get("camera", ""))) if str(ar["nome"]).startswith("porta_camera_") else None
                chiave = "Chiave_Osteria_%d" % cam_n if OSTERIA_CHIAVI and cam_n else None
                a = porta_vera(classe_porta, mp, dove, yaw, verso, chiave, nome, sy)
                if chiave and a is not None:
                    conti["porte a chiave"] = conti.get("porte a chiave", 0) + 1
                    letto_c = next((x for x in e["arredi"] if x.get("ruolo") == "letto"
                                    and str(x.get("camera", "")) == str(ar.get("camera", ""))), None)
                    if letto_c is not None:
                        try:
                            a.set_editor_property("punto_dentro", al_mondo(o, yaw0, letto_c["posizione_cm"]))
                        except Exception:  # noqa: BLE001
                            avviso("%s: PuntoDentro non messo: da dentro servirebbe la chiave" % nome)
            elif ruolo == "letto":
                if classe_letto is None:
                    avviso("manca /Game/Fab/Letto/BP_Letto: niente letti")
                    continue
                a = metti_letto(classe_letto, mondo, dove, yaw, nome)
            elif ar.get("pezzo"):
                mp = pezzi.get(ar["pezzo"])
                if mp is None:
                    avviso("%s: manca il modello %s" % (nome, ar["pezzo"]))
                    continue
                a = metti_mesh(mp, dove, yaw, nome, sy)
                cop = COPERCHI.get(ar["pezzo"])
                if cop is None and ar.get("coperchio"):
                    su = dati.get("pezzi", {}).get(ar["coperchio"], {}).get("posizione_sulla_cassa_cm", [0.0, 0.0, 0.0])
                    cop = (ar["coperchio"], (float(su[0]), float(su[1]), float(su[2])))
                if a and cop and pezzi.get(cop[0]):
                    c2 = metti_mesh(pezzi[cop[0]], al_mondo(dove, yaw, cop[1]), yaw, nome + " coperchio", sy)
                    if c2:
                        mia(c2, nome + " coperchio")
                        coperchio_messo = c2
            else:
                conti["solo il posto (%s)" % ruolo] = conti.get("solo il posto (%s)" % ruolo, 0) + 1
                continue
        except Exception as ex:  # noqa: BLE001
            avviso("%s (%s): %s" % (nome, ruolo, ex))
            if a is not None:
                try:
                    attori.destroy_actor(a)
                except Exception:  # noqa: BLE001
                    pass
            continue
        if a is None:
            avviso("non riesco a mettere %s" % nome)
            continue
        mia(a, nome)
        conti[ruolo] = conti.get(ruolo, 0) + 1
        if ruolo == "letto":
            letti_messi.append(a)
        elif ruolo == "baule":
            bauli_messi.append((a, coperchio_messo))
    # i bauli che entrano in un letto (il nostro letto e' piu' grande di quello dei dati) si scostano, come da Bruno
    for cassa, cop in bauli_messi:
        try:
            co, ce = ingombro_mesh(cassa)
            for lt in letti_messi:
                lo, le = ingombro_mesh(lt)
                if abs(co.z - lo.z) > 150.0:
                    continue
                px = (ce.x + le.x) - abs(co.x - lo.x)
                py = (ce.y + le.y) - abs(co.y - lo.y)
                if px <= -6.0 or py <= -6.0:
                    continue
                if min(px, py) > 80.0:
                    avviso("%s e' tutto dentro un letto (%.0f cm): lo lascio, da guardare" % (cassa.get_actor_label(), min(px, py)))
                    continue
                if px < py:
                    sposta = unreal.Vector((px + 6.0) * (1.0 if co.x >= lo.x else -1.0), 0.0, 0.0)
                else:
                    sposta = unreal.Vector(0.0, (py + 6.0) * (1.0 if co.y >= lo.y else -1.0), 0.0)
                for pezzo in (cassa, cop):
                    if pezzo is not None:
                        q = pezzo.get_actor_location()
                        pezzo.set_actor_location(unreal.Vector(q.x + sposta.x, q.y + sposta.y, q.z), False, False)
                scrivi("  %s staccato dal letto di (%+.0f, %+.0f) cm" % (cassa.get_actor_label(), sposta.x, sposta.y))
                break
        except Exception as ex:  # noqa: BLE001
            avviso("baule e letto: %s" % ex)

    # 6b. il contorno: l'insegna sta sul muro (quota dal pavimento); abbeveratoio e palo stanno fuori, sul prato
    for chi, c in contorno:
        nome = "%s %s" % (OSTERIA_NOME, chi)
        try:
            mp = pezzi.get(c["pezzo"])
            if mp is None:
                avviso("%s: manca il modello %s" % (nome, c["pezzo"]))
                continue
            p = c["posizione_cm"]
            dove = al_mondo(o, yaw0, p)
            # (04/12) tutti i pezzi del cortile stanno fuori: quelli a quota 0 si appoggiano al prato; l'insegna (285) sta
            # sul muro, alla quota del pavimento
            if abs(p[2]) < 1.0:
                q = terreno(mondo, dove.x, dove.y, o.z)
                if q is not None:
                    dove = unreal.Vector(dove.x, dove.y, q)
                    if o.z - q > 60.0:
                        scrivi("  %s: li' il prato e' %.0f cm sotto il pavimento" % (chi, o.z - q))
            if c.get("apre"):
                # le ante del cancello: porte vere (si aprono), con il verso scritto nei dati
                num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(c.get("apre", "")))
                verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
                a = porta_vera(classe_porta, mp, dove, yaw0 + float(c.get("yaw", 0)), verso, None, nome, sy)
            else:
                a = metti_mesh(mp, dove, yaw0 + float(c.get("yaw", 0)), nome, sy)
            if a:
                mia(a, nome)
                conti["cortile"] = conti.get("cortile", 0) + 1
            if c.get("luce_cm"):
                lp = al_mondo(o, yaw0, (c["luce_cm"][0], c["luce_cm"][1], 0.0))
                l = luce_calda(unreal.Vector(lp.x, lp.y, dove.z + float(c["luce_cm"][2])), nome + " luce", LUCE_INTENSITA,
                               LUCE_RAGGIO_FUORI)
                if l:
                    mia(l, nome + " luce")
                    conti["luce"] = conti.get("luce", 0) + 1
        except Exception as ex:  # noqa: BLE001
            avviso("%s: %s" % (nome, ex))

    # 7. la sala (04/12): i posti vengono da sala_arredi. Tavolo e panche sono i nostri (quelli della locanda di Bruno):
    # - il tavolo lungo (280 x 80) sono due dei nostri 140 x 70 di fila, con una panca per parte ciascuno;
    # - il tavolo del fuoco (tondo da 90 nei dati) e' il nostro stretto a 80 x 80, con due panche corte da 90;
    # - il tavolo della nicchia (100 x 70, lungo X) non ha panche: la panca a L e' gia' nel modello.
    tavolo = unreal.load_asset(LOCANDA_TAVOLO)
    sala = e.get("sala_arredi", {})
    centri = {t.get("nome"): t.get("centro_cm") for t in sala.get("tavoli", []) if t.get("centro_cm")}
    cl = centri.get("tavolo_lungo", [-370.0, -60.0, 0.0])
    cf = centri.get("tavolo_del_fuoco", [-620.0, -100.0, 0.0])
    cn = centri.get("tavolo_della_nicchia", [-90.0, -275.0, 0.0])
    # nome, centro x, centro y, lungo, largo, asse del lato lungo, lunghezza delle panche (0 = niente panche)
    tavoli = (("tavolo_lungo_1", cl[0], cl[1] - 35.0, 140.0, 70.0, "Y", 140.0),
              ("tavolo_lungo_2", cl[0], cl[1] + 95.0, 140.0, 70.0, "Y", 140.0),
              ("tavolo_del_fuoco", cf[0], cf[1], 80.0, 80.0, "Y", 90.0),
              ("tavolo_della_nicchia", cn[0], cn[1], 100.0, 70.0, "X", 0.0))
    for nome_t, tx, ty, t_lungo, t_largo, asse, panca_lunga in tavoli:
        dove = al_mondo(o, yaw0, (tx, ty, 0.0))
        if isinstance(tavolo, unreal.StaticMesh):
            bb = tavolo.get_bounding_box()
            lx, ly = max(bb.max.x - bb.min.x, 1.0), max(bb.max.y - bb.min.y, 1.0)
            # il lato lungo del modello va lungo l'asse chiesto (del pezzo): se serve si gira di 90
            lungo_in_x = lx > ly
            gira_tavolo = (90.0 if lungo_in_x else 0.0) if asse == "Y" else (0.0 if lungo_in_x else 90.0)
            lungo, corto = max(lx, ly), min(lx, ly)
            s_lungo, s_corto = min(1.0, t_lungo / lungo), min(1.0, t_largo / corto)
            scala = unreal.Vector(s_lungo, s_corto, 1.0) if lungo_in_x else unreal.Vector(s_corto, s_lungo, 1.0)
            ccx, ccy = (bb.min.x + bb.max.x) / 2.0 * scala.x, (bb.min.y + bb.max.y) / 2.0 * scala.y
            a = attori.spawn_actor_from_object(tavolo, al_mondo(dove, yaw0 + gira_tavolo, (-ccx, -ccy, -bb.min.z)),
                                               unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + gira_tavolo))
            if a:
                a.set_actor_scale3d(scala)
                mia(a, "%s %s" % (OSTERIA_NOME, nome_t))
                conti["tavolo"] = conti.get("tavolo", 0) + 1
        if panca_lunga <= 0.0:
            continue
        for lato, segno in (("ovest", -1.0), ("est", 1.0)):
            # chi siede guarda il tavolo: il davanti della panca e' la sua +X, quindi quella a est si gira
            a = attori.spawn_actor_from_class(classe_panca, al_mondo(o, yaw0, (tx + segno * PANCA_DAL_TAVOLO, ty, 0.0)),
                                              unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + (180.0 if segno > 0 else 0.0)))
            if a:
                a.set_actor_scale3d(unreal.Vector(1.0, panca_lunga / 180.0, 1.0))
                if "Trave" in mat:
                    for comp in a.get_components_by_class(unreal.StaticMeshComponent):
                        comp.set_material(0, mat["Trave"])
                mia(a, "%s %s panca %s" % (OSTERIA_NOME, nome_t, lato))
                conti["panca"] = conti.get("panca", 0) + 1
    if not isinstance(tavolo, unreal.StaticMesh):
        avviso("osteria: manca %s: la sala ha le panche ma non i tavoli" % LOCANDA_TAVOLO)

    # 7b. (08/12) le panche vere sotto il portico: girate verso la strada (il davanti della panca e' la sua +X)
    for k, (bx, by, lunga) in enumerate(OSTERIA_PANCHE_PORTICO):
        try:
            a = attori.spawn_actor_from_class(classe_panca, al_mondo(o, yaw0, (bx, by, 0.0)),
                                              unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 - 90.0))
            if a:
                a.set_actor_scale3d(unreal.Vector(1.0, lunga / 180.0, 1.0))
                for comp in a.get_components_by_class(unreal.StaticMeshComponent):
                    comp.set_visibility(False, False)
                    comp.set_hidden_in_game(True, False)
                mia(a, "%s panca del portico %d" % (OSTERIA_NOME, k + 1))
                conti["panca del portico"] = conti.get("panca del portico", 0) + 1
        except Exception as ex:  # noqa: BLE001
            avviso("osteria: panca del portico %d non messa (%s)" % (k + 1, ex))

    # 8. le luci: quelle della sala e del portico dai dati (fuoco, bancone, nicchia, portico), piu' stalla e di sopra
    luci = [(str(l.get("cosa", "luce")), tuple(l["cm"])) for l in sala.get("luci_cm", []) if l.get("cm")] + list(OSTERIA_LUCI)
    for chi, p in luci:
        try:
            l = luce_calda(al_mondo(o, yaw0, p), "%s luce %s" % (OSTERIA_NOME, chi), LUCE_INTENSITA, 650.0)
            if l:
                mia(l, "%s luce %s" % (OSTERIA_NOME, chi))
                conti["luce"] = conti.get("luce", 0) + 1
        except Exception as ex:  # noqa: BLE001
            avviso("osteria: luce %s non messa (%s)" % (chi, ex))

    # 9. l'ostessa dietro il bancone, girata verso la sala (come Bruno in metti_png.py: l'origine del PNG sta 92 cm
    # sopra i piedi). Ha l'etichetta dell'osteria, non quella dei PNG: cosi' si sposta con l'osteria e metti_png.py
    # non la toglie.
    od = sala.get("oste_dietro_il_bancone", {})
    op = od.get("in_piedi_cm") or [OSTERIA_OSTE[0], OSTERIA_OSTE[1], 0.0]
    oste_yaw = float(od.get("yaw", OSTERIA_OSTE[2]))
    oste = al_mondo(o, yaw0, (op[0], op[1], 0.0))
    classe_png = getattr(unreal, "ValdorsoPNG", None)
    if classe_png is None:
        avviso("osteria: manca la classe C++ ValdorsoPNG: niente ostessa")
    else:
        try:
            png = attori.spawn_actor_from_class(classe_png, unreal.Vector(oste.x, oste.y, oste.z + 92.0),
                                                unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + oste_yaw))
            if png is None:
                avviso("osteria: non riesco a mettere l'ostessa")
            else:
                png.set_editor_property("dialogo", unreal.Name(OSTERIA_OSTESSA[0]))
                for prop, valore in (("donna", True), ("testa", -1)):
                    try:
                        png.set_editor_property(prop, valore)
                    except Exception as ex:  # noqa: BLE001
                        avviso("ostessa: non riesco a impostare %s (%s)" % (prop, ex))
                mia(png, OSTERIA_OSTESSA[1])
                conti["ostessa"] = 1
        except Exception as ex:  # noqa: BLE001
            avviso("osteria: ostessa non messa (%s)" % ex)
    soglia = e.get("ingressi", {}).get("osteria", {}).get("centro_soglia_cm", [-585, -400, 0])
    ws = al_mondo(o, yaw0, soglia)
    # 9b. (05/12, v0.2.8.1) il banco dell'osteria: un AValdorsoBanco invisibile sul bancone, davanti a Gemma (E vicino:
    # «Ordina da Gemma»). Serve il C++ con il tipo Osteria: se non c'e' ancora, lo dice e va avanti.
    classe_banco = getattr(unreal, "ValdorsoBanco", None)
    tipo_osteria = getattr(getattr(unreal, "ValdorsoTipoBanco", None), "OSTERIA", None)
    if classe_banco is None or tipo_osteria is None:
        avviso("osteria: manca il banco di tipo Osteria nel C++ (compilare Valdorso, poi rilanciare «Mura: 15b»): "
               "da Gemma per ora non si ordina")
    else:
        try:
            verso_sala = math.radians(oste_yaw)
            pb = al_mondo(o, yaw0, (op[0] + 75.0 * math.cos(verso_sala), op[1] + 75.0 * math.sin(verso_sala), 95.0))
            banco = attori.spawn_actor_from_class(classe_banco, pb, unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
            if banco:
                banco.set_editor_property("banco", tipo_osteria)
                mia(banco, "%s banco" % OSTERIA_NOME)
                conti["banco"] = 1
        except Exception as ex:  # noqa: BLE001
            avviso("osteria: banco non messo (%s)" % ex)
    with open(file_posto, "w", encoding="utf-8") as g:
        json.dump({"x": o.x, "y": o.y, "z": o.z, "yaw": yaw0,
                   "oste": {"x": oste.x, "y": oste.y, "z": oste.z, "yaw": yaw0 + oste_yaw},
                   "soglia": {"x": ws.x, "y": ws.y, "z": ws.z}}, g, indent=1)
    scrivi("posto dell'oste (dietro il bancone): (%.0f, %.0f, %.0f); soglia: (%.0f, %.0f)" % (oste.x, oste.y, oste.z, ws.x, ws.y))
    # (08/12) Anche la TERRA BATTUTA e' dipinta da Claude per questo posto, nel canale B di
    # V:/Texture/valdorso/valle/T_ValleMaschere_3000.png: il cortile, davanti al portico e due sentieri fino alla strada.
    # 10. (04/12) niente erba sotto l'osteria e nel cortile: la maschera T_SenzaErba (V:/Texture/valdorso/villaggio) ha
    # la macchia dell'osteria, dipinta da Claude per il posto (-12247, 18570), yaw -174,2; il materiale della valle la
    # rilegge e l'erba si ricalcola (come per il passo). Se l'osteria si sposta, la macchia va ridipinta.
    if math.hypot(o.x - OSTERIA_MASCHERA[0], o.y - OSTERIA_MASCHERA[1]) > 100.0 or abs(((yaw0 - OSTERIA_MASCHERA[2] + 180.0) % 360.0) - 180.0) > 2.0:
        avviso("osteria: il posto e' cambiato: la maschera senza erba e' ancora quella del posto di prima (dillo a Claude)")
    valle = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()),
                         "Python", "usati", "crea_materiale_valle.py")
    try:
        with open(valle, "r", encoding="utf-8") as g:
            exec(compile(g.read(), valle, "exec"), {"__name__": "__main__"})
        unreal.SystemLibrary.execute_console_command(mondo, "grass.FlushCache")
        scrivi("materiale della valle rifatto (T_SenzaErba con l'osteria) ed erba ricalcolata")
    except Exception as ex:  # noqa: BLE001
        avviso("osteria: materiale della valle non rifatto (%s): lanciare a mano usati/crea_materiale_valle.py" % ex)
    scrivi("messi: " + ", ".join("%s %d" % (k, conti[k]) for k in sorted(conti)))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO e salvato. Da guardare (e mandare due foto a Claude: una da fuori, una della sala): la porta guarda la "
           "strada? l'erba esce dal pavimento? Se il posto non va: sposta la telecamera e rilancia «Mura: 15».")


# ---------------------------------------------------------------------------------------------------------------------
# (08/12, verso la 0.2.8.1) «Mura: 16. il legno nuovo delle travi». T_Trave (la texture di Claude per travi, porte e
# mobili: MI_Villaggio_Trave) aveva la venatura ad anelli larghi, «a onde», brutta su banconi, pilastri e bauli (foto di
# Fra del 04/12). Claude l'ha rifatta a fibra dritta (T_Trave.png e T_Trave_N.png in V:/Texture/valdorso/villaggio; le
# vecchie sono T_Trave_prima_08-12.png e T_Trave_N_prima_08-12.png). Questa voce le reimporta sopra quelle che ci sono in
# /Game/Valle/Villaggio/Texture: il materiale non cambia, quindi cambia tutto il legno del villaggio insieme.
# Per tornare indietro: rimettere i due file «prima» con il loro nome e rilanciare.
LEGNO_CARTELLA = "V:/Texture/valdorso/villaggio"
LEGNO_DEST = "/Game/Valle/Villaggio/Texture"


# ------------------------------------------------------------------------------------------------ (09/12, v0.2.9) le armature
# La consegna della chat 3D dell'08/12 (V:/Texture/valdorso/armature): 24 pezzi d'armatura (tre corredi di otto) e i 5
# pezzi della bottega dell'armaiolo. "Mura: 17" li importa in /Game/Valle/Armature (da li' li prende il C++:
# UValdorsoArmiComponent::PezzoArmatura). "Mura: 18" mette la bottega dove guarda la telecamera: il banco con il lato di
# lavoro verso di te, il manichino e la cesta ai lati, e sul banco l'AValdorsoBanco di tipo Armaiolo (E: le armature).
# La rastrelliera e l'insegna sono da muro: si importano, ma non le metto (non so dov'e' il muro).
ARMATURE_CARTELLA = "V:/Texture/valdorso/armature"
ARMATURE_DEST = "/Game/Valle/Armature"
ARMATURE_CORREDI = ("Cuoio", "Maglia", "Piastre")
ARMATURE_PEZZI = ("Elmo", "Pettorale", "Spallaccio_Sx", "Spallaccio_Dx", "Bracciale_Sx", "Bracciale_Dx", "Schiniere_Sx", "Schiniere_Dx")
ARMAIOLO_PEZZI = ("SM_Armaiolo_Banco", "SM_Armaiolo_Manichino", "SM_Armaiolo_Rastrelliera", "SM_Armaiolo_Cesta", "SM_Armaiolo_Insegna",
                  # (09/12 sera) i due che stanno in piedi da soli, per la tettoia senza muri
                  "SM_Armaiolo_Insegna_Palo", "SM_Armaiolo_Rastrelliera_Piedi")
ARMAIOLO = "ValdorsoArmaiolo"
ARMAIOLO_LIVELLO = "Valle/Villaggio/Armaiolo"
ARMAIOLO_POSTO = "armaiolo_posto.json"


def armature_importa():
    """Importa i 29 modelli in /Game/Valle/Armature con i materiali del villaggio dove lo slot li ha (ferro, legno);
    cuoio, maglia e stoffa tengono il colore del modello. Restituisce i modelli per nome."""
    global CARTELLA, PEZZI
    nomi = ["SM_Armatura_%s_%s" % (c, p) for c in ARMATURE_CORREDI for p in ARMATURE_PEZZI] + list(ARMAIOLO_PEZZI)
    if not os.path.isdir(ARMATURE_CARTELLA + "/glb"):
        avviso("armature: manca la cartella %s/glb: niente" % ARMATURE_CARTELLA)
        return {}
    mat = materiali()
    vecchia_cartella, vecchi_pezzi = CARTELLA, PEZZI
    CARTELLA, PEZZI = ARMATURE_CARTELLA, ARMATURE_DEST
    # (cuoio, maglia e stoffa non hanno un materiale del villaggio: e' voluto, niente avviso per loro)
    prima = len(righe)
    try:
        pezzi = importa(nomi, mat)
    finally:
        CARTELLA, PEZZI = vecchia_cartella, vecchi_pezzi
    voluti = ("lo slot cuoio", "lo slot maglia", "lo slot stoffa")
    righe[prima:] = [r for r in righe[prima:] if not (r.startswith("ATTENZIONE") and any(v in r for v in voluti))]
    scrivi("armature: %d modelli su %d in %s" % (len(pezzi), len(nomi), ARMATURE_DEST))
    return pezzi


def fai_armature():
    pezzi = armature_importa()
    attesi = len(ARMATURE_CORREDI) * len(ARMATURE_PEZZI) + len(ARMAIOLO_PEZZI)
    if len(pezzi) < attesi:
        avviso("armature: non ci sono tutti i modelli (%d su %d)" % (len(pezzi), attesi))
    scrivi("armature: fatto. Per vederle: in Play indossa un pezzo dallo zaino (clic destro). Per sistemarle sul corpo: "
           "Valdorso.Armatura.Presa <pezzo> x y z pitch yaw roll")


def fai_armaiolo():
    classe_banco = getattr(unreal, "ValdorsoBanco", None)
    tipo = getattr(getattr(unreal, "ValdorsoTipoBanco", None), "ARMAIOLO", None)
    if classe_banco is None or tipo is None:
        avviso("armaiolo: manca il banco di tipo Armaiolo nel C++ (compilare Valdorso, poi rilanciare): non ho messo niente")
        return
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not any(isinstance(a, unreal.Landscape) for a in attori.get_all_level_actors()):
        avviso("armaiolo: nel livello aperto non c'e' il paesaggio. Apri L_Valle.")
        return
    punto, cam = punto_guardato(mondo)
    if punto is None:
        avviso("armaiolo: %s. Non ho messo niente." % cam)
        return
    pezzi = {}
    for n in ARMAIOLO_PEZZI:
        a = unreal.load_asset("%s/%s.%s" % (ARMATURE_DEST, n, n))
        if isinstance(a, unreal.StaticMesh):
            pezzi[n] = a
    if "SM_Armaiolo_Banco" not in pezzi:
        pezzi = armature_importa()
    if "SM_Armaiolo_Banco" not in pezzi:
        avviso("armaiolo: manca il modello del banco: non ho messo niente")
        return
    # il lato di lavoro del banco (+X del pezzo) verso la telecamera
    yaw0 = round(math.degrees(math.atan2(cam.y - punto.y, cam.x - punto.x)), 1)
    # via la bottega di prima
    tolti = 0
    for a in list(attori.get_all_level_actors()):
        try:
            if a.actor_has_tag(unreal.Name(ARMAIOLO)):
                attori.destroy_actor(a)
                tolti += 1
        except Exception:  # noqa: BLE001
            pass
    if tolti:
        scrivi("armaiolo: tolti %d pezzi della bottega di prima" % tolti)

    def a_terra(locale):
        p = al_mondo(unreal.Vector(punto.x, punto.y, punto.z), yaw0, locale)
        q = terreno(mondo, p.x, p.y, punto.z)
        return unreal.Vector(p.x, p.y, (q if q is not None else punto.z) + locale[2])

    def mio(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path(ARMAIOLO_LIVELLO)
        a.set_editor_property("tags", [unreal.Name(ARMAIOLO)])
        return a

    messi = 0
    for n, locale, giro in (("SM_Armaiolo_Banco", (0.0, 0.0, 0.0), 0.0),
                            ("SM_Armaiolo_Manichino", (-30.0, 160.0, 0.0), 20.0),
                            ("SM_Armaiolo_Cesta", (40.0, -135.0, 0.0), 0.0)):
        m = pezzi.get(n)
        if m is None:
            avviso("armaiolo: manca %s" % n)
            continue
        a = attori.spawn_actor_from_object(m, a_terra(locale), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + giro))
        if a:
            mio(a, "Armaiolo %s" % n.replace("SM_Armaiolo_", ""))
            messi += 1
    try:
        pb = a_terra((60.0, 0.0, 95.0))
        banco = attori.spawn_actor_from_class(classe_banco, pb, unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
        if banco:
            banco.set_editor_property("banco", tipo)
            mio(banco, "Armaiolo banco (E: le armature)")
            messi += 1
    except Exception as ex:  # noqa: BLE001
        avviso("armaiolo: banco non messo (%s)" % ex)
    with open(file_claude(ARMAIOLO_POSTO), "w", encoding="utf-8") as g:
        json.dump({"x": punto.x, "y": punto.y, "z": punto.z, "yaw": yaw0}, g, indent=1)
    scrivi("armaiolo: messi %d pezzi in (%.0f, %.0f, %.0f), lato di lavoro verso %.0f gradi. Rastrelliera e insegna sono da "
           "muro: importate, non messe. Salva il livello (Ctrl+S)." % (messi, punto.x, punto.y, punto.z, yaw0))


def fai_ansaldo():
    """(09/12) Ansaldo «Ribattino», l'armaiolo, in piedi al lato di lavoro del suo banco (dove sta adesso: anche se e'
    stato spostato a mano), e il punto E del banco rimesso sopra il banco."""
    classe_png = getattr(unreal, "ValdorsoPNG", None)
    if classe_png is None:
        avviso("ansaldo: manca la classe C++ ValdorsoPNG: non ho messo niente")
        return
    banco_legno = None
    punto_e = None
    for a in list(attori.get_all_level_actors()):
        try:
            if not a.actor_has_tag(unreal.Name(ARMAIOLO)):
                continue
        except Exception:  # noqa: BLE001
            continue
        if isinstance(a, classe_png):
            attori.destroy_actor(a)          # l'Ansaldo di prima
        elif isinstance(a, unreal.StaticMeshActor) and ("Insegna" in a.get_actor_label() or "Rastrelliera" in a.get_actor_label()):
            attori.destroy_actor(a)          # l'insegna e la rastrelliera di prima
        elif isinstance(a, unreal.StaticMeshActor) and "Banco" in a.get_actor_label():
            banco_legno = a
        elif a.get_class().get_name().startswith("ValdorsoBanco"):
            punto_e = a
    if banco_legno is None:
        avviso("ansaldo: non trovo il banco dell'armaiolo nel livello (lancia prima 'Mura: 18'): non ho messo niente")
        return
    dove = banco_legno.get_actor_location()
    yaw0 = banco_legno.get_actor_rotation().yaw
    # il posto dell'armaiolo dalla scheda della chat 3D: (75, 0, 0) davanti al lato di lavoro, girato verso il banco
    p = al_mondo(dove, yaw0, (75.0, 0.0, 0.0))
    try:
        png = attori.spawn_actor_from_class(classe_png, unreal.Vector(p.x, p.y, dove.z + 92.0),
                                            unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + 180.0))
        if png is None:
            avviso("ansaldo: non riesco a metterlo")
        else:
            png.set_editor_property("dialogo", unreal.Name("Ansaldo"))
            for prop, valore in (("donna", False), ("testa", -1)):
                try:
                    png.set_editor_property(prop, valore)
                except Exception as ex:  # noqa: BLE001
                    avviso("ansaldo: non riesco a impostare %s (%s)" % (prop, ex))
            png.set_actor_label("Ansaldo «Ribattino», l'armaiolo")
            png.set_folder_path(ARMAIOLO_LIVELLO)
            png.set_editor_property("tags", [unreal.Name(ARMAIOLO)])
            scrivi("ansaldo: messo al suo banco in (%.0f, %.0f, %.0f)" % (p.x, p.y, dove.z))
    except Exception as ex:  # noqa: BLE001
        avviso("ansaldo: non messo (%s)" % ex)
    if punto_e is not None:
        q = al_mondo(dove, yaw0, (20.0, 0.0, 0.0))
        punto_e.set_actor_location(unreal.Vector(q.x, q.y, dove.z + 95.0), False, False)
        scrivi("ansaldo: il punto E del banco rimesso sopra il banco")
    else:
        avviso("ansaldo: non trovo il punto E del banco ('Armaiolo banco (E: le armature)'): rilancia 'Mura: 18'")
    # (09/12 sera) l'insegna sul palo e la rastrelliera in piedi (i due pezzi che non vogliono un muro): l'insegna
    # davanti, allo spigolo del banco, girata perche' si legga arrivando; la rastrelliera di fianco, oltre il manichino
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    nuovi = {}
    for n in ("SM_Armaiolo_Insegna_Palo", "SM_Armaiolo_Rastrelliera_Piedi"):
        m = unreal.load_asset("%s/%s.%s" % (ARMATURE_DEST, n, n))
        if isinstance(m, unreal.StaticMesh):
            nuovi[n] = m
    if len(nuovi) < 2:
        importati = armature_importa()
        for n in ("SM_Armaiolo_Insegna_Palo", "SM_Armaiolo_Rastrelliera_Piedi"):
            if n in importati:
                nuovi[n] = importati[n]
    for n, locale, giro in (("SM_Armaiolo_Insegna_Palo", (190.0, -170.0, 0.0), 90.0),
                            ("SM_Armaiolo_Rastrelliera_Piedi", (-30.0, 275.0, 0.0), 0.0)):
        m = nuovi.get(n)
        if m is None:
            avviso("ansaldo: manca %s (e' in V:/Texture/valdorso/armature/glb?)" % n)
            continue
        w = al_mondo(dove, yaw0, locale)
        z = terreno(mondo, w.x, w.y, dove.z)
        a = attori.spawn_actor_from_object(m, unreal.Vector(w.x, w.y, z if z is not None else dove.z),
                                           unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0 + giro))
        if a:
            a.set_actor_label("Armaiolo %s" % n.replace("SM_Armaiolo_", ""))
            a.set_folder_path(ARMAIOLO_LIVELLO)
            a.set_editor_property("tags", [unreal.Name(ARMAIOLO)])
            scrivi("ansaldo: messo %s" % n)
    scrivi("ansaldo: fatto. Salva il livello (Ctrl+S).")


def fai_loggia_posto():
    """(09/12 sera) Per la chat 3D: dove va la Loggia degli artigiani. Guarda il punto sulla piazza dove ne vuoi il
    CENTRO, stando dalla parte da cui la si guardera' (la piazza): il lato aperto degli archi (-Y dell'edificio) verra'
    verso di te. Non mette niente: misura il terreno sotto l'impronta (13 x 13 m) e scrive i numeri."""
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    punto, cam = punto_guardato(mondo)
    if punto is None:
        avviso("loggia: %s. Non ho misurato niente." % cam)
        return
    # il lato aperto (-Y dell'edificio) verso la telecamera: -Y nel mondo e' (sin yaw, -cos yaw)
    yaw0 = round(math.degrees(math.atan2(cam.x - punto.x, -(cam.y - punto.y))), 1)
    quote = []
    for iy in range(-6, 7, 2):
        for ix in range(-6, 7, 2):
            w = al_mondo(unreal.Vector(punto.x, punto.y, punto.z), yaw0, (ix * 100.0 + (50.0 if ix > 0 else -50.0 if ix < 0 else 0.0),
                                                                    iy * 100.0 + (50.0 if iy > 0 else -50.0 if iy < 0 else 0.0), 0.0))
            z = terreno(mondo, w.x, w.y, punto.z)
            if z is not None:
                quote.append((ix, iy, z))
    if not quote:
        avviso("loggia: non trovo il terreno sotto l'impronta")
        return
    bassa = min(quote, key=lambda q: q[2])
    alta = max(quote, key=lambda q: q[2])

    def lato(q):
        parti = []
        if q[1] < 0:
            parti.append("davanti (verso la piazza, -Y)")
        elif q[1] > 0:
            parti.append("dietro (+Y)")
        if q[0] < 0:
            parti.append("-X")
        elif q[0] > 0:
            parti.append("+X")
        return " ".join(parti) if parti else "al centro"

    dati = {"centro": [round(punto.x, 1), round(punto.y, 1), round(punto.z, 1)], "yaw": yaw0,
            "impronta_m": 13, "dislivello_cm": round(alta[2] - bassa[2], 1),
            "punto_piu_basso": {"dove": lato(bassa), "x_m": bassa[0], "y_m": bassa[1], "z": round(bassa[2], 1)},
            "punto_piu_alto": {"dove": lato(alta), "x_m": alta[0], "y_m": alta[1], "z": round(alta[2], 1)},
            "quote": [[q[0], q[1], round(q[2], 1)] for q in quote]}
    with open(file_claude("loggia_posto.json"), "w", encoding="utf-8") as g:
        json.dump(dati, g, indent=1)
    scrivi("loggia: centro (%.0f, %.0f, %.0f), yaw %.1f (il lato aperto, -Y, guarda verso di te)" % (punto.x, punto.y, punto.z, yaw0))
    scrivi("loggia: sotto l'impronta di 13 x 13 m il terreno cambia di %.0f cm: il piu' basso %s, il piu' alto %s"
           % (alta[2] - bassa[2], lato(bassa), lato(alta)))
    scrivi("loggia: numeri in Saved/Claude/loggia_posto.json (da dare alla chat 3D). Non ho messo niente nel livello.")


# ------------------------------------------------------------------------------- (10/12, v0.2.9) la Loggia degli artigiani
# «Mura: 21. la Loggia degli artigiani». La consegna della chat 3D del 10/12 (zip Valdorso-loggia-artigiani-10-12, copiata
# in V:/Texture/valdorso/loggia): la Loggia nel posto scelto da Fra con «Mura: 20» (centro 10491, 39553), ma girata di
# mezzo giro dalla chat 3D (yaw 180,5) perche' gli archi guardino la strada del villaggio (+Y del mondo). Il posto, il
# pavimento (5530,9) e tutti i posti degli arredi vengono da Valdorso_loggia.json: lo script non sceglie niente.
# Mette: l'edificio, la porta della sala (AValdorsoPorta, senza chiave), Libro delle Arti, bacheca delle ordinazioni,
# registro dei marchi, la panca, 6 piedistalli, 6 stendardi sui pilastri, le 3 luci di dentro, i 3 pali con la lanterna
# (SM_Lanterna_Palo, quello dell'osteria) con le loro luci; sposta la «Luce lanterna 12» (il palo 12 si e' spostato di
# 3,5 m: stava in mezzo al sagrato). Poi fa da se' «Mura: 4» (fai_strade), che legge Villaggio_3000.json: il sagrato e il
# sentiero (SM_Loggia_Strada), il modello delle lanterne senza il palo 12 e il palo 12 spostato, e l'erba (T_SenzaErba
# con la Loggia, unita da Claude con il massimo pixel per pixel). E' di tutte le fasi (senza etichetta di fase).
# Gli alberi della citta' che cadessero sotto la Loggia o sul sagrato si SPENGONO (non si cancellano: «spegni»); al lancio
# dopo si riaccendono prima di ricontrollare. Il resto che c'e' li' sotto lo scrive e non lo tocca.
# (10/12, voce 8) Mette anche i tre punti con la E (AValdorsoPuntoLoggia): il Libro delle Arti, la bacheca, il registro.
# NON fa ancora: la voce 10 (il maestro prende a bottega) e Vera console (non e' ancora un PNG).
LOGGIA = "V:/Texture/valdorso/loggia"
LOGGIA_DATI = "Valdorso_loggia.json"
LOGGIA_TAG = "ValdorsoLoggia"
LOGGIA_SPENTO = "ValdorsoLoggiaSpento"        # un albero della citta' spento perche' stava sotto la Loggia
LOGGIA_NOME = "Loggia degli artigiani"
LOGGIA_CARTELLA = "Valle/Villaggio/Loggia degli artigiani"
LOGGIA_PIANTA = 150000.0                      # Pianta (Villaggio_3000.json) = mondo + 150000 in x e y
LOGGIA_SAGRATO = (-760.0, 760.0, -1800.0, -700.0)   # x0, x1, y0, y1 nel sistema della Loggia: davanti agli archi
# (10/12 sera, deciso da Fra: «non ha senso che stiano SULLA strada») i pali che stavano sulla terra battuta sono
# stati spostati da Claude nel prato accanto, con il braccio verso la strada: la 12 (SM_Lanterna12_Loggia) e i pali delle
# luci 5, 10 e 11 dentro SM_Villaggio_Lanterne; L1 e L3 della Loggia nei dati della Loggia. Qui le luci dei pali del
# villaggio: nome, posti dove puo' essere adesso (x, y del mondo), posto nuovo, + z se parte dal primo posto.
LUCI_SPOSTATE = (("Luce lanterna 12", ((10355.0, 40828.0), (10005.0, 40828.0)), (10005.7, 41088.7), 2.1),
                 ("Luce lanterna 5", ((21355.0, 42428.0),), (21261.6, 42045.7), 0.0),
                 ("Luce lanterna 10", ((16155.0, 46228.0),), (15825.0, 46229.1), 0.0),
                 ("Luce lanterna 11", ((16155.0, 50228.0),), (15825.0, 50229.1), 0.0),
                 # (10/12, 22:50, Fra: «queste due le sposterei», «questa e' ancora qui») i due pali appiccicati sul
                 # bordo ovest della piazza vanno ai due lati dell'imbocco della strada ovest; quello all'imbocco della
                 # strada est va nel prato a nord
                 ("Luce lanterna 0", ((13355.0, 40728.0),), (12649.9, 40705.0), 0.0),
                 ("Luce lanterna 9", ((12955.0, 40828.0),), (12650.1, 41245.0), 0.0),
                 ("Luce lanterna 4", ((17755.0, 42428.0),), (17865.4, 42042.1), 0.0))
# la base dei pali spostati (x, y del mondo): da dove a dove. Sono pezzi del villaggio, la quota non si adatta da sola:
# dopo «Mura: 4» si guarda che il prato sia alla stessa quota
PALI_SPOSTATI = (("palo 12", (9950.0, 40828.6), (10005.6, 41143.7)),
                 ("palo della luce 5", (21300.0, 42429.0), (21261.7, 41990.7)),
                 ("palo della luce 10", (16100.0, 46229.0), (15770.0, 46229.0)),
                 ("palo della luce 11", (16100.0, 50229.0), (15770.0, 50229.0)),
                 ("palo della luce 0", (13300.0, 40729.0), (12650.0, 40650.0)),
                 ("palo della luce 9", (12900.0, 40829.0), (12650.0, 41300.0)),
                 ("palo della luce 4", (17700.0, 42429.0), (17860.7, 41987.3)))


def fai_loggia():
    global CARTELLA
    f = LOGGIA + "/" + LOGGIA_DATI
    if not os.path.exists(f):
        avviso("loggia: manca %s (va copiata la consegna della chat 3D): niente" % f)
        return
    with open(f, "r", encoding="utf-8-sig") as g:
        dati = json.load(g)
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    if classe_porta is None:
        avviso("loggia: manca la classe C++ ValdorsoPorta: compila")
        return
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    if not any(isinstance(a, unreal.Landscape) for a in attori.get_all_level_actors()):
        avviso("loggia: nel livello aperto non c'e' il paesaggio. Apri L_Valle.")
        return
    posto = dati["posto"]
    oc = posto["origine_mondo_cm"]
    o = unreal.Vector(float(oc[0]), float(oc[1]), float(oc[2]))
    yaw0 = float(posto["yaw_mondo"])
    sy = numero_specchio() or 1.0

    # 1. i pezzi: l'edificio e gli arredi dalla cartella della Loggia; il palo con la lanterna e' quello dell'osteria.
    # carta (fogli, libro, registro) e stoffa (drappi, copertine) tengono il colore del modello: e' voluto.
    mat = materiali()
    materiali_interni()               # pavimento_pietra e pavimento_legno (le lastre e il tavolato della sala)
    nomi = {"SM_Loggia_Artigiani", "SM_Loggia_Anta"}
    for ar in dati.get("arredi", []):
        if ar.get("pezzo"):
            nomi.add(ar["pezzo"])
    vecchia = CARTELLA
    CARTELLA = LOGGIA
    prima = len(righe)
    try:
        pezzi = importa(sorted(nomi), mat)
    finally:
        CARTELLA = vecchia
    righe[prima:] = [r for r in righe[prima:] if not (r.startswith("ATTENZIONE") and ("lo slot carta" in r or "lo slot stoffa" in r))]
    palo = None
    if libreria.does_asset_exist("%s/SM_Lanterna_Palo" % PEZZI):
        palo = unreal.load_asset("%s/SM_Lanterna_Palo" % PEZZI)
    if not isinstance(palo, unreal.StaticMesh):
        CARTELLA = LOCANDE
        try:
            palo = importa(["SM_Lanterna_Palo"], mat).get("SM_Lanterna_Palo")
        finally:
            CARTELLA = vecchia
    modello = pezzi.get("SM_Loggia_Artigiani")
    if modello is None:
        avviso("loggia: il modello SM_Loggia_Artigiani non c'e': niente")
        return

    def mia(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path(LOGGIA_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(LOGGIA_TAG)])
        return a

    # 2. via quello messo da un lancio di prima; gli alberi spenti allora si riaccendono (si ricontrollano sotto)
    tolte, riaccesi = 0, 0
    for a in attori.get_all_level_actors():
        if not a:
            continue
        if a.actor_has_tag(LOGGIA_TAG):
            attori.destroy_actor(a)
            tolte += 1
        elif a.actor_has_tag(LOGGIA_SPENTO):
            spegni(a, False)
            a.set_editor_property("tags", [t for t in a.get_editor_property("tags") if str(t) != LOGGIA_SPENTO])
            riaccesi += 1
    if tolte or riaccesi:
        scrivi("tolte %d cose messe prima; riaccesi %d alberi spenti prima" % (tolte, riaccesi))

    # 3. il terreno sotto: il pavimento e' a quota fissa (dai dati); qui si guarda soltanto che torni
    x0, x1, y0, y1 = -650.0, 650.0, -670.0, 670.0
    quote = []
    for i in range(7):
        for j in range(7):
            lx, ly = x0 + (x1 - x0) * i / 6.0, y0 + (y1 - y0) * j / 6.0
            w = al_mondo(o, yaw0, (lx, ly, 0.0))
            q = terreno(mondo, w.x, w.y, o.z)
            if q is not None:
                quote.append((q, lx, ly))
    if len(quote) < 40:
        avviso("loggia: non riesco a misurare il prato sotto (%d punti su 49). Non ho messo niente." % len(quote))
        return
    alto, basso = max(quote), min(quote)
    scrivi("prato sotto la Loggia: da %.0f a %.0f; pavimento a %.0f (cioe' da %.0f a %.0f cm sopra il prato); "
           "il piu' alto in (%.0f, %.0f), il piu' basso in (%.0f, %.0f) del sistema della Loggia"
           % (basso[0], alto[0], o.z, o.z - alto[0], o.z - basso[0], alto[1], alto[2], basso[1], basso[2]))
    if alto[0] > o.z - 2.0:
        avviso("loggia: in (%.0f, %.0f) il prato arriva a %.0f cm dal pavimento: lo copre (da guardare)"
               % (alto[1], alto[2], o.z - alto[0]))
    if o.z - basso[0] > 95.0:
        avviso("loggia: in (%.0f, %.0f) il pavimento e' %.0f cm sopra il prato: la fondazione (100) quasi non basta"
               % (basso[1], basso[2], o.z - basso[0]))

    # 4. che cosa c'e' gia' sotto la Loggia e sul sagrato: gli alberi della citta' si spengono, il resto si scrive
    a0 = math.radians(yaw0)
    ing = posto.get("ingombro_cm", {})
    zone = (("sotto la Loggia", (float(ing.get("x", [-690, 695])[0]), float(ing.get("x", [-690, 695])[1]),
                                 float(ing.get("y", [-720, 715])[0]), float(ing.get("y", [-720, 715])[1]))),
            ("sul sagrato", LOGGIA_SAGRATO))
    spenti, vicine, bosco = [], [], 0
    for b in attori.get_all_level_actors():
        if not b or isinstance(b, unreal.Landscape) or b.actor_has_tag(LOGGIA_TAG):
            continue
        cn = b.get_class().get_name()
        if "Landscape" in cn or "Light" in cn or "Fog" in cn or "Sky" in cn or "Volume" in cn or "HLOD" in cn:
            continue
        if "ValdorsoBosco" in cn:
            # i pezzi di bosco sono grandi: si contano solo gli alberi che cadono dentro (non si toccano)
            c = b.get_actor_location()
            if math.hypot(c.x - o.x, c.y - o.y) > 75000.0:
                continue
            for sp in b.get_editor_property("specie"):
                for t in sp.get_editor_property("dove"):
                    dx, dy = c.x + t.translation.x - o.x, c.y + t.translation.y - o.y
                    lx, ly = dx * math.cos(a0) + dy * math.sin(a0), -dx * math.sin(a0) + dy * math.cos(a0)
                    if any(z[0] <= lx <= z[1] and z[2] <= ly <= z[3] for _, z in zone):
                        bosco += 1
            continue
        bo, be = b.get_actor_bounds(False)
        if max(be.x, be.y) > 3000.0 or max(be.x, be.y, be.z) < 1.0 or abs(bo.z - o.z) > 3000.0:
            continue
        dx, dy = bo.x - o.x, bo.y - o.y
        lx, ly = dx * math.cos(a0) + dy * math.sin(a0), -dx * math.sin(a0) + dy * math.cos(a0)
        albero = b.actor_has_tag("ValdorsoAlberoCitta")
        r = 150.0 if albero else max(be.x, be.y)       # un albero: conta il tronco (1,5 m), non la chioma
        for chi, z in zone:
            if z[0] - r < lx < z[1] + r and z[2] - r < ly < z[3] + r:
                n = b.get_actor_label()
                if albero:
                    spegni(b, True)
                    b.set_editor_property("tags", list(b.get_editor_property("tags")) + [unreal.Name(LOGGIA_SPENTO)])
                    spenti.append("%s (%s)" % (n, chi))
                elif not n.startswith(("Strade", "Strada", "Lanterne", "Lanterna 12", "Luce lanterna 12", "Piazza")):
                    vicine.append("%s (%s)" % (n, chi))
                break
    scrivi("alberi della citta' spenti: %s" % (", ".join(spenti) if spenti else "nessuno"))
    if vicine:
        avviso("loggia: ci sono gia' (non toccati, da guardare): %s" % ", ".join(sorted(set(vicine))[:25]))
    else:
        scrivi("sotto la Loggia e sul sagrato non c'e' nient'altro")
    if bosco:
        avviso("loggia: %d alberi del bosco cadono sotto la Loggia o sul sagrato (non toccati: dillo a Claude)" % bosco)

    # 5. l'edificio, con il controllo dei posti dei dati (la chat 3D li da' gia' girati nel mondo: devono tornare)
    casa = metti_mesh(modello, o, yaw0, LOGGIA_NOME, sy)
    if casa is None:
        return
    mia(casa, LOGGIA_NOME)
    scrivi("%s a (%.0f, %.0f, %.1f), yaw %.1f" % (LOGGIA_NOME, o.x, o.y, o.z, yaw0))
    conti = {}
    scarti = []

    def controlla(nome, dove, dato):
        if isinstance(dato, (list, tuple)) and len(dato) >= 2:
            d = math.hypot(dove.x - float(dato[0]), dove.y - float(dato[1]))
            if d > 3.0:
                scarti.append("%s %.0f cm" % (nome, d))

    # 6. la porta della sala (apre verso la sala, da 0 a +90: verso +1), senza chiave
    pt = dati.get("porta", {})
    anta = pezzi.get(pt.get("anta", "SM_Loggia_Anta"))
    if anta is None:
        avviso("loggia: manca SM_Loggia_Anta: niente porta")
    else:
        dove = al_mondo(o, yaw0, pt.get("cardine_cm", [187, 11, 0]))
        controlla("porta", dove, pt.get("cardine_mondo", {}).get("mondo_cm"))
        num = re.search(r"da\s*([+-]?\d+(?:\.\d+)?)\s*a\s*([+-]?\d+(?:\.\d+)?)", str(pt.get("apre", "")))
        verso = 1 if not num or float(num.group(2)) > float(num.group(1)) else -1
        a = porta_vera(classe_porta, anta, dove, yaw0 + float(pt.get("yaw_chiusa", 0)), verso, None, LOGGIA_NOME + " porta", sy)
        if a:
            mia(a, LOGGIA_NOME + " porta")
            conti["porta"] = 1

    # 7. gli arredi (gli stendardi hanno la quota dell'asta nei dati: 430 sopra il pavimento)
    for ar in dati.get("arredi", []):
        nome = "%s %s" % (LOGGIA_NOME, ar["nome"])
        mp = pezzi.get(ar.get("pezzo"))
        if mp is None:
            avviso("%s: manca il modello %s" % (nome, ar.get("pezzo")))
            continue
        dove = al_mondo(o, yaw0, ar["posizione_cm"])
        controlla(ar["nome"], dove, ar.get("mondo_cm"))
        a = metti_mesh(mp, dove, yaw0 + float(ar.get("yaw", 0)), nome, sy)
        if a:
            mia(a, nome)
            k = ar["nome"].split("_")[0]
            conti[k] = conti.get(k, 0) + 1

    # 8. le luci di dentro (2 nella loggia, 1 nella sala)
    for k, l in enumerate(dati.get("luci_cm", [])):
        dove = al_mondo(o, yaw0, l["pos"])
        controlla("luce %d" % (k + 1), dove, l.get("mondo_cm"))
        lu = luce_calda(dove, "%s luce %d" % (LOGGIA_NOME, k + 1), LUCE_INTENSITA, 650.0)
        if lu:
            mia(lu, "%s luce %d" % (LOGGIA_NOME, k + 1))
            conti["luce"] = conti.get("luce", 0) + 1

    # 8b. (10/12, v0.2.9 voce 8) i tre punti della Loggia (AValdorsoPuntoLoggia, invisibili): E vicino al leggio apre il
    # Libro delle Arti, alla bacheca le regole delle Arti, al registro i marchi. Un metro sopra il pavimento, nei posti
    # «punti_E» della consegna. Serve il C++ nuovo: se non c'e' ancora, lo dice e va avanti.
    classe_punto = getattr(unreal, "ValdorsoPuntoLoggia", None)
    posti_enum = getattr(unreal, "ValdorsoPostoLoggia", None)
    punti_e = dati.get("punti_E", {})
    if classe_punto is None or posti_enum is None:
        avviso("loggia: manca il C++ del Libro delle Arti (compilare Valdorso, poi rilanciare «Mura: 21»): "
               "Libro, bacheca e registro per ora non si usano con E")
    else:
        for chiave, valore, nome_p in (("libro_delle_arti", "LIBRO", "Libro delle Arti"),
                                       ("bacheca_ordinazioni", "BACHECA", "bacheca delle ordinazioni"),
                                       ("registro_dei_marchi", "REGISTRO", "registro dei marchi")):
            pl = punti_e.get(chiave)
            if not pl:
                avviso("loggia: nei dati manca il punto %s" % chiave)
                continue
            dove = al_mondo(o, yaw0, (float(pl[0]), float(pl[1]), 100.0))
            controlla("punto E " + chiave, dove, punti_e.get("_mondo", {}).get(chiave))
            try:
                pe = attori.spawn_actor_from_class(classe_punto, dove, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw0))
                if pe:
                    pe.set_editor_property("posto", getattr(posti_enum, valore))
                    mia(pe, "%s %s" % (LOGGIA_NOME, nome_p))
                    conti["punto E"] = conti.get("punto E", 0) + 1
            except Exception as ex:  # noqa: BLE001
                avviso("loggia: %s non messo (%s)" % (nome_p, ex))

    # 9. i tre pali con la lanterna, appoggiati al prato vero, e la loro luce (sul braccio: 48 cm in avanti, 200 in alto)
    voci = dati.get("villaggio", {}).get("voci_nuove", [])
    luce_palo = (48.0, 0.0, 200.0)
    for v in voci:
        if v.get("tipo") != "mesh" or v.get("asset") != "SM_Lanterna_Palo":
            continue
        if palo is None:
            avviso("loggia: manca SM_Lanterna_Palo: niente %s" % v["nome"])
            continue
        px, py = float(v["pos"][0]) - LOGGIA_PIANTA, float(v["pos"][1]) - LOGGIA_PIANTA
        q = terreno(mondo, px, py, float(v["pos"][2]))
        dove = unreal.Vector(px, py, q if q is not None else float(v["pos"][2]))
        if q is not None and abs(q - float(v["pos"][2])) > 15.0:
            scrivi("  %s: il prato e' %+.0f cm rispetto ai dati: appoggiato al prato" % (v["nome"], q - float(v["pos"][2])))
        a = metti_mesh(palo, dove, float(v.get("gradi", 0.0)), v["nome"], sy)
        if a:
            mia(a, v["nome"])
            conti["palo"] = conti.get("palo", 0) + 1
            lp = al_mondo(dove, float(v.get("gradi", 0.0)), luce_palo)
            # la luce dei dati (voce «Luce <nome del palo>») deve stare li': se no lo si scrive
            ld = next((x for x in voci if x.get("tipo") == "luce" and x.get("nome") == "Luce " + v["nome"][0].lower() + v["nome"][1:]), None)
            if ld is not None:
                controlla("luce di " + v["nome"], lp, [float(ld["pos"][0]) - LOGGIA_PIANTA, float(ld["pos"][1]) - LOGGIA_PIANTA])
            nome_luce = ld["nome"] if ld is not None else "Luce " + v["nome"]
            lu = luce_calda(lp, nome_luce, float(ld.get("intensita", 6.0)) if ld else 6.0,
                            float(ld.get("raggio", 1100.0)) if ld else 1100.0)
            if lu:
                mia(lu, nome_luce)
                conti["luce"] = conti.get("luce", 0) + 1
    if scarti:
        avviso("loggia: posti che non tornano con quelli della chat 3D: %s" % ", ".join(scarti))
    else:
        scrivi("tutti i posti tornano con quelli della chat 3D (entro 3 cm)")

    # 10. le luci dei pali del villaggio spostati fuori dalla strada (i pali li rimette «Mura: 4» qui sotto)
    per_nome = tutti_per_nome()
    for nome_l, dove_prima, a_l, dz in LUCI_SPOSTATE:
        lu = per_nome.get(nome_l)
        if lu is None:
            avviso("loggia: non trovo «%s»: da spostare a mano in (%.0f, %.0f)" % (nome_l, a_l[0], a_l[1]))
            continue
        p = lu.get_actor_location()
        if math.hypot(p.x - a_l[0], p.y - a_l[1]) < 10.0:
            scrivi("%s: e' gia' al posto nuovo" % nome_l)
            continue
        k = next((i for i, d in enumerate(dove_prima) if math.hypot(p.x - d[0], p.y - d[1]) < 30.0), None)
        if k is None:
            avviso("loggia: «%s» e' in (%.0f, %.0f), non dove me l'aspettavo: non la tocco" % (nome_l, p.x, p.y))
            continue
        lu.modify()
        lu.set_actor_location(unreal.Vector(a_l[0], a_l[1], p.z + (dz if k == 0 else 0.0)), False, False)
        scrivi("%s: spostata con il suo palo, fuori dalla strada" % nome_l)
    scrivi("messi: " + ", ".join("%s %d" % (k, conti[k]) for k in sorted(conti)))

    # 11. strada, lanterne ed erba: come «Mura: 4» (legge Villaggio_3000.json, rifa' il materiale della valle e salva)
    scrivi("--- ora come «Mura: 4»: sagrato, sentiero, lanterne, erba ---")
    fai_strade()
    try:
        unreal.SystemLibrary.execute_console_command(mondo, "grass.FlushCache")
    except Exception:  # noqa: BLE001
        pass

    # 12. i pali del villaggio spostati sono pezzi del villaggio: la quota della base resta quella di prima. Si guarda
    # che il prato nel posto nuovo sia alla stessa quota di quello vecchio (se no il palo galleggia o affonda)
    for chi, da_xy, a_xy in PALI_SPOSTATI:
        q0 = terreno(mondo, da_xy[0], da_xy[1], o.z)
        q1 = terreno(mondo, a_xy[0], a_xy[1], o.z)
        if q0 is None or q1 is None:
            avviso("loggia: %s: non riesco a misurare il prato: guardalo nella foto" % chi)
        elif abs(q1 - q0) > 8.0:
            avviso("loggia: %s: il prato nel posto nuovo e' %+.0f cm rispetto a quello vecchio: il palo %s di %.0f cm"
                   % (chi, q1 - q0, "galleggia" if q1 < q0 else "affonda", abs(q1 - q0)))
        else:
            scrivi("  %s: prato alla stessa quota di prima (%+.0f cm)" % (chi, q1 - q0))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("LOGGIA FATTA e salvata. Da guardare e mandare a Claude tre foto: la Loggia dalla strada (archi e stendardi), "
           "dentro la sala (porta e piedistalli), e di sera (lanterne). Poi 'PNG: panche, letti e porte' (la porta nuova).")


def fai_legno():
    compiti = []
    for n in ("T_Trave", "T_Trave_N"):
        f = "%s/%s.png" % (LEGNO_CARTELLA, n)
        if not os.path.exists(f):
            avviso("legno: manca %s: niente" % f)
            return
        if not libreria.does_asset_exist("%s/%s" % (LEGNO_DEST, n)):
            avviso("legno: in %s non c'e' %s: non so dove sta la texture delle travi. Non ho toccato niente." % (LEGNO_DEST, n))
            return
        compiti.append(compito(f, LEGNO_DEST))
    strumenti.import_asset_tasks(compiti)
    tn = unreal.load_asset("%s/T_Trave_N" % LEGNO_DEST)
    if isinstance(tn, unreal.Texture2D):
        try:
            tn.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tn.set_editor_property("srgb", False)
            libreria.save_loaded_asset(tn)
        except Exception as ex:  # noqa: BLE001
            avviso("legno: T_Trave_N non segnata come rilievo (%s)" % ex)
    mi = unreal.load_asset("%s/MI_Villaggio_Trave" % MATERIALI)
    if mi is None:
        avviso("legno: manca MI_Villaggio_Trave")
    else:
        try:
            usata = unreal.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mi, "Colore")
            scrivi("MI_Villaggio_Trave usa: %s" % (usata.get_path_name() if usata is not None else "niente"))
            if usata is not None and not usata.get_path_name().startswith(LEGNO_DEST + "/T_Trave"):
                avviso("legno: MI_Villaggio_Trave usa un'altra texture (non la nostra T_Trave): il legno nuovo non si vedra'")
        except Exception as ex:  # noqa: BLE001
            avviso("legno: non leggo la texture di MI_Villaggio_Trave (%s)" % ex)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO: T_Trave e T_Trave_N reimportate. Da guardare: il bancone e i pilastri dell'osteria, una porta, le travi "
           "di una casa del villaggio. Due foto a Claude.")


# ------------------------------------------------------------------------------------------------ il recinto dei duelli
# (17/12, v0.2.9 voce 3; posto scelto da Claude sulla mappa, Fra: «al passo, da Livia») "Mura: 22. il recinto dei duelli".
# Il passo e' una valle stretta: il fondo piano e' largo 12-14 m. Il recinto (9 x 6 m, la staccionata dell'osteria) sta nel
# mezzo del campo della Guardia, fra il fuoco, la bacheca e la casermetta: a 12 m o meno dai tre posti di Livia
# (mattina, mezzogiorno, fuoco), girato come la valle; sotto, il prato cambia di circa 66 cm (Altezze_3000.png). Il lato
# lungo verso la casermetta ha un'apertura di 3 m nel mezzo; dall'altra parte resta il passaggio verso la porta del passo.
# Nel mezzo un segnaposto con il tag ValdorsoCampoDuelli: il C++ (ValdorsoDuelli.h) lo usa come campo del duello.
RECINTO_PIANTA = (261500.0, 249500.0)   # il mezzo, nelle coordinate della pianta (dall'angolo del paesaggio)
RECINTO_YAW = 40.0                      # il lato lungo va lungo la valle
RECINTO_LUNGO = 900.0
RECINTO_LARGO = 600.0
RECINTO_TAG = "ValdorsoRecintoDuelli"
RECINTO_CAMPO_TAG = "ValdorsoCampoDuelli"
RECINTO_CARTELLA = "Valle/Guardia/Recinto dei duelli"
# (17/12, sera) Fra: «non va bene, mettilo li'» (il prato largo fuori dal campo): la mappa delle altezze e' vecchia e il
# piano del passo e' piu' largo di quanto dice. "Mura: 22b" mette il recinto nel punto guardato (in mezzo allo schermo):
# il lato lungo di traverso allo sguardo, l'apertura verso chi guarda. Il posto si scrive in Saved/Claude/recinto_posto.json
# e "Mura: 22" lo riusa.
RECINTO_POSTO = "recinto_posto.json"


def fai_recinto(qui=False):
    global CARTELLA
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    angolo = angolo_paesaggio()
    if angolo is None:
        avviso("recinto: nel livello aperto non c'e' il paesaggio. Apri L_Valle.")
        return
    sy = numero_specchio() or 1.0
    # i pezzi della staccionata (gia' importati per l'osteria; se no si importano dalla cartella delle locande)
    nomi = ["SM_Staccionata_Dritta_300", "SM_Staccionata_Angolo"]
    pezzi = {}
    mancano = []
    for n in nomi:
        m = unreal.load_asset("%s/%s" % (PEZZI, n)) if libreria.does_asset_exist("%s/%s" % (PEZZI, n)) else None
        if isinstance(m, unreal.StaticMesh):
            pezzi[n] = m
        else:
            mancano.append(n)
    if mancano:
        vecchia = CARTELLA
        CARTELLA = LOCANDE
        try:
            pezzi.update(importa(mancano, materiali()))
        finally:
            CARTELLA = vecchia
    if any(n not in pezzi for n in nomi):
        avviso("recinto: mancano i pezzi della staccionata: niente")
        return

    # via quello messo da un lancio di prima
    tolte = 0
    for a in attori.get_all_level_actors():
        if a and a.actor_has_tag(RECINTO_TAG):
            attori.destroy_actor(a)
            tolte += 1
    if tolte:
        scrivi("tolte %d cose del recinto messe prima" % tolte)

    def mia(a, nome, campo=False):
        a.set_actor_label(nome)
        a.set_folder_path(RECINTO_CARTELLA)
        a.set_editor_property("tags", [unreal.Name(RECINTO_TAG)] + ([unreal.Name(RECINTO_CAMPO_TAG)] if campo else []))
        return a

    # il posto: quello guardato adesso, o quello scritto da un lancio di prima, o quello scelto sulla mappa
    # (la pianta parte dall'angolo del paesaggio, come in crea_villaggio.py)
    yaw_recinto = RECINTO_YAW
    cx = angolo.x + RECINTO_PIANTA[0]
    cy = angolo.y + RECINTO_PIANTA[1]
    f_posto = file_claude(RECINTO_POSTO)
    # (17/12, sera) un posto fissato da Claude nel file ("fisso": true) vale anche per "Mura: 22": la telecamera dell'editor
    # a volte non si aggiorna (due lanci di fila hanno dato lo stesso punto). "Mura: 22b" guarda sempre la telecamera.
    if qui and MODO == "recinto" and os.path.exists(f_posto):
        try:
            with open(f_posto, "r", encoding="utf-8") as g:
                if json.load(g).get("fisso"):
                    qui = False
        except Exception as ex:  # noqa: BLE001
            avviso("recinto: non leggo %s (%s)" % (RECINTO_POSTO, ex))
    if qui:
        punto, cam = punto_guardato(mondo)
        if punto is None:
            avviso("recinto: %s" % cam)
            return
        _, _, rot = camera_editor()
        cx, cy = punto.x, punto.y
        yaw_recinto = ((rot.yaw - 90.0) if rot is not None else RECINTO_YAW) % 360.0
        with open(f_posto, "w", encoding="utf-8") as g:
            json.dump({"x": cx, "y": cy, "yaw": yaw_recinto}, g)
        scrivi("recinto: il posto guardato (%.0f, %.0f), yaw %.1f (scritto in %s)" % (cx, cy, yaw_recinto, RECINTO_POSTO))
    elif os.path.exists(f_posto):
        with open(f_posto, "r", encoding="utf-8") as g:
            dp = json.load(g)
        cx, cy, yaw_recinto = float(dp["x"]), float(dp["y"]), float(dp["yaw"])
        scrivi("recinto: il posto scritto prima (%.0f, %.0f), yaw %.1f" % (cx, cy, yaw_recinto))
    r = math.radians(yaw_recinto)
    u = (math.cos(r), math.sin(r))
    v = (-math.sin(r), math.cos(r))
    lungo, largo = RECINTO_LUNGO / 2.0, RECINTO_LARGO / 2.0

    def punto(a, b):
        return (cx + u[0] * a + v[0] * b, cy + u[1] * a + v[1] * b)

    def quota(x, y):
        return terreno(mondo, x, y, 200000.0)

    zc = quota(cx, cy)
    if zc is None:
        avviso("recinto: non trovo il prato nel mezzo (%.0f, %.0f): niente" % (cx, cy))
        return
    # i lati, nel sistema del recinto (a lungo la valle, b di traverso); il lato verso la casermetta (b < 0) ha
    # l'apertura nel mezzo
    tratti = []
    for b in (-largo, largo):
        for k in range(3):
            if b < 0 and k == 1:
                continue
            a0 = -lungo + 300.0 * k
            tratti.append(((a0, b), (a0 + 300.0, b)))
    for a in (-lungo, lungo):
        for k in range(2):
            b0 = -largo + 300.0 * k
            tratti.append(((a, b0), (a, b0 + 300.0)))
    quote = []
    messi = 0
    for i, (p0, p1) in enumerate(tratti):
        x0, y0 = punto(*p0)
        x1, y1 = punto(*p1)
        z0, z1 = quota(x0, y0), quota(x1, y1)
        if z0 is None or z1 is None:
            avviso("recinto: tratto %d senza prato sotto" % (i + 1))
            continue
        quote += [z0, z1]
        yaw = math.degrees(math.atan2(y1 - y0, x1 - x0))
        # il tratto segue il prato: si inclina fra i suoi due capi
        pendenza = math.degrees(math.atan2(z1 - z0, math.hypot(x1 - x0, y1 - y0)))
        nome = "Recinto dei duelli tratto %d" % (i + 1)
        a = metti_mesh(pezzi["SM_Staccionata_Dritta_300"], unreal.Vector(x0, y0, z0), yaw, nome, sy)
        if a:
            a.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=pendenza, yaw=yaw), False)
            mia(a, nome)
            messi += 1
    # i pali: i quattro angoli e i due dell'apertura
    pali = [(-lungo, -largo), (lungo, -largo), (lungo, largo), (-lungo, largo), (-lungo + 300.0, -largo), (-lungo + 600.0, -largo)]
    for i, (a0, b0) in enumerate(pali):
        x, y = punto(a0, b0)
        z = quota(x, y)
        if z is None:
            continue
        nome = "Recinto dei duelli palo %d" % (i + 1)
        a = metti_mesh(pezzi["SM_Staccionata_Angolo"], unreal.Vector(x, y, z), yaw_recinto, nome, sy)
        if a:
            mia(a, nome)
    # il segnaposto nel mezzo (sempre caricato: il server lo cerca anche quando nessuno e' li')
    segno = attori.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(cx, cy, zc + 50.0),
                                         unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_recinto))
    if segno:
        mia(segno, "Recinto dei duelli - il campo", campo=True)
        try:
            segno.set_editor_property("is_spatially_loaded", False)
        except Exception as ex:  # noqa: BLE001
            avviso("recinto: il segnaposto resta caricato a zone (%s)" % ex)
    else:
        avviso("recinto: non riesco a mettere il segnaposto del campo (il duello restera' intorno a Livia)")
    # che cosa c'e' dentro o sul bordo (botti, casse, alberi): solo il resoconto
    dentro = []
    for a in attori.get_all_level_actors():
        if not a or a.actor_has_tag(RECINTO_TAG) or "Landscape" in a.get_class().get_name():
            continue
        p = a.get_actor_location()
        dx, dy = p.x - cx, p.y - cy
        la, lb = dx * u[0] + dy * u[1], dx * v[0] + dy * v[1]
        if abs(la) <= lungo + 50.0 and abs(lb) <= largo + 50.0 and abs(p.z - zc) < 800.0:
            dentro.append(a.get_actor_label())
    if dentro:
        avviso("recinto: dentro o sul bordo ci sono: %s (da guardare)" % ", ".join(sorted(set(dentro))[:20]))
    if quote:
        scrivi("recinto: %d tratti su %d, il mezzo a (%.0f, %.0f, %.0f), yaw %.0f; il prato sotto va da %.0f a %.0f (%.0f cm)"
               % (messi, len(tratti), cx, cy, zc, yaw_recinto, min(quote), max(quote), max(quote) - min(quote)))
        if max(quote) - min(quote) > 80.0:
            avviso("recinto: sotto il prato cambia di %.0f cm: meglio un posto piu' piano" % (max(quote) - min(quote)))
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("FATTO. In Play, al passo: /sfida <nome> vicino al recinto; 15 secondi per entrare; chi ne esce ha perso.")


# --- (18/12, v0.2.10 voce 1) «Mura: 23. la posta di Gemma» ---------------------------------------------------------
# Gli oggetti della posta della chat 3D (V:/Texture/valdorso/posta, consegna del 18/12): la cassetta con il lucchetto
# ai piedi del bancone (davanti, di fianco al banco di Gemma: si vedono la fessura e il lucchetto), lo scrittoio con
# calamaio, candela e ceralacca sul bancone dall'altra parte, e una lettera sigillata sul bancone. La posta vera (il C++,
# ValdorsoPosta.h) e' nel dialogo di Gemma: questi sono gli oggetti che la fanno vedere.
# Il posto viene da Saved/Claude/osteria_posto.json (scritto da «Mura: 15/15b»: dove sta Gemma e dove guarda); le
# altezze si misurano con una linea dall'alto (il piano del bancone, il pavimento davanti). Si puo' rilanciare: toglie
# quello che ha messo prima (etichetta ValdorsoPostaGemma). Se l'osteria si sposta, rilanciare dopo «Mura: 15b».
POSTA_CARTELLA = "V:/Texture/valdorso/posta"
POSTA_DEST = "/Game/Valle/Posta"
POSTA_PEZZI = ("SM_Posta_Cassetta", "SM_Posta_Scrittoio", "SM_Posta_Lettera", "SM_Posta_Bollo")
POSTA_TAG = "ValdorsoPostaGemma"
POSTA_LIVELLO = "Valle/Osteria di posta/Posta"
# nel sistema di Gemma: avanti = verso la sala, fianco = alla sua sinistra (cm)
POSTA_CASSETTA_FIANCO = 110.0      # la cassetta: di fianco al banco (che sta 75 cm davanti a Gemma, in mezzo)
POSTA_SCRITTOIO = (55.0, -75.0)    # lo scrittoio sul bancone: (avanti, fianco), dall'altra parte
POSTA_LETTERA = (60.0, 40.0)       # la lettera sul bancone
POSTA_LUCE_CANDELA = (-14.0, 19.0, 19.0)   # nel sistema dello scrittoio (dalla chat 3D)


def posta_importa():
    """I quattro modelli in /Game/Valle/Posta. Legno e ferro prendono i materiali del villaggio; carta, corda, cera,
    ceralacca e la fiamma della candela tengono il colore del modello (deciso cosi': niente avviso per loro)."""
    global CARTELLA, PEZZI
    if not os.path.isdir(POSTA_CARTELLA + "/glb"):
        avviso("posta: manca la cartella %s/glb: niente" % POSTA_CARTELLA)
        return {}
    mat = materiali()
    vecchia_cartella, vecchi_pezzi = CARTELLA, PEZZI
    CARTELLA, PEZZI = POSTA_CARTELLA, POSTA_DEST
    prima = len(righe)
    try:
        pezzi = importa(list(POSTA_PEZZI), mat)
    finally:
        CARTELLA, PEZZI = vecchia_cartella, vecchi_pezzi
    voluti = ("lo slot carta", "lo slot corda", "lo slot cera", "lo slot ceralacca")
    righe[prima:] = [r for r in righe[prima:] if not (r.startswith("ATTENZIONE") and any(v in r for v in voluti))]
    return pezzi


def fai_posta():
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    f_posto = file_claude(OSTERIA_POSTO)
    if not os.path.exists(f_posto):
        avviso("posta: manca %s (prima l'osteria, «Mura: 15b»): non ho messo niente" % OSTERIA_POSTO)
        return
    with open(f_posto, "r", encoding="utf-8") as g:
        dp = json.load(g)
    if "oste" not in dp:
        avviso("posta: in %s non c'e' il posto di Gemma: rilancia «Mura: 15b»" % OSTERIA_POSTO)
        return
    pezzi = posta_importa()
    if any(n not in pezzi for n in POSTA_PEZZI[:3]):
        avviso("posta: mancano dei modelli (%s): non ho messo niente" % ", ".join(n for n in POSTA_PEZZI[:3] if n not in pezzi))
        return

    # via quello di prima
    tolti = 0
    for a in list(attori.get_all_level_actors()):
        try:
            if a and a.actor_has_tag(unreal.Name(POSTA_TAG)):
                attori.destroy_actor(a)
                tolti += 1
        except Exception:  # noqa: BLE001
            pass
    if tolti:
        scrivi("posta: tolte %d cose messe prima" % tolti)

    def mia(a, nome):
        a.set_actor_label(nome)
        a.set_folder_path(POSTA_LIVELLO)
        a.set_editor_property("tags", [unreal.Name(POSTA_TAG)])
        return a

    gx, gy, gz = float(dp["oste"]["x"]), float(dp["oste"]["y"]), float(dp["oste"]["z"])
    gyaw = float(dp["oste"]["yaw"])
    av = (math.cos(math.radians(gyaw)), math.sin(math.radians(gyaw)))        # verso la sala
    fi = (-av[1], av[0])                                                       # il fianco

    def punto(avanti, fianco):
        return gx + av[0] * avanti + fi[0] * fianco, gy + av[1] * avanti + fi[1] * fianco

    # le linee non devono fermarsi su Gemma o sulle scatole invisibili del banco
    ignora = []
    for a in attori.get_all_level_actors():
        try:
            c = a.get_class().get_name()
            if c.startswith("ValdorsoPNG") or c.startswith("ValdorsoBanco") or c.startswith("BP_Colono"):
                ignora.append(a)
        except Exception:  # noqa: BLE001
            pass

    def quota(x, y, alto=220.0, basso=-60.0):
        t = linea_colono(mondo, unreal.Vector(x, y, gz + alto), unreal.Vector(x, y, gz + basso), ignora)
        return (t[4].z, chi_e(t)) if t is not None else (None, "")

    # 1. il bancone: il piano (dove c'e' il banco, 60 cm davanti a Gemma) e il bordo verso la sala
    zb, su_cosa = quota(*punto(60.0, 0.0))
    if zb is None or not (gz + 60.0 <= zb <= gz + 140.0):
        avviso("posta: non trovo il piano del bancone 60 cm davanti a Gemma (trovato: %s %s): uso 100 cm" %
               ("%.0f" % (zb - gz) if zb is not None else "niente", su_cosa))
        zb = gz + 100.0
    else:
        scrivi("posta: il piano del bancone e' a %.0f cm dal pavimento (%s)" % (zb - gz, su_cosa))
    bordo = None
    d = 70.0
    while d <= 250.0:
        z, _ = quota(*punto(d, POSTA_CASSETTA_FIANCO))
        if z is not None and z < gz + 20.0:
            bordo = d
            break
        d += 5.0
    if bordo is None:
        avviso("posta: non trovo il pavimento davanti al bancone: la cassetta va a 150 cm da Gemma")
        bordo = 130.0
    conti = {}

    # 2. la cassetta: per terra, davanti al bancone, con la fessura e il lucchetto verso la sala
    cx, cy = punto(bordo + 22.0, POSTA_CASSETTA_FIANCO)
    zc, _ = quota(cx, cy, 120.0, -60.0)
    zc = zc if zc is not None else gz
    a = attori.spawn_actor_from_object(pezzi["SM_Posta_Cassetta"], unreal.Vector(cx, cy, zc), unreal.Rotator(roll=0.0, pitch=0.0, yaw=gyaw))
    if a:
        mia(a, "Posta: la cassetta di Gemma")
        conti["cassetta"] = 1
        scrivi("posta: la cassetta a (%.0f, %.0f, %.0f), %.0f cm davanti a Gemma (il bancone finisce a %.0f)" % (cx, cy, zc, bordo + 22.0, bordo))

    # 3. lo scrittoio sul bancone, il lato di chi scrive (+X) verso la sala; e la luce della candela
    sx, sy_ = punto(*POSTA_SCRITTOIO)
    zs, _ = quota(sx, sy_)
    if zs is None or not (gz + 60.0 <= zs <= gz + 140.0):
        avviso("posta: sotto lo scrittoio non trovo il bancone (forse e' oltre la fine): lo metto all'altezza del bancone, "
               "da guardare (POSTA_SCRITTOIO)")
        zs = zb
    a = attori.spawn_actor_from_object(pezzi["SM_Posta_Scrittoio"], unreal.Vector(sx, sy_, zs), unreal.Rotator(roll=0.0, pitch=0.0, yaw=gyaw))
    if a:
        mia(a, "Posta: lo scrittoio")
        conti["scrittoio"] = 1
        try:
            l = luce_calda(al_mondo(unreal.Vector(sx, sy_, zs), gyaw, POSTA_LUCE_CANDELA), "Posta: la candela dello scrittoio", 1.2, 250.0)
            if l:
                mia(l, "Posta: la candela dello scrittoio")
                conti["luce"] = 1
        except Exception as ex:  # noqa: BLE001
            avviso("posta: luce della candela non messa (%s)" % ex)

    # 4. una lettera sigillata sul bancone, un po' storta
    lx, ly = punto(*POSTA_LETTERA)
    zl, _ = quota(lx, ly)
    if zl is None or not (gz + 60.0 <= zl <= gz + 140.0):
        avviso("posta: sotto la lettera non trovo il bancone: la metto all'altezza del bancone (POSTA_LETTERA)")
        zl = zb
    a = attori.spawn_actor_from_object(pezzi["SM_Posta_Lettera"], unreal.Vector(lx, ly, zl + 0.1), unreal.Rotator(roll=0.0, pitch=0.0, yaw=gyaw + 17.0))
    if a:
        mia(a, "Posta: una lettera sigillata")
        conti["lettera"] = 1

    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("posta: fatto (%s). Da guardare: la cassetta davanti al bancone, lo scrittoio e la lettera sul bancone. "
           "Per spostarli si cambiano i numeri POSTA_* in crea_mura.py e si rilancia." %
           ", ".join("%s %d" % kv for kv in sorted(conti.items())))


# --- (19/12, voce dopo la posta) «Mura: 24. le rocce della valle» ---------------------------------------------------
# Fra (19/12, da un video con pareti di roccia scansionate): «usa bene le rocce, infatti sembra realistico». Le rocce
# scansionate (Fab: pacchetti di pareti e massi presi da foto, con Nanite) vanno sui FIANCHI ripidi della valle e al passo:
# pochi pezzi grandi, girati e ingranditi a caso, affondati nel prato, mai sopra le case, le mura o le strade costruite.
# Come si usa:
#   1. su Fab si scaricano 4-6 rocce/pareti (Add to project): finiscono in /Game/Fab o /Game/Megascans; oppure si mettono
#      in /Game/Valle/Rocce. Lo script prende tutti gli StaticMesh di ROCCE_CARTELLE (in /Game/Fab e /Game/Megascans solo
#      quelli col nome da roccia: rock, cliff, boulder, stone, roccia...).
#   2. «Mura: 24b» mette le rocce intorno al punto guardato (raggio ROCCE_RAGGIO_QUI): per provare in piccolo.
#   3. «Mura: 24» le mette su tutta la valle (prima toglie quelle di un lancio di prima). «Mura: 24c» le toglie tutte.
# Con World Partition le linee trovano il prato solo dove e' caricato: prima di «Mura: 24» caricare tutta la valle
# (nella finestra World Partition: seleziona tutto, Load). Il resoconto dice quanti punti non avevano prato sotto.
# Tutti i numeri qui sotto si ritoccano e si rilancia: con lo stesso ROCCE_SEME esce sempre lo stesso disegno.
ROCCE_CARTELLE = ("/Game/Valle/Rocce",)    # tutto quello che c'e' qui dentro (rocce nostre)
# (28/12) le rocce scelte fra quelle gia' nel progetto (guardate da Claude in V:/Valdorso/Content): pareti grandi e massi.
# Le PolyHaven no (sono coste, e ogni LOD e' un modello a parte). Si tolgono o aggiungono righe e si rilancia.
ROCCE_PARETI = ("/Game/Frostscape/Meshes/SM_Cliff_01", "/Game/Frostscape/Meshes/SM_Cliff_02",
                "/Game/Frostscape/Meshes/SM_Cliff_03", "/Game/Frostscape/Meshes/SM_Cliff_04",
                "/Game/Fab/Megascans/3D/Huge_Nordic_Coastal_Cliff_venrdcgga/Medium/venrdcgga_tier_2/StaticMeshes/venrdcgga_tier_2",
                "/Game/Fab/Megascans/3D/Massive_Nordic_Coastal_Cliff_vdssailfa/Medium/vdssailfa_tier_2/StaticMeshes/vdssailfa_tier_2",
                "/Game/Fab/Megascans/3D/Nordic_Forest_Cliff_Large_xibsff1/Raw/xibsff1_tier_0/StaticMeshes/xibsff1_tier_0")
ROCCE_MASSI = ("/Game/Frostscape/Meshes/SM_Rock_A", "/Game/Frostscape/Meshes/SM_Rock_B", "/Game/Frostscape/Meshes/SM_Rock_C",
               "/Game/Frostscape/Meshes/SM_Rock_D", "/Game/Frostscape/Meshes/SM_Rock_E", "/Game/Frostscape/Meshes/SM_Rock_F",
               "/Game/Megascans/3D_Assets/GraniteRockAssembly/SM_GraniteRockAssembly",
               "/Game/Megascans/3D_Assets/IcelandicBoulder/SM_IcelandicBoulder",
               "/Game/Megascans/3D_Assets/MossyRock/SM_MossyRock",
               "/Game/Megascans/3D_Assets/MossyRocksA/SM_MossyRocksA",
               "/Game/Megascans/3D_Assets/MossyRocksB/SM_MossyRocksB",
               "/Game/Megascans/3D_Assets/IcelandicMossyRocks/SM_IcelandicMossyRocks")
# (28/12) Frostscape ha la neve comandata da una Material Parameter Collection: qui la neve va a zero (le valli di
# Valdorso sono verdi). Lo script mette a 0 i numeri con "snow" nel nome e scrive nel resoconto i valori di prima.
ROCCE_NEVE_MPC = "/Game/Frostscape/WorldSettings/MPC_Season"
ROCCE_TAG = "ValdorsoRocce"
ROCCE_LIVELLO = "Valle/Rocce"
ROCCE_SEME = 1912
ROCCE_PASSO = 900.0            # cm tra i punti provati (tutta la valle; 28/12: le pareti vanno fitte)
ROCCE_PASSO_QUI = 600.0
ROCCE_RAGGIO_QUI = 6000.0      # cm intorno al punto guardato (24b)
ROCCE_PENDENZA_MIN = 28.0      # gradi: sotto, niente rocce (il prato in piano resta prato)
ROCCE_PENDENZA_PARETE = 30.0   # gradi: sopra, le pareti (28/12: prima 42, sul fianco provato non ne metteva)
ROCCE_PROBABILITA = 0.9        # su un punto ripido, quante volte ci va davvero una parete
ROCCE_DISTANZA = 700.0         # cm minimi tra due pareti (piu' piccolo della parete: si sovrappongono)
ROCCE_LONTANO_CASE = 2000.0    # cm minimi da qualunque cosa costruita (case, mura, recinti, PNG...)
ROCCE_MISURA_PARETE = (1500.0, 3000.0)   # cm del lato piu' lungo di una parete
ROCCE_MISURA_PENDIO = (120.0, 450.0)     # i massi ai piedi delle pareti (sono modelli da 1-3 m)
ROCCE_AFFONDA = 0.45           # quanto dell'altezza di una parete va sotto il prato
ROCCE_SEGUE_PENDIO = 0.9       # 0 = dritta, 1 = coricata come il pendio
ROCCE_MASSI_PROBABILITA = 0.6  # quante pareti hanno un gruppetto di massi sotto
ROCCE_MASSI_GRUPPO = (2, 5)
ROCCE_DISTANZA_MASSI = 250.0
ROCCE_MASSIME = 2500
ROCCE_NON_CASE = ("albero", "alberi", "tree", "pino", "abete", "faggio", "larice", "quercia", "cespugl", "bush", "erba", "grass", "fiori")


def rocce_modelli():
    """(pareti, massi): [(modello, lato piu' lungo in cm, altezza in cm)]. Le rocce di /Game/Valle/Rocce valgono per
    tutte e due (le piu' grandi di 6 m anche come pareti)."""
    def misura(m):
        ex = m.get_bounds().box_extent
        return (m, 2.0 * max(ex.x, ex.y, ex.z), 2.0 * ex.z)

    pareti, massi = [], []
    for lista, dove in ((ROCCE_PARETI, pareti), (ROCCE_MASSI, massi)):
        for percorso in lista:
            m = unreal.load_asset(percorso) if libreria.does_asset_exist(percorso) else None
            if isinstance(m, unreal.StaticMesh):
                dove.append(misura(m))
            else:
                avviso("rocce: non trovo %s (saltata)" % percorso)
    for cartella in ROCCE_CARTELLE:
        if not libreria.does_directory_exist(cartella):
            continue
        for percorso in libreria.list_assets(cartella, recursive=True, include_folder=False):
            m = unreal.load_asset(percorso)
            if isinstance(m, unreal.StaticMesh):
                x = misura(m)
                massi.append(x)
                if x[1] >= 600.0:
                    pareti.append(x)
    return pareti, massi


def rocce_senza_neve():
    """La neve di Frostscape a zero (vedi ROCCE_NEVE_MPC)."""
    if not libreria.does_asset_exist(ROCCE_NEVE_MPC):
        return
    mpc = unreal.load_asset(ROCCE_NEVE_MPC)
    try:
        numeri = list(mpc.get_editor_property("scalar_parameters"))
    except Exception as ex:  # noqa: BLE001
        avviso("rocce: non leggo la neve di Frostscape (%s)" % ex)
        return
    cambiati = []
    for p in numeri:
        nome = str(p.get_editor_property("parameter_name"))
        valore = p.get_editor_property("default_value")
        scrivi("rocce: Frostscape %s = %s" % (nome, valore))
        if "snow" in nome.lower() and valore != 0.0:
            p.set_editor_property("default_value", 0.0)
            cambiati.append("%s (era %s)" % (nome, valore))
    if cambiati:
        mpc.set_editor_property("scalar_parameters", numeri)
        libreria.save_loaded_asset(mpc)
        scrivi("rocce: neve di Frostscape a zero: %s" % ", ".join(cambiati))


def fai_rocce(qui=False, via=False):
    import random
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    tolte = 0
    if not qui:
        for a in list(attori.get_all_level_actors()):
            try:
                if a and a.actor_has_tag(unreal.Name(ROCCE_TAG)):
                    attori.destroy_actor(a)
                    tolte += 1
            except Exception:  # noqa: BLE001
                pass
        scrivi("rocce: tolte %d rocce messe prima" % tolte)
    if via:
        unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
        return
    rocce_senza_neve()
    grandi, modelli = rocce_modelli()
    if not modelli and not grandi:
        avviso("rocce: non trovo nessuna delle rocce scelte (ROCCE_PARETI, ROCCE_MASSI) ne' niente in %s: niente" % ROCCE_CARTELLE[0])
        return
    modelli = modelli or grandi
    grandi = grandi or modelli
    for chi, lista in (("pareti", grandi), ("massi", modelli)):
        scrivi("rocce: %s %d: %s" % (chi, len(lista), ", ".join("%s (%.0f m)" % (m.get_name(), l / 100.0) for m, l, _ in lista)))

    # (28/12) il paesaggio a celle: l'attore Landscape da solo ha un ingombro che non e' quello del prato (le linee
    # partivano troppo in basso: «senza prato 312»). Si uniscono gli ingombri di tutti i pezzi di prato caricati.
    lo = hi = None
    for a in attori.get_all_level_actors():
        try:
            if a is None or not a.get_class().get_name().startswith("Landscape"):
                continue
            c, e = a.get_actor_bounds(False)
            if e.x <= 1.0 and e.y <= 1.0:
                continue
            p0, p1 = (c.x - e.x, c.y - e.y, c.z - e.z), (c.x + e.x, c.y + e.y, c.z + e.z)
            lo = p0 if lo is None else tuple(min(u, v) for u, v in zip(lo, p0))
            hi = p1 if hi is None else tuple(max(u, v) for u, v in zip(hi, p1))
        except Exception:  # noqa: BLE001
            pass
    if lo is None:
        avviso("rocce: nel livello aperto non c'e' il paesaggio (o non e' caricato). Apri L_Valle.")
        return
    centro = unreal.Vector((lo[0] + hi[0]) / 2.0, (lo[1] + hi[1]) / 2.0, (lo[2] + hi[2]) / 2.0)
    mezzo = unreal.Vector((hi[0] - lo[0]) / 2.0, (hi[1] - lo[1]) / 2.0, (hi[2] - lo[2]) / 2.0)
    alto, basso = hi[2] + 5000.0, lo[2] - 5000.0
    scrivi("rocce: il prato caricato va da (%.0f, %.0f, %.0f) a (%.0f, %.0f, %.0f)" % (lo + hi))
    if qui:
        # (28/12, Fra: «24b ma nulla»: la telecamera letta dallo script era vecchia, «2 gradi») prima la cosa
        # selezionata (per esempio un pezzo di prato nell'Outliner): le rocce vanno intorno al suo centro.
        punto = None
        try:
            scelti = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_selected_level_actors()
        except Exception:  # noqa: BLE001
            scelti = []
        if scelti:
            c, e = scelti[0].get_actor_bounds(False)
            punto = unreal.Vector(c.x, c.y, c.z)
            scrivi("rocce: intorno alla cosa selezionata (%s)" % scelti[0].get_actor_label())
        else:
            punto, cam = punto_guardato(mondo)
            if punto is None:
                avviso("rocce: %s. Oppure seleziona un pezzo di prato (clic sul prato) e rilancia." % cam)
                return
        x0, x1 = punto.x - ROCCE_RAGGIO_QUI, punto.x + ROCCE_RAGGIO_QUI
        y0, y1 = punto.y - ROCCE_RAGGIO_QUI, punto.y + ROCCE_RAGGIO_QUI
        passo = ROCCE_PASSO_QUI
        scrivi("rocce: intorno al punto guardato (%.0f, %.0f), raggio %.0f m" % (punto.x, punto.y, ROCCE_RAGGIO_QUI / 100.0))
    else:
        x0, x1 = centro.x - mezzo.x, centro.x + mezzo.x
        y0, y1 = centro.y - mezzo.y, centro.y + mezzo.y
        passo = ROCCE_PASSO

    # le cose costruite (e le rocce gia' messe), in una griglia da 10 m per cercarle in fretta
    cella = 1000.0
    occupato = {}
    rocce_gia = []
    for a in attori.get_all_level_actors():
        try:
            if a is None or a.get_class().get_name().startswith(("Landscape", "WorldPartition", "InstancedFoliage", "Sky", "Directional", "ExponentialHeight", "PostProcess", "Brush", "Volumetric", "WorldSettings", "Lightmass")):
                continue
            # gli alberi e i cespugli non sono "case": tra gli alberi le rocce ci stanno
            if any(k in a.get_actor_label().lower() for k in ROCCE_NON_CASE):
                continue
            p = a.get_actor_location()
            if a.actor_has_tag(unreal.Name(ROCCE_TAG)):
                rocce_gia.append((p.x, p.y))
                continue
            occupato.setdefault((int(p.x // cella), int(p.y // cella)), []).append((p.x, p.y))
        except Exception:  # noqa: BLE001
            pass

    def vicino_a_case(x, y):
        r = int(ROCCE_LONTANO_CASE // cella) + 1
        cx, cy = int(x // cella), int(y // cella)
        for i in range(cx - r, cx + r + 1):
            for j in range(cy - r, cy + r + 1):
                for (px, py) in occupato.get((i, j), ()):
                    if (px - x) ** 2 + (py - y) ** 2 < ROCCE_LONTANO_CASE ** 2:
                        return True
        return False

    caso = random.Random(ROCCE_SEME + (int(x0) if qui else 0))
    messe = list(rocce_gia)
    conti = {"senza prato": 0, "in piano": 0, "vicino alle case": 0, "su altro": 0, "pareti": 0, "massi": 0}

    def prato(px, py):
        """(punto, normale) del prato sotto (px, py), o (None, motivo)."""
        t = linea_colono(mondo, unreal.Vector(px, py, alto), unreal.Vector(px, py, basso), [])
        if t is None:
            return None, "senza prato"
        if "Landscape" not in chi_e(t):
            return None, "su altro"
        return (t[4], t[6]), ""

    def metti(m, lato, h, voluto, px, py, z, n, segue, affonda, nome):
        sc = voluto / lato
        su = unreal.Vector(n.x * segue, n.y * segue, 1.0 - segue + n.z * segue)
        g = math.radians(caso.uniform(0.0, 360.0))
        rot = unreal.MathLibrary.make_rot_from_zx(su, unreal.Vector(math.cos(g), math.sin(g), 0.0))
        a = attori.spawn_actor_from_object(m, unreal.Vector(px, py, z - h * sc * affonda), rot)
        if a is None:
            return False
        k = caso.uniform(0.85, 1.15)
        a.set_actor_scale3d(unreal.Vector(sc * k, sc / k, sc * caso.uniform(0.8, 1.1)))
        a.set_actor_label("%s %d" % (nome, len(messe) + 1))
        a.set_folder_path(ROCCE_LIVELLO)
        a.set_editor_property("tags", [unreal.Name(ROCCE_TAG)])
        messe.append((px, py))
        return True

    # (28/12, Fra: «messe a casaccio, non fa l'effetto valle dei giochi belli») Prima le PARETI: pezzi grandi, FITTI e
    # sovrapposti, coricati come il pendio e affondati, cosi' il fianco ripido diventa una parete di roccia continua.
    # Poi i MASSI solo ai piedi delle pareti, in gruppetti verso valle (i sassi caduti), non sparsi sul pendio.
    pareti = []
    y = y0
    while y <= y1 and len(messe) < ROCCE_MASSIME:
        x = x0
        while x <= x1 and len(messe) < ROCCE_MASSIME:
            px = x + caso.uniform(-0.4, 0.4) * passo
            py = y + caso.uniform(-0.4, 0.4) * passo
            x += passo
            if qui and (px - punto.x) ** 2 + (py - punto.y) ** 2 > ROCCE_RAGGIO_QUI ** 2:
                continue
            colpo, perche = prato(px, py)
            if colpo is None:
                conti[perche] += 1
                continue
            p, n = colpo
            pendenza = math.degrees(math.acos(max(-1.0, min(1.0, n.z))))
            if pendenza < ROCCE_PENDENZA_PARETE:
                conti["in piano"] += 1
                continue
            if caso.random() > ROCCE_PROBABILITA:
                continue
            if any((px - qx) ** 2 + (py - qy) ** 2 < ROCCE_DISTANZA ** 2 for qx, qy in messe):
                continue
            if vicino_a_case(px, py):
                conti["vicino alle case"] += 1
                continue
            m, lato, h = caso.choice(grandi)
            voluto = caso.uniform(*ROCCE_MISURA_PARETE)
            if metti(m, lato, h, voluto, px, py, p.z, n, ROCCE_SEGUE_PENDIO, ROCCE_AFFONDA, "Parete"):
                pareti.append((px, py, n, voluto))
                conti["pareti"] += 1
        y += passo

    # i massi ai piedi delle pareti: verso valle (la parte piana della normale del prato guarda in giu')
    for (px, py, n, voluto) in pareti:
        if caso.random() > ROCCE_MASSI_PROBABILITA or len(messe) >= ROCCE_MASSIME:
            continue
        lungo = math.hypot(n.x, n.y) or 1.0
        gx, gy = n.x / lungo, n.y / lungo
        for _ in range(caso.randint(*ROCCE_MASSI_GRUPPO)):
            d = voluto * caso.uniform(0.45, 0.9)
            lat = voluto * caso.uniform(-0.4, 0.4)
            qx, qy = px + gx * d - gy * lat, py + gy * d + gx * lat
            colpo, perche = prato(qx, qy)
            if colpo is None or vicino_a_case(qx, qy):
                continue
            if any((qx - ax) ** 2 + (qy - ay) ** 2 < ROCCE_DISTANZA_MASSI ** 2 for ax, ay in messe[len(rocce_gia):][-40:]):
                continue
            q, nq = colpo
            m, lato, h = caso.choice(modelli)
            if metti(m, lato, h, caso.uniform(*ROCCE_MISURA_PENDIO), qx, qy, q.z, nq, 0.8, 0.3, "Masso"):
                conti["massi"] += 1
    conti["messe"] = conti["pareti"] + conti["massi"]
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    scrivi("rocce: fatto. %s" % ", ".join("%s %d" % kv for kv in conti.items()))
    if conti["senza prato"] > 0 and not qui:
        avviso("rocce: %d punti senza prato sotto: se il livello e' a celle (World Partition), carica tutta la valle e "
               "rilancia" % conti["senza prato"])
    if conti["messe"] >= ROCCE_MASSIME:
        avviso("rocce: arrivato al massimo (%d): una parte della valle e' rimasta senza (alza ROCCE_MASSIME o ROCCE_PASSO)"
               % ROCCE_MASSIME)


def fai_materiale_valle():
    """(28/12) «Mura: 25»: rifa' il materiale della valle (usati/crea_materiale_valle.py, con la roccia automatica sui
    fianchi ripidi) e ricalcola l'erba."""
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    valle = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()),
                         "Python", "usati", "crea_materiale_valle.py")
    with open(valle, "r", encoding="utf-8") as g:
        exec(compile(g.read(), valle, "exec"), {"__name__": "__main__"})
    unreal.SystemLibrary.execute_console_command(mondo, "grass.FlushCache")
    scrivi("materiale della valle rifatto ed erba ricalcolata. Se il prato diventa a scacchi (materiale rotto): in "
           "crea_materiale_valle.py ROCCIA_AUTO = False e rilanciare")

FASI_SPENTE = {}


def fasi_case_vere():
    """(29/12 notte) Le fasi in cui ogni casa c'e' davvero, dai pezzi di costruisci_case.py ("ValdorsoCasaVera <casa>"),
    contando le case che le mura hanno fatto finire alla fase 2: casa -> (da, fino), fino 0 = per sempre. Le case senza
    pezzi non ci sono."""
    fasi = {}
    for a in attori.get_all_level_actors():
        try:
            tags = [str(t) for t in a.get_editor_property("tags")]
        except Exception:  # noqa: BLE001
            continue
        case = [t[len("ValdorsoCasaVera "):] for t in tags if t.startswith("ValdorsoCasaVera ")]
        if not case:
            continue
        if SPENTA in tags or MAI in tags or "ValdorsoCasaVecchiaSpenta" in tags:
            FASI_SPENTE[case[0]] = FASI_SPENTE.get(case[0], 0) + 1
            continue
        for t in tags:
            if t.startswith("ValdorsoFase "):
                try:
                    da, fino = [int(v) for v in t[len("ValdorsoFase "):].split("-")]
                except ValueError:
                    continue
                fasi.setdefault(case[0], []).append((da, fino))
                break
        else:
            fasi.setdefault(case[0], []).append((1, 0))
    return {c: (min(x[0] for x in f), 0 if any(x[1] == 0 for x in f) else max(x[1] for x in f)) for c, f in fasi.items()}


def porta_della_casa_vera(porta, vera):
    """Vero se la porta si vede in almeno una fase in cui la casa c'e' (vera: (da, fino) da fasi_case_vere)."""
    da, fino = 1, 0
    for t in porta.get_editor_property("tags"):
        t = str(t)
        if t.startswith("ValdorsoFase "):
            try:
                da, fino = [int(v) for v in t[len("ValdorsoFase "):].split("-")]
            except ValueError:
                pass
            break
    vda, vfino = vera
    fine_porta = fino if fino else 99
    fine_casa = vfino if vfino else 99
    return max(da, vda) <= min(fine_porta, fine_casa)


def fai_case():
    """(29/12, v0.2.11 voce 1) «Mura: 26»: le case dei coloni (ValdorsoCase.h). Ogni porta "Casa_<...> porta" del
    villaggio (non la Casa_Milizia) diventa la porta di una casa che si compra o si affitta: Casa = il nome della casa,
    i prezzi dalla grandezza (pianta del villaggio: 10 Lucio al metro quadro, arrotondati a 50; l'affitto di una
    settimana e' un ventesimo), chiusa a chiave, e PuntoDentro 2,5 m dentro la casa (da dentro si esce sempre).
    Si puo' rilanciare: rimette tutto uguale."""
    import json as _json
    pianta = {}
    try:
        with open("V:/Texture/valdorso/villaggio/Pianta_3000.json", "r", encoding="utf-8") as g:
            for x in _json.load(g):
                if x.get("nome") and x.get("punti"):
                    pianta[x["nome"]] = x["punti"]
        with open("V:/Texture/valdorso/villaggio/Villaggio_3000.json", "r", encoding="utf-8") as g:
            porte_json = {c["nome"]: c["pos"] for c in _json.load(g)["cose"] if c.get("tipo") == "porta" and c.get("nome")}
    except Exception as e:  # noqa: BLE001
        avviso("non riesco a leggere la pianta o il villaggio: %s" % e)
        return
    classe = getattr(unreal, "ValdorsoPorta", None)
    if classe is None:
        avviso("manca ValdorsoPorta: compila il C++ e riapri Unreal")
        return
    fatte, senza_pianta, prezzi, orfane = 0, [], [], []
    vere = fasi_case_vere()
    for a in attori.get_all_level_actors():
        if not a or not isinstance(a, classe):
            continue
        etichetta = a.get_actor_label()
        if not etichetta.startswith("Casa_") or not etichetta.endswith(" porta") or etichetta.startswith("Casa_Milizia"):
            continue
        casa = etichetta[:-len(" porta")].replace(" (fase 3)", "").replace(" (fase 2)", "").strip()
        punti = pianta.get(casa)
        if not punti:
            senza_pianta.append(etichetta)
            continue
        # (29/12 notte, Fra) la porta di una fase in cui la casa non c'e' piu' (le mura l'hanno tolta) non si vende
        if casa in vere and not porta_della_casa_vera(a, vere[casa]):
            try:
                a.set_editor_property("casa", "")
            except Exception:  # noqa: BLE001
                pass
            orfane.append(etichetta)
            continue
        n = len(punti)
        area = abs(sum(punti[i][0] * punti[(i + 1) % n][1] - punti[(i + 1) % n][0] * punti[i][1] for i in range(n))) / 2.0 / 1e4
        prezzo = int(max(400, min(1500, round(area * 10.0 / 50.0) * 50)))
        affitto = int(max(10, round(prezzo / 20.0)))
        try:
            a.set_editor_property("casa", casa)
            a.set_editor_property("prezzo_casa", prezzo)
            a.set_editor_property("affitto_casa", affitto)
            a.set_editor_property("chiusa_a_chiave", True)
        except Exception as e:  # noqa: BLE001
            avviso("%s: il C++ non ha ancora Casa/PrezzoCasa (compila e riapri Unreal): %s" % (etichetta, e))
            return
        # dentro: dalla porta verso il centro della casa (la pianta ha gli assi del mondo, spostati dall'angolo)
        cx = sum(p[0] for p in punti) / n
        cy = sum(p[1] for p in punti) / n
        pj = porte_json.get(etichetta)
        loc = a.get_actor_location()
        if pj:
            dx, dy = cx - pj[0], cy - pj[1]
            lungo = (dx * dx + dy * dy) ** 0.5
            if lungo > 1.0:
                a.set_editor_property("punto_dentro", unreal.Vector(loc.x + dx / lungo * 250.0, loc.y + dy / lungo * 250.0, loc.z + 90.0))
        else:
            avviso("%s: non la trovo nel villaggio: niente PuntoDentro (da dentro servirebbe la chiave)" % etichetta)
        fatte += 1
        prezzi.append(prezzo)
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("case dei coloni: %d porte (prezzi da %s a %s Lucio)" % (fatte, min(prezzi) if prezzi else "-", max(prezzi) if prezzi else "-"))
    if senza_pianta:
        avviso("senza pianta (non vendute): %s" % ", ".join(senza_pianta))
    if orfane:
        scrivi("porte di una fase senza la loro casa (non si vendono): %s" % ", ".join(orfane))

CASE_CARTELLA = "V:/Texture/valdorso/case"
CASE_DEST = "/Game/Valle/Case"
CASE_DENTRO_TAG = "ValdorsoCasaDentro"
CASE_DENTRO_LIVELLO = "Valle/CaseDentro"


def fai_dentro():
    """(29/12, v0.2.11 voce 2) «Mura: 27»: dentro le case dei coloni (dopo «Mura: 26»). In ogni casa un pavimento di
    assi (SM_Casa_Pavimento, 10 x 10 m stirato alla pianta, 20 cm dentro i muri, alla quota della soglia) e i posti dei
    mobili (AValdorsoPostoArredo, ValdorsoArredi.h): letto e baule dalla parte opposta alla porta, contro il muro di
    fondo; il camino sul muro di fondo dall'altra parte; tavolo e panca nel mezzo; lo scaffale sul muro di fianco; la
    dispensa nell'angolo davanti. Prendono la fase della porta (le case dell'anello compaiono con la fase 2). Si puo'
    rilanciare: toglie quello che aveva messo e lo rimette."""
    global CARTELLA, PEZZI
    import json as _json
    mondo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    classe_porta = getattr(unreal, "ValdorsoPorta", None)
    classe_posto = getattr(unreal, "ValdorsoPostoArredo", None)
    classe_pavimento = getattr(unreal, "ValdorsoPavimentoCasa", None)
    if classe_porta is None or classe_posto is None or classe_pavimento is None:
        avviso("manca ValdorsoPostoArredo: compila il C++ e riapri Unreal")
        return
    try:
        with open("V:/Texture/valdorso/villaggio/Pianta_3000.json", "r", encoding="utf-8") as g:
            pianta = {x["nome"]: x["punti"] for x in _json.load(g) if x.get("nome") and x.get("punti")}
        with open("V:/Texture/valdorso/villaggio/Villaggio_3000.json", "r", encoding="utf-8") as g:
            porte_json = {c["nome"]: c["pos"] for c in _json.load(g)["cose"] if c.get("tipo") == "porta" and c.get("nome")}
    except Exception as e:  # noqa: BLE001
        avviso("non riesco a leggere la pianta o il villaggio: %s" % e)
        return
    # il pavimento
    materiali_interni()
    mat = materiali()
    vecchia_cartella, vecchi_pezzi = CARTELLA, PEZZI
    CARTELLA, PEZZI = CASE_CARTELLA, CASE_DEST
    try:
        pezzi = importa(["SM_Casa_Pavimento"], mat)
    finally:
        CARTELLA, PEZZI = vecchia_cartella, vecchi_pezzi
    pavimento = pezzi.get("SM_Casa_Pavimento")
    if pavimento is None:
        avviso("manca SM_Casa_Pavimento: niente pavimenti (i posti si mettono lo stesso)")
    # via quello di prima
    tolti = 0
    for a in list(attori.get_all_level_actors()):
        try:
            if a and a.actor_has_tag(unreal.Name(CASE_DENTRO_TAG)):
                attori.destroy_actor(a)
                tolti += 1
        except Exception:  # noqa: BLE001
            pass
    if tolti:
        scrivi("dentro le case: tolte %d cose messe prima" % tolti)
    # una porta per casa: quella senza "(fase N)" se c'e'; le fasi di tutte le sue porte (29/12 sera, Fra: con una porta
    # per la fase 2 e una per la fase 3, il dentro deve esserci in tutte e due)
    porte = {}
    fasi_casa = {}
    vere = fasi_case_vere()
    orfane = []
    for a in attori.get_all_level_actors():
        if not a or not isinstance(a, classe_porta):
            continue
        try:
            casa = str(a.get_editor_property("casa"))
        except Exception:  # noqa: BLE001
            avviso("le porte non hanno Casa: compila il C++, riapri Unreal e lancia prima «Mura: 26»")
            return
        if not casa:
            continue
        if casa in vere and not porta_della_casa_vera(a, vere[casa]):
            a.set_editor_property("casa", "")
            orfane.append(a.get_actor_label())
            continue
        principale = "(fase" not in a.get_actor_label()
        if casa not in porte or principale:
            porte[casa] = a
        for t in a.get_editor_property("tags"):
            t = str(t)
            if t.startswith("ValdorsoFase "):
                try:
                    da, fino = [int(v) for v in t[len("ValdorsoFase "):].split("-")]
                    fasi_casa.setdefault(casa, []).append((da, fino))
                except ValueError:
                    pass
    if not porte:
        avviso("nessuna porta con la Casa: lancia prima «Mura: 26»")
        return

    def mia(a, nome, casa, fasi):
        a.set_actor_label(nome)
        a.set_folder_path("%s/%s" % (CASE_DENTRO_LIVELLO, casa))
        a.set_editor_property("tags", [unreal.Name(CASE_DENTRO_TAG)] + [unreal.Name(t) for t in fasi])
        return a

    case_fatte, posti_messi, terra_sopra, saltate = 0, 0, [], []
    for casa, porta in sorted(porte.items()):
        punti = pianta.get(casa)
        etichetta = porta.get_actor_label()
        pj = porte_json.get(etichetta)
        if not punti or not pj or len(punti) < 3:
            saltate.append(casa)
            continue
        dw = porta.get_actor_location()
        # dal villaggio.json al mondo: stessi assi, spostati (la porta e' lo stesso punto nei due)
        ox, oy = dw.x - pj[0], dw.y - pj[1]
        n = len(punti)
        cx = sum(p[0] for p in punti) / n
        cy = sum(p[1] for p in punti) / n
        # il muro della porta: il lato della pianta piu' vicino alla porta
        migliore = None
        for i in range(n):
            ax, ay = punti[i]
            bx, by = punti[(i + 1) % n]
            lx, ly = bx - ax, by - ay
            l2 = lx * lx + ly * ly
            if l2 < 1.0:
                continue
            t = max(0.0, min(1.0, ((pj[0] - ax) * lx + (pj[1] - ay) * ly) / l2))
            d = math.hypot(ax + lx * t - pj[0], ay + ly * t - pj[1])
            if migliore is None or d < migliore[0]:
                migliore = (d, ax, ay, bx, by)
        _, ax, ay, bx, by = migliore
        largo = math.hypot(bx - ax, by - ay)
        ex, ey = (bx - ax) / largo, (by - ay) / largo
        nx, ny = -ey, ex
        if (cx - ax) * nx + (cy - ay) * ny < 0:
            nx, ny = -nx, -ny
        fondo = max((p[0] - ax) * nx + (p[1] - ay) * ny for p in punti)
        mx, my = (ax + bx) / 2.0, (ay + by) / 2.0
        porta_u = (pj[0] - mx) * ex + (pj[1] - my) * ey
        W, D = largo - 40.0, fondo - 40.0          # 20 cm dentro i muri
        z = dw.z
        # la fase del dentro: dalla prima fase di una sua porta all'ultima (0 = per sempre)
        # (29/12 notte, Fra) le fasi della casa vera (i suoi muri), se no quelle delle sue porte
        if casa in vere:
            fasi = ["ValdorsoFase %d-%d" % vere[casa]]
            da_dove = "muri"
        else:
            # (29/12 notte) senza muri trovati: la fase della porta principale sola (come la prima volta, che andava)
            fasi = [str(t) for t in porta.get_editor_property("tags") if str(t).startswith("ValdorsoFase ")]
            da_dove = "porta"
        scrivi("  %s: %s (da %s; porte %s)" % (casa, fasi[0] if fasi else "sempre", da_dove,
                                              ", ".join("%d-%d" % x for x in fasi_casa.get(casa, [])) or "-"))

        def al(u, v):
            # u lungo il muro della porta (dal suo mezzo), v verso il fondo (dal muro della porta, 20 cm dentro)
            return unreal.Vector(ox + mx + ex * u + nx * (v + 20.0), oy + my + ey * u + ny * (v + 20.0), z)

        def yaw_di(fu, fv):
            return math.degrees(math.atan2(ey * fu + ny * fv, ex * fu + nx * fv))

        yaw_muro = math.degrees(math.atan2(ey, ex))
        if pavimento is not None:
            # (29/12 sera) un AValdorsoPavimentoCasa: in gioco toglie l'erba del prato sotto le assi
            p = attori.spawn_actor_from_class(classe_pavimento, al(0.0, D / 2.0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_muro))
            if p:
                p.get_component_by_class(unreal.StaticMeshComponent).set_static_mesh(pavimento)
                p.set_editor_property("casa", casa)
                p.set_actor_scale3d(unreal.Vector(W / 1000.0, D / 1000.0, 1.0))
                mia(p, "%s pavimento" % casa, casa, fasi)
        # i posti: letto e baule dalla parte opposta alla porta
        lato = -1.0 if porta_u > 0 else 1.0
        posti = [
            ("Letto", lato * (W / 2 - 70.0), D - 115.0, (0.0, -1.0), (110.0, 210.0, 110.0)),
            ("Baule", lato * (W / 2 - 70.0), D - 270.0, (0.0, -1.0), (100.0, 60.0, 70.0)),
            ("Camino", -lato * (W / 2 - 130.0), D - 35.0, (0.0, -1.0), (170.0, 70.0, 200.0)),
            ("Tavolo", -lato * W * 0.10, D * 0.46, (0.0, -1.0), (170.0, 90.0, 80.0)),
            ("Panca", -lato * W * 0.10, D * 0.46 - 95.0, (0.0, 1.0), (150.0, 45.0, 50.0)),
            ("Scaffale", -lato * (W / 2 - 30.0), D * 0.28, (lato, 0.0), (130.0, 45.0, 200.0)),
            ("Dispensa", lato * (W / 2 - 50.0), 60.0, (0.0, 1.0), (90.0, 70.0, 110.0)),
        ]
        for ruolo, u, v, (fu, fv), spazio in posti:
            if abs(u) > W / 2 or v < 0 or v > D:
                continue
            a = attori.spawn_actor_from_class(classe_posto, al(u, v), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw_di(fu, fv)))
            if not a:
                continue
            a.set_editor_property("casa", casa)
            a.set_editor_property("ruolo", unreal.Name(ruolo))
            a.set_editor_property("spazio", unreal.Vector(*spazio))
            mia(a, "%s posto %s" % (casa, ruolo), casa, fasi)
            posti_messi += 1
        # il prato dentro casa non deve stare sopra il pavimento
        piu_alto = None
        for u, v in ((0.0, D / 2), (-W / 2 + 50, 50.0), (W / 2 - 50, 50.0), (-W / 2 + 50, D - 50), (W / 2 - 50, D - 50)):
            q = al(u, v)
            t = terreno(mondo, q.x, q.y, z)
            if t is not None and (piu_alto is None or t > piu_alto):
                piu_alto = t
        if piu_alto is not None and piu_alto > z + 3.0:
            terra_sopra.append("%s (+%.0f cm)" % (casa, piu_alto - z))
        case_fatte += 1
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    scrivi("dentro le case: %d case, %d posti dei mobili" % (case_fatte, posti_messi))
    if terra_sopra:
        avviso("in queste case il prato sale sopra il pavimento (si vede dentro): %s" % ", ".join(terra_sopra))
    if saltate:
        avviso("senza pianta o senza porta nel villaggio (saltate): %s" % ", ".join(saltate))
    if orfane:
        scrivi("porte di una fase senza la loro casa (tolte dalla vendita): %s" % ", ".join(orfane))
    if FASI_SPENTE:
        scrivi("pezzi di case spenti (non contati): %s" % ", ".join("%s %d" % kv for kv in sorted(FASI_SPENTE.items())))

ARREDI_TIPI = ("Letto", "Baule", "Camino", "Tavolo", "Panca", "Scaffale", "Dispensa")
ARREDI_VERSIONI = ("Povero", "Buono", "Ricco")


def fai_arredi():
    """(30/12, v0.2.11 voce 3) «Mura: 28»: importa i 21 mobili della chat 3D (V:/Texture/valdorso/case/arredi/glb) in
    /Game/Valle/Case/Arredi, con i materiali del villaggio (legno, ferro, pietra; stoffa, paglia e ceramica tengono il
    loro colore). Il C++ li carica da li' (ValdorsoArredi::Modello): dopo questo lancio i mobili scelti si vedono."""
    global CARTELLA, PEZZI
    materiali_interni()
    mat = materiali()
    nomi = ["SM_Arredo_%s_%s" % (t, v) for t in ARREDI_TIPI for v in ARREDI_VERSIONI]
    vecchia_cartella, vecchi_pezzi = CARTELLA, PEZZI
    CARTELLA, PEZZI = "V:/Texture/valdorso/case/arredi", "/Game/Valle/Case/Arredi"
    prima = len(righe)
    try:
        pezzi = importa(nomi, mat)
    finally:
        CARTELLA, PEZZI = vecchia_cartella, vecchi_pezzi
    voluti = ("stoffa", "paglia", "ceramica")
    righe[prima:] = [r for r in righe[prima:] if not (r.startswith("ATTENZIONE") and "resta con il suo colore" in r and any(v in r for v in voluti))]
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    mancano = [n for n in nomi if n not in pezzi]
    scrivi("mobili delle case: %d su %d importati" % (len(pezzi), len(nomi)))
    if mancano:
        avviso("mobili mancanti: %s" % ", ".join(mancano))


try:
    if MODO == "assi":
        fai_assi()
    elif MODO == "mura":
        fai_mura()
    elif MODO == "tempio":
        fai_tempio()
    elif MODO == "indietro":
        fai_indietro()
    elif MODO == "strade":
        fai_strade()
    elif MODO == "caserma":
        fai_caserma()
    elif MODO == "alloggi":
        fai_alloggi()
    elif MODO == "gradini":
        fai_gradini()
    elif MODO == "scale":
        fai_scale()
    elif MODO == "ponti":
        fai_ponti()
    elif MODO == "locanda":
        fai_locanda()
    elif MODO == "passo":
        fai_passo()
    elif MODO == "ronda":
        fai_ronda()
    elif MODO == "texture":
        fai_texture(True)
    elif MODO == "texture_via":
        fai_texture(False)
    elif MODO == "osteria":
        fai_osteria(True)
    elif MODO == "osteria_rifai":
        fai_osteria(False)
    elif MODO == "legno":
        fai_legno()
    elif MODO == "armature":
        fai_armature()
    elif MODO == "armaiolo":
        fai_armaiolo()
    elif MODO == "ansaldo":
        fai_ansaldo()
    elif MODO == "loggia_posto":
        fai_loggia_posto()
    elif MODO == "loggia":
        fai_loggia()
    elif MODO == "recinto":
        # (17/12, sera) anche "Mura: 22" ora mette il recinto dove si guarda (il menu nuovo 22b arriva riaprendo Unreal)
        fai_recinto(qui=True)
    elif MODO == "recinto_qui":
        fai_recinto(qui=True)
    elif MODO == "posta":
        fai_posta()
    elif MODO == "rocce":
        fai_rocce()
    elif MODO == "rocce_qui":
        fai_rocce(qui=True)
    elif MODO == "rocce_via":
        fai_rocce(via=True)
    elif MODO == "materiale_valle":
        fai_materiale_valle()
    elif MODO == "case":
        fai_case()
    elif MODO == "dentro":
        fai_dentro()
    elif MODO == "arredi":
        fai_arredi()
    else:
        avviso("modo sconosciuto: %s" % MODO)
except Exception as e:  # noqa: BLE001
    avviso("errore: %s" % e)
    raise
finally:
    cartella = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Claude")
    os.makedirs(cartella, exist_ok=True)
    # (16/11 sera) un resoconto per ogni voce: prima il tempio copriva quello delle mura
    with open(os.path.join(cartella, "mura_rapporto_%s.txt" % MODO), "w", encoding="utf-8") as f:
        f.write("\n".join(righe) + "\n")
