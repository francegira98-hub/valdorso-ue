# Valdorso - Il materiale della valle (v0.1.3). Scritto da Claude il 06/10/2026.
# Si lancia nell'editor, con il livello della valle aperto: Strumenti -> Esegui script Python -> questo file.
# Si può rilanciare: rimpiazza quello che c'è.
#
# Cosa fa:
#   1. importa da V:/Texture/valdorso/terreno le texture fatte da Tools/Generatori/terreno.py (erba, roccia, terra,
#      ghiaia, neve: colore e normal map; più le macchie di variazione) e da V:/Texture/valdorso/valle le maschere
#      della valle (T_ValleMaschere_3000.png: R roccia, G neve, B terra, A ghiaia), in Content/Valle/Terreno;
#   2. crea il materiale M_Valle: erba dappertutto, poi terra, ghiaia, roccia e neve dove dicono le maschere;
#      le texture si ripetono in metri veri (l'erba ogni 4 m, la roccia ogni 8 m...), con macchie grandi per non
#      vedere la ripetizione da lontano;
#   3. lo mette sul Landscape del livello aperto.
# Non usa i livelli di pittura del paesaggio: le maschere vengono dal generatore della valle. Quando servirà dipingere
# a mano (sentieri nuovi, campi), si aggiungeranno i livelli sopra a questo.

import os

import unreal

CARTELLA_TEXTURE = "V:/Texture/valdorso/terreno"
MASCHERE = "V:/Texture/valdorso/valle/T_ValleMaschere_3000.png"
MASCHERE2 = "V:/Texture/valdorso/valle/T_ValleMaschere2_3000.png"      # (07/10) R = bagnato
# (05/11) Dove l'erba vera NON va (strade, piazza, sotto le case): fatta da Tools/Generatori/villaggio.py. Se manca, niente.
SENZA_ERBA = "V:/Texture/valdorso/villaggio/T_SenzaErba.png"
# (07/10) Le funzioni di Unreal che proiettano una texture da tre lati (triplanare): sulle pareti dritte la roccia
# non si stira più in righe verticali.
FUNZIONE_TRIPLANARE = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture.WorldAlignedTexture"
DESTINAZIONE = "/Game/Valle/Terreno"
LATO_VALLE_CM = 300000.0       # 3 km (decisa da Fra il 06/10)

# Superficie, quanti centimetri prima che la texture si ripeta, quanto rilievo (forza della normal map).
SUPERFICI = [
    ("Erba", 400.0, 1.0),
    ("Terra", 300.0, 1.0),
    ("Ghiaia", 250.0, 1.0),
    ("Roccia", 800.0, 1.0),
    ("Neve", 600.0, 1.0),
]

strumenti = unreal.AssetToolsHelpers.get_asset_tools()
libreria = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary


def importa(file, colore=True, normale=False, maschera=False):
    compito = unreal.AssetImportTask()
    compito.set_editor_property("filename", file)
    compito.set_editor_property("destination_path", DESTINAZIONE)
    compito.set_editor_property("automated", True)
    compito.set_editor_property("replace_existing", True)
    compito.set_editor_property("save", True)
    strumenti.import_asset_tasks([compito])
    nome = file.replace("\\", "/").split("/")[-1].rsplit(".", 1)[0]
    tex = unreal.load_asset(DESTINAZIONE + "/" + nome + "." + nome)
    if tex is None:
        unreal.log_warning("[Valdorso] Valle: non riesco a importare " + file)
        return None
    if normale:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("flip_green_channel", False)
    elif maschera:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
        # (06/10) Con le mipmap: senza, da lontano la maschera "sfarfalla" e disegna strisce sul terreno.
        tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        tex.set_editor_property("address_x", unreal.TextureAddress.TA_CLAMP)
        tex.set_editor_property("address_y", unreal.TextureAddress.TA_CLAMP)
        # (07/11 sera) sempre tutta in memoria: l'erba vera si calcola dal materiale, e se in quel momento la maschera
        # non è ancora arrivata a piena risoluzione l'erba torna dove non deve (successo in piazza dopo un "rifai solo")
        try:
            tex.set_editor_property("never_stream", True)
        except Exception:  # noqa: BLE001
            pass
    else:
        tex.set_editor_property("srgb", colore)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    libreria.save_loaded_asset(tex)
    unreal.log("[Valdorso] Valle: importata " + nome)
    return tex


def nodo(materiale, classe, x, y):
    return mel.create_material_expression(materiale, classe, x, y)


def collega(da, uscita, a, ingresso):
    mel.connect_material_expressions(da, uscita, a, ingresso)


def uv_mondo(materiale, posizione_xy, scala_cm, x, y):
    """UV = posizione del mondo (X, Y) / scala_cm."""
    divide = nodo(materiale, unreal.MaterialExpressionDivide, x, y)
    divide.set_editor_property("const_b", scala_cm)
    collega(posizione_xy, "", divide, "A")
    return divide


def campiona(materiale, texture, uv, x, y, tipo):
    t = nodo(materiale, unreal.MaterialExpressionTextureSample, x, y)
    t.set_editor_property("texture", texture)
    t.set_editor_property("sampler_type", tipo)
    # (08/10) campionatore condiviso: le texture del paesaggio sono ormai tante e i campionatori propri hanno un limite (16)
    try:
        # le maschere della valle coprono tutto da 0 a 1: "clamp", altrimenti ai bordi del mondo il lato opposto sbava
        if tipo == unreal.MaterialSamplerType.SAMPLERTYPE_MASKS:
            t.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_CLAMP_WORLD_GROUP_SETTINGS)
        else:
            t.set_editor_property("sampler_source", unreal.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
    except Exception:
        pass
    collega(uv, "", t, "UVs")
    return t


def lerp(materiale, a, a_uscita, b, b_uscita, alfa, alfa_uscita, x, y):
    l = nodo(materiale, unreal.MaterialExpressionLinearInterpolate, x, y)
    collega(a, a_uscita, l, "A")
    collega(b, b_uscita, l, "B")
    collega(alfa, alfa_uscita, l, "Alpha")
    return l


# (08/10) Forza degli strati della roccia: 1 = normale (0 = senza strati: usato per la prova R3-b, che ha mostrato che
# le "increspature" sui pendii grigi non venivano dagli strati ma dal rilievo della roccia, vedi ROCCIA_PIATTA).
FORZA_STRATI = 1.0
# (08/10) R3-b: il rilievo (normale) della roccia è proiettato dall'alto e sui pendii ripidi si stira in piccole onde
# regolari, come sabbia mossa dal vento. Lo si appiattisce: 0 = rilievo pieno, 1 = piatto. Il colore resta triplanare.
ROCCIA_PIATTA = 0.75
# (08/10) R3-d: con "Solo illuminazione" le chiazze sparivano: venivano dal COLORE. La texture della roccia ha macchie
# larghe che, ripetute ogni 8 m su un pendio grande, fanno un disegno regolare. Si avvicina il colore alla sua media
# (misurata: 0,165 / 0,145 / 0,117 lineare): 0 = texture com'è, 1 = colore piatto. La varietà grande resta (macchie a 50 m).
ROCCIA_ATTENUATA = 0.6
ROCCIA_MEDIA = (0.165, 0.145, 0.117)
# (08/10) R4: quanto scurire il prato dipinto sotto l'erba vera (1 = com'era; meno di 1 = più scuro), per R, G, B.
ERBA_TINTA = (0.55, 0.62, 0.42)
# (08/10) R5, varietà della montagna (preparato da Claude mentre Fra era via; 0 = spento):
# - TINTA_ROCCIA: la roccia va da calda (beige) a fredda (grigio-azzurra) a macchie larghe 120 m, come nelle
#   montagne vere dove cambiano i tipi di pietra; 1 = piena, 0 = roccia tutta uguale com'era.
# - MUSCHIO: sulla roccia meno ripida (sotto i ~55 gradi) chiazze verde scuro di muschio ed erba rasa, a macchie di 30 m.
TINTA_ROCCIA = 1.0
ROCCIA_CALDA = (1.22, 1.02, 0.78)      # (08/10 sera) più decise: la prima prova quasi non si vedeva
ROCCIA_FREDDA = (0.70, 0.80, 0.94)
MUSCHIO = 0.65
MUSCHIO_PENDENZA = 0.40   # normale.z: sopra (pendii sotto i ~66 gradi) può esserci muschio; prima 0,55 (quasi mai)
# (08/10 sera) macchie medie (20 m) più scure e più chiare sulla roccia: rompono le facce grandi e lisce
MACCHIE_MEDIE = (0.68, 1.10)
# (08/10 sera) quanto la roccia e la ghiaia bagnate si scuriscono (1 = niente): sotto l'acqua bassa della pozza
# la ghiaia chiara faceva l'acqua color menta
BAGNATO_SCURO = 0.35
MUSCHIO_COLORE = (0.045, 0.06, 0.025)


def roccia_vera(materiale, texture, x, y):
    """(07/10) La roccia: proiettata da tre lati (WorldAlignedTexture, 8 m), più scura e con gli strati.
    - scura: x 0,62 (la texture da sola sembrava gesso);
    - strati: bande orizzontali morbide ogni 3,5 m di quota, appena più chiare e più scure (dall'08/10 x 0,92 .. 1,08,
      con un secondo seno a 9,7 m che le rende meno regolari);
    - macchie: la stessa roccia a 31 m, mescolata un poco, per non vedere la ripetizione sulle pareti grandi."""
    funzione = unreal.load_asset(FUNZIONE_TRIPLANARE)
    if funzione is None:
        unreal.log_warning("[Valdorso] Valle: non trovo WorldAlignedTexture, la roccia resta proiettata dall'alto.")
        uv = uv_mondo(materiale, xy_globale[0], 800.0, x - 300, y)
        return campiona(materiale, texture, uv, x, y, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    def triplanare(misura, dx, dy):
        oggetto = nodo(materiale, unreal.MaterialExpressionTextureObject, x - 500 + dx, y + dy)
        oggetto.set_editor_property("texture", texture)
        grandezza = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 500 + dx, y + 120 + dy)
        grandezza.set_editor_property("constant", unreal.LinearColor(misura, misura, misura, 1.0))
        chiamata = nodo(materiale, unreal.MaterialExpressionMaterialFunctionCall, x - 250 + dx, y + dy)
        chiamata.set_editor_property("material_function", funzione)
        collega(oggetto, "", chiamata, "TextureObject")
        collega(grandezza, "", chiamata, "TextureSize")
        return chiamata

    vicina = triplanare(800.0, 0, 0)
    lontana = triplanare(3100.0, 0, 300)
    mescola = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 450)
    mescola.set_editor_property("r", 0.35)
    insieme = lerp(materiale, vicina, "XYZ Texture", lontana, "XYZ Texture", mescola, "", x, y + 150)
    media = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 100, y + 520)
    media.set_editor_property("constant", unreal.LinearColor(ROCCIA_MEDIA[0], ROCCIA_MEDIA[1], ROCCIA_MEDIA[2], 1.0))
    attenua = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 560)
    attenua.set_editor_property("r", ROCCIA_ATTENUATA)
    insieme = lerp(materiale, insieme, "", media, "", attenua, "", x + 50, y + 150)
    variazione = variazione_globale[0]
    if TINTA_ROCCIA > 0 and variazione is not None:
        uv_t = uv_mondo(materiale, xy_globale[0], 12000.0, x - 500, y + 1100)
        macchie = campiona(materiale, variazione, uv_t, x - 300, y + 1100, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        calda = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 300, y + 1250)
        calda.set_editor_property("constant", unreal.LinearColor(*ROCCIA_CALDA, 1.0))
        fredda = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 300, y + 1320)
        fredda.set_editor_property("constant", unreal.LinearColor(*ROCCIA_FREDDA, 1.0))
        tinta = lerp(materiale, calda, "", fredda, "", macchie, "R", x - 100, y + 1200)
        uno = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 100, y + 1350)
        uno.set_editor_property("constant", unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
        forza_t = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 1400)
        forza_t.set_editor_property("r", TINTA_ROCCIA)
        tinta = lerp(materiale, uno, "", tinta, "", forza_t, "", x + 50, y + 1250)
        tinto = nodo(materiale, unreal.MaterialExpressionMultiply, x + 100, y + 200)
        collega(insieme, "", tinto, "A")
        collega(tinta, "", tinto, "B")
        insieme = tinto
        # macchie medie a 20 m: da MACCHIE_MEDIE[0] (più scuro) a [1] (più chiaro)
        uv_mm = uv_mondo(materiale, xy_globale[0], 2000.0, x - 500, y + 1700)
        medie = campiona(materiale, variazione, uv_mm, x - 300, y + 1700, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        scuro_mm = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 1750)
        scuro_mm.set_editor_property("r", MACCHIE_MEDIE[0])
        chiaro_mm = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 1800)
        chiaro_mm.set_editor_property("r", MACCHIE_MEDIE[1])
        fattore_mm = lerp(materiale, scuro_mm, "", chiaro_mm, "", medie, "R", x + 50, y + 1750)
        macchiato = nodo(materiale, unreal.MaterialExpressionMultiply, x + 150, y + 250)
        collega(insieme, "", macchiato, "A")
        collega(fattore_mm, "", macchiato, "B")
        insieme = macchiato
    # strati: 1 + 0,12 * seno(quota / 3,5 m)
    quota = nodo(materiale, unreal.MaterialExpressionWorldPosition, x - 500, y + 600)
    z = nodo(materiale, unreal.MaterialExpressionComponentMask, x - 350, y + 600)
    for canale, acceso in (("r", False), ("g", False), ("b", True), ("a", False)):
        z.set_editor_property(canale, acceso)
    collega(quota, "", z, "")
    seno = nodo(materiale, unreal.MaterialExpressionSine, x - 200, y + 600)
    seno.set_editor_property("period", 350.0)
    collega(z, "", seno, "")
    ampiezza = nodo(materiale, unreal.MaterialExpressionMultiply, x - 50, y + 600)
    # (08/10) R3: strati più leggeri (prima 0,12: sui pendii chiari si vedevano "onde" regolari) e meno regolari:
    # un secondo seno a 9,7 m, più debole, rompe il passo fisso di 3,5 m
    ampiezza.set_editor_property("const_b", 0.05 * FORZA_STRATI)
    collega(seno, "", ampiezza, "A")
    seno2 = nodo(materiale, unreal.MaterialExpressionSine, x - 200, y + 750)
    seno2.set_editor_property("period", 970.0)
    collega(z, "", seno2, "")
    ampiezza2 = nodo(materiale, unreal.MaterialExpressionMultiply, x - 50, y + 750)
    ampiezza2.set_editor_property("const_b", 0.03 * FORZA_STRATI)
    collega(seno2, "", ampiezza2, "A")
    somma = nodo(materiale, unreal.MaterialExpressionAdd, x + 30, y + 680)
    collega(ampiezza, "", somma, "A")
    collega(ampiezza2, "", somma, "B")
    # (08/10) R3-f: gli strati solo sulle pareti quasi verticali (come nella realtà). Sui pendii grandi e lisci
    # diventavano righe ondulate che seguono le curve di livello. ripido = saturo((0,5 - normale.z) x 4):
    # 0 sui pendii sotto i 60 gradi, pieno sulle pareti oltre i 75.
    normale = nodo(materiale, unreal.MaterialExpressionVertexNormalWS, x - 500, y + 900)
    nz = nodo(materiale, unreal.MaterialExpressionComponentMask, x - 350, y + 900)
    for canale, acceso in (("r", False), ("g", False), ("b", True), ("a", False)):
        nz.set_editor_property(canale, acceso)
    collega(normale, "", nz, "")
    meno = nodo(materiale, unreal.MaterialExpressionOneMinus, x - 250, y + 900)
    collega(nz, "", meno, "")
    sposta = nodo(materiale, unreal.MaterialExpressionSubtract, x - 150, y + 900)
    sposta.set_editor_property("const_b", 0.5)
    collega(meno, "", sposta, "A")
    per4 = nodo(materiale, unreal.MaterialExpressionMultiply, x - 50, y + 900)
    per4.set_editor_property("const_b", 4.0)
    collega(sposta, "", per4, "A")
    ripido = nodo(materiale, unreal.MaterialExpressionSaturate, x + 50, y + 900)
    collega(per4, "", ripido, "")
    solo_pareti = nodo(materiale, unreal.MaterialExpressionMultiply, x + 60, y + 760)
    collega(somma, "", solo_pareti, "A")
    collega(ripido, "", solo_pareti, "B")
    strati = nodo(materiale, unreal.MaterialExpressionAdd, x + 100, y + 600)
    strati.set_editor_property("const_b", 1.0)
    collega(solo_pareti, "", strati, "A")
    scura = nodo(materiale, unreal.MaterialExpressionMultiply, x + 150, y + 200)
    scura.set_editor_property("const_b", 0.62)
    collega(insieme, "", scura, "A")
    finale = nodo(materiale, unreal.MaterialExpressionMultiply, x + 300, y + 300)
    collega(scura, "", finale, "A")
    collega(strati, "", finale, "B")
    if MUSCHIO > 0 and variazione is not None:
        # muschio = saturo((normale.z - 0,55) x 3) x macchie a 30 m x MUSCHIO
        piano = nodo(materiale, unreal.MaterialExpressionSubtract, x + 150, y + 1000)
        piano.set_editor_property("const_b", MUSCHIO_PENDENZA)
        collega(nz, "", piano, "A")
        piano3 = nodo(materiale, unreal.MaterialExpressionMultiply, x + 250, y + 1000)
        piano3.set_editor_property("const_b", 3.0)
        collega(piano, "", piano3, "A")
        dolce = nodo(materiale, unreal.MaterialExpressionSaturate, x + 350, y + 1000)
        collega(piano3, "", dolce, "")
        uv_m = uv_mondo(materiale, xy_globale[0], 3000.0, x - 500, y + 1500)
        chiazze = campiona(materiale, variazione, uv_m, x - 300, y + 1500, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        # le macchie della texture vanno da ~0,2 a ~1: sopra 0,6 c'è muschio, sotto no (chiazze, non velo)
        soglia = nodo(materiale, unreal.MaterialExpressionSubtract, x - 100, y + 1500)
        soglia.set_editor_property("const_b", 0.6)
        collega(chiazze, "R", soglia, "A")
        soglia4 = nodo(materiale, unreal.MaterialExpressionMultiply, x, y + 1500)
        soglia4.set_editor_property("const_b", 4.0)
        collega(soglia, "", soglia4, "A")
        macchia = nodo(materiale, unreal.MaterialExpressionSaturate, x + 100, y + 1500)
        collega(soglia4, "", macchia, "")
        quanto_m = nodo(materiale, unreal.MaterialExpressionMultiply, x + 450, y + 1100)
        collega(dolce, "", quanto_m, "A")
        collega(macchia, "", quanto_m, "B")
        quanto_m2 = nodo(materiale, unreal.MaterialExpressionMultiply, x + 550, y + 1100)
        quanto_m2.set_editor_property("const_b", MUSCHIO)
        collega(quanto_m, "", quanto_m2, "A")
        verde = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x + 450, y + 900)
        verde.set_editor_property("constant", unreal.LinearColor(*MUSCHIO_COLORE, 1.0))
        finale = lerp(materiale, finale, "", verde, "", quanto_m2, "", x + 600, y + 400)
    return finale


# (28/12, v0.2.10 «Le rocce della valle») ROCCIA AUTOMATICA: sui fianchi ripidi il prato diventa roccia da solo,
# qualunque cosa dicano le maschere (che al passo sono vecchie). Fra, da un video: le valli dei giochi belli hanno i
# fianchi di roccia, non di prato chiaro con i sassi sopra. La roccia e' una texture vera che si ripete senza cuciture
# (mossy_rock di PolyHaven, 4K, gia' nel progetto in /Game/Menu/Texture/mossy_rock), proiettata da tre lati come
# l'altra roccia, a due scale (4 m e 23 m) per non vedere la ripetizione. Il bordo fra prato e roccia non e' una riga:
# lo rompono le macchie di T_Variazione a 15 m. Sulla roccia automatica non cresce l'erba vera.
# Per tornare come prima: ROCCIA_AUTO = False e si rilancia lo script.
ROCCIA_AUTO = True
ROCCIA_AUTO_TEXTURE = "/Game/Menu/Texture/mossy_rock/mossy_rock_diff_4k"
ROCCIA_AUTO_NORMALE = "/Game/Menu/Texture/mossy_rock/mossy_rock_nor_dx_4k"
ROCCIA_AUTO_SCALE = (400.0, 2300.0, 9000.0)    # cm: la texture vicina, media e lontana
ROCCIA_AUTO_LONTANO = (3000.0, 15000.0)        # cm: da dove si passa alle scale grandi, e in quanto
ROCCIA_AUTO_INIZIO = 0.87              # normale.z: sotto comincia la roccia (~30 gradi; 28/12 sera, Fra: «stile Skyrim», prima 0,82)
ROCCIA_AUTO_DUREZZA = 8.0              # quanto in fretta diventa tutta roccia (8: piena verso i 40 gradi)
ROCCIA_AUTO_BORDO = 0.6                # quanto le macchie rompono il bordo
ROCCIA_AUTO_TINTA = (0.64, 0.67, 0.71) # (28/12 sera) piu' scura e fredda, grigio-azzurra come le montagne di Skyrim
# (28/12 sera) le venature grandi: la roccia piu' scura e piu' chiara a macchie di 60 m e di 9 m (da lontano non sembra
# piu' un telo tutto uguale, e la ripetizione a puntini sparisce)
ROCCIA_AUTO_MACCHIE_GRANDI = (0.45, 1.25)
ROCCIA_AUTO_MACCHIE_PICCOLE = (0.85, 1.10)
# (28/12 sera) anche la roccia delle maschere (R) usa la texture vera: la vecchia, chiara, da lontano faceva i puntini
ROCCIA_AUTO_ANCHE_MASCHERE = True
# (28/12 notte) NEVE SULLE CIME, come a Skyrim: sopra NEVE_AUTO_QUOTA (cm del mondo) la neve si posa dove il pendio e'
# dolce (sulle pareti ripide resta la roccia). Il bordo in basso e' rotto dalle macchie. 0 = spenta.
NEVE_AUTO = True
NEVE_AUTO_QUOTA = 38000.0         # (28/12 notte) misurata su Altezze_3000: le cime vicino al passo arrivano a ~45.000, solo lo 0,5% della valle supera 62.000
NEVE_AUTO_BANDA = 5000.0          # cm: in quanta quota passa da niente a tutta neve
NEVE_AUTO_PENDENZA = 0.72         # normale.z: sotto (pendii oltre ~44 gradi) niente neve
ROCCIA_AUTO_RUVIDA = 0.85
FUNZIONE_TRIPLANARE_NORMALE = "/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedNormal.WorldAlignedNormal"


def roccia_automatica(materiale, variazione, x, y):
    """(colore, normale, quanto) della roccia automatica, o None se mancano le texture o le funzioni."""
    if not ROCCIA_AUTO:
        return None
    tex = unreal.load_asset(ROCCIA_AUTO_TEXTURE) if libreria.does_asset_exist(ROCCIA_AUTO_TEXTURE) else None
    nor = unreal.load_asset(ROCCIA_AUTO_NORMALE) if libreria.does_asset_exist(ROCCIA_AUTO_NORMALE) else None
    f_col = unreal.load_asset(FUNZIONE_TRIPLANARE)
    f_nor = unreal.load_asset(FUNZIONE_TRIPLANARE_NORMALE)
    if tex is None or nor is None or f_col is None or f_nor is None:
        unreal.log_warning("[Valdorso] Valle: roccia automatica saltata (manca la texture mossy_rock o una funzione)")
        return None
    # la normal map deve essere trattata da normal map (se e' stata importata come colore, il rilievo esce sbagliato)
    if nor.get_editor_property("compression_settings") != unreal.TextureCompressionSettings.TC_NORMALMAP:
        nor.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        nor.set_editor_property("srgb", False)
        libreria.save_loaded_asset(nor)
        unreal.log("[Valdorso] Valle: mossy_rock_nor_dx_4k ora e' una normal map")

    def triplanare(funzione, texture, misura, dx, dy):
        oggetto = nodo(materiale, unreal.MaterialExpressionTextureObject, x - 500 + dx, y + dy)
        oggetto.set_editor_property("texture", texture)
        grandezza = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 500 + dx, y + 120 + dy)
        grandezza.set_editor_property("constant", unreal.LinearColor(misura, misura, misura, 1.0))
        chiamata = nodo(materiale, unreal.MaterialExpressionMaterialFunctionCall, x - 250 + dx, y + dy)
        chiamata.set_editor_property("material_function", funzione)
        collega(oggetto, "", chiamata, "TextureObject")
        collega(grandezza, "", chiamata, "TextureSize")
        return chiamata

    # (28/12 notte) da lontano la texture da 4 m faceva una trama a rombi sulle cime: con la distanza si passa alla
    # scala da 23 m e poi a quella da 90 m (quanto = saturo((distanza - 30 m) / 150 m))
    vicina = triplanare(f_col, tex, ROCCIA_AUTO_SCALE[0], 0, 0)
    media_t = triplanare(f_col, tex, ROCCIA_AUTO_SCALE[1], 0, 300)
    lontana_t = triplanare(f_col, tex, ROCCIA_AUTO_SCALE[2], 0, 600)
    quattro = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + 450)
    quattro.set_editor_property("r", 0.4)
    colore = lerp(materiale, vicina, "XYZ Texture", media_t, "XYZ Texture", quattro, "", x, y + 150)
    profondita = nodo(materiale, unreal.MaterialExpressionPixelDepth, x - 500, y + 2000)
    via = nodo(materiale, unreal.MaterialExpressionSubtract, x - 350, y + 2000)
    via.set_editor_property("const_b", ROCCIA_AUTO_LONTANO[0])
    collega(profondita, "", via, "A")
    diviso = nodo(materiale, unreal.MaterialExpressionDivide, x - 200, y + 2000)
    diviso.set_editor_property("const_b", ROCCIA_AUTO_LONTANO[1])
    collega(via, "", diviso, "A")
    lontano = nodo(materiale, unreal.MaterialExpressionSaturate, x - 50, y + 2000)
    collega(diviso, "", lontano, "")
    da_lontano = lerp(materiale, media_t, "XYZ Texture", lontana_t, "XYZ Texture", quattro, "", x, y + 350)
    colore = lerp(materiale, colore, "", da_lontano, "", lontano, "", x + 100, y + 150)
    tinta = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x, y + 500)
    tinta.set_editor_property("constant", unreal.LinearColor(*ROCCIA_AUTO_TINTA, 1.0))
    tinto = nodo(materiale, unreal.MaterialExpressionMultiply, x + 150, y + 200)
    collega(colore, "", tinto, "A")
    collega(tinta, "", tinto, "B")
    for scala, (scuro, chiaro), dy in ((6000.0, ROCCIA_AUTO_MACCHIE_GRANDI, 1500), (900.0, ROCCIA_AUTO_MACCHIE_PICCOLE, 1700)):
        uv_v = uv_mondo(materiale, xy_globale[0], scala, x - 500, y + dy)
        v = campiona(materiale, variazione, uv_v, x - 300, y + dy, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        a_ = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + dy)
        a_.set_editor_property("r", scuro)
        b_ = nodo(materiale, unreal.MaterialExpressionConstant, x - 100, y + dy + 50)
        b_.set_editor_property("r", chiaro)
        f_ = lerp(materiale, a_, "", b_, "", v, "R", x, y + dy)
        per = nodo(materiale, unreal.MaterialExpressionMultiply, x + 200, y + 250)
        collega(tinto, "", per, "A")
        collega(f_, "", per, "B")
        tinto = per
    normale_4m = triplanare(f_nor, nor, ROCCIA_AUTO_SCALE[0], 0, 700)
    # (28/12 notte) anche il rilievo da 4 m, da lontano, faceva file di puntini: con la distanza si appiattisce
    piatta = nodo(materiale, unreal.MaterialExpressionConstant3Vector, x - 100, y + 900)
    piatta.set_editor_property("constant", unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    normale = lerp(materiale, normale_4m, "XYZ Texture", piatta, "", lontano, "", x + 100, y + 800)

    # quanto = saturo((INIZIO - normale.z) x DUREZZA + (macchie - 0,5) x BORDO)
    vn = nodo(materiale, unreal.MaterialExpressionVertexNormalWS, x - 500, y + 1000)
    nz = nodo(materiale, unreal.MaterialExpressionComponentMask, x - 350, y + 1000)
    for canale, acceso in (("r", False), ("g", False), ("b", True), ("a", False)):
        nz.set_editor_property(canale, acceso)
    collega(vn, "", nz, "")
    inizio = nodo(materiale, unreal.MaterialExpressionConstant, x - 350, y + 1100)
    inizio.set_editor_property("r", ROCCIA_AUTO_INIZIO)
    sotto = nodo(materiale, unreal.MaterialExpressionSubtract, x - 200, y + 1000)
    collega(inizio, "", sotto, "A")
    collega(nz, "", sotto, "B")
    duro = nodo(materiale, unreal.MaterialExpressionMultiply, x - 50, y + 1000)
    duro.set_editor_property("const_b", ROCCIA_AUTO_DUREZZA)
    collega(sotto, "", duro, "A")
    uv_b = uv_mondo(materiale, xy_globale[0], 1500.0, x - 500, y + 1250)
    macchie = campiona(materiale, variazione, uv_b, x - 300, y + 1250, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    centro = nodo(materiale, unreal.MaterialExpressionSubtract, x - 100, y + 1250)
    centro.set_editor_property("const_b", 0.5)
    collega(macchie, "R", centro, "A")
    bordo = nodo(materiale, unreal.MaterialExpressionMultiply, x, y + 1250)
    bordo.set_editor_property("const_b", ROCCIA_AUTO_BORDO)
    collega(centro, "", bordo, "A")
    somma = nodo(materiale, unreal.MaterialExpressionAdd, x + 100, y + 1100)
    collega(duro, "", somma, "A")
    collega(bordo, "", somma, "B")
    quanto = nodo(materiale, unreal.MaterialExpressionSaturate, x + 200, y + 1100)
    collega(somma, "", quanto, "")
    unreal.log("[Valdorso] Valle: roccia automatica sui fianchi ripidi (da ~35 gradi)")
    return tinto, normale, quanto


def neve_automatica(materiale, variazione, x, y):
    """quanto di neve sulle cime (0..1), o None se spenta."""
    if not NEVE_AUTO:
        return None
    pos = nodo(materiale, unreal.MaterialExpressionWorldPosition, x - 500, y)
    z = nodo(materiale, unreal.MaterialExpressionComponentMask, x - 350, y)
    for canale, acceso in (("r", False), ("g", False), ("b", True), ("a", False)):
        z.set_editor_property(canale, acceso)
    collega(pos, "", z, "")
    sopra = nodo(materiale, unreal.MaterialExpressionSubtract, x - 200, y)
    sopra.set_editor_property("const_b", NEVE_AUTO_QUOTA)
    collega(z, "", sopra, "A")
    banda = nodo(materiale, unreal.MaterialExpressionDivide, x - 50, y)
    banda.set_editor_property("const_b", NEVE_AUTO_BANDA)
    collega(sopra, "", banda, "A")
    uv_n = uv_mondo(materiale, xy_globale[0], 2500.0, x - 500, y + 150)
    macchie = campiona(materiale, variazione, uv_n, x - 300, y + 150, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    centro = nodo(materiale, unreal.MaterialExpressionSubtract, x - 100, y + 150)
    centro.set_editor_property("const_b", 0.5)
    collega(macchie, "R", centro, "A")
    somma = nodo(materiale, unreal.MaterialExpressionAdd, x + 50, y + 50)
    collega(banda, "", somma, "A")
    collega(centro, "", somma, "B")
    alto = nodo(materiale, unreal.MaterialExpressionSaturate, x + 150, y + 50)
    collega(somma, "", alto, "")
    vn = nodo(materiale, unreal.MaterialExpressionVertexNormalWS, x - 500, y + 300)
    nz = nodo(materiale, unreal.MaterialExpressionComponentMask, x - 350, y + 300)
    for canale, acceso in (("r", False), ("g", False), ("b", True), ("a", False)):
        nz.set_editor_property(canale, acceso)
    collega(vn, "", nz, "")
    piano = nodo(materiale, unreal.MaterialExpressionSubtract, x - 200, y + 300)
    piano.set_editor_property("const_b", NEVE_AUTO_PENDENZA)
    collega(nz, "", piano, "A")
    piano6 = nodo(materiale, unreal.MaterialExpressionMultiply, x - 50, y + 300)
    piano6.set_editor_property("const_b", 6.0)
    collega(piano, "", piano6, "A")
    dolce = nodo(materiale, unreal.MaterialExpressionSaturate, x + 50, y + 300)
    collega(piano6, "", dolce, "")
    quanto = nodo(materiale, unreal.MaterialExpressionMultiply, x + 250, y + 150)
    collega(alto, "", quanto, "A")
    collega(dolce, "", quanto, "B")
    unreal.log("[Valdorso] Valle: neve sulle cime sopra quota %.0f" % NEVE_AUTO_QUOTA)
    return quanto


xy_globale = [None]
variazione_globale = [None]     # (08/10) T_Variazione, per le macchie della roccia (R5)


def esegui():
    # 1. Le texture.
    colori = {}
    normali = {}
    for nome, _, _ in SUPERFICI:
        colori[nome] = importa(CARTELLA_TEXTURE + "/T_" + nome + "_C.png", colore=True)
        normali[nome] = importa(CARTELLA_TEXTURE + "/T_" + nome + "_N.png", normale=True)
    variazione = importa(CARTELLA_TEXTURE + "/T_Variazione.png", colore=False)
    maschere = importa(MASCHERE, maschera=True)
    maschere2 = importa(MASCHERE2, maschera=True)
    senza_erba = importa(SENZA_ERBA, maschera=True) if os.path.exists(SENZA_ERBA) else None
    if maschere is None or None in colori.values() or None in normali.values() or variazione is None:
        unreal.log_error("[Valdorso] Valle: mancano delle texture, il materiale non si crea (vedi gli avvisi sopra).")
        return

    # Il paesaggio del livello aperto (serve la sua posizione per le maschere).
    paesaggi = [a for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
                if isinstance(a, unreal.Landscape)]
    if not paesaggi:
        unreal.log_error("[Valdorso] Valle: nel livello aperto non c'è un Landscape. Apri L_Valle e rilancia lo script.")
        return
    origine = paesaggi[0].get_actor_location()
    unreal.log("[Valdorso] Valle: angolo del paesaggio in X {:.0f}, Y {:.0f}".format(origine.x, origine.y))

    # 2. Il materiale (rifatto da capo a ogni lancio).
    percorso = DESTINAZIONE + "/M_Valle"
    # (08/10) Non si cancella più M_Valle per rifarlo: il paesaggio lo sta usando e Unreal a volte non riesce a
    # scaricarlo ("Failed to unload all packages during ForceDeleteObjects"). Si svuota e si riempie lo stesso materiale.
    if libreria.does_asset_exist(percorso):
        materiale = libreria.load_asset(percorso)
        mel.delete_all_material_expressions(materiale)
    else:
        materiale = strumenti.create_asset("M_Valle", DESTINAZIONE, unreal.Material, unreal.MaterialFactoryNew())
    materiale.set_editor_property("use_material_attributes", False)

    posizione = nodo(materiale, unreal.MaterialExpressionWorldPosition, -2400, 0)
    xy = nodo(materiale, unreal.MaterialExpressionComponentMask, -2200, 0)
    xy.set_editor_property("r", True)
    xy.set_editor_property("g", True)
    xy.set_editor_property("b", False)
    xy.set_editor_property("a", False)
    collega(posizione, "", xy, "")
    xy_globale[0] = xy

    # Le maschere coprono tutta la valle, a partire dall'angolo del paesaggio (la posizione dell'attore Landscape:
    # Unreal può averlo messo centrato sull'origine, quindi non si dà per scontato che parta da 0, 0).
    angolo = nodo(materiale, unreal.MaterialExpressionConstant2Vector, -2400, -700)
    angolo.set_editor_property("r", origine.x)
    angolo.set_editor_property("g", origine.y)
    dall_angolo = nodo(materiale, unreal.MaterialExpressionSubtract, -2200, -650)
    collega(xy, "", dall_angolo, "A")
    collega(angolo, "", dall_angolo, "B")
    uv_valle = uv_mondo(materiale, dall_angolo, LATO_VALLE_CM, -2000, -600)
    # (06/10) Compressione "Masks" vuole il campionatore "Masks", altrimenti il materiale non si compila.
    m = campiona(materiale, maschere, uv_valle, -1800, -600, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    # Ogni superficie: colore e normale, ripetuti alla sua scala.
    campioni = {}
    riga = 0
    for nome, scala, _ in SUPERFICI:
        uv = uv_mondo(materiale, xy, scala, -2000, 200 + riga * 500)
        c = campiona(materiale, colori[nome], uv, -1700, 200 + riga * 500, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        n = campiona(materiale, normali[nome], uv, -1700, 450 + riga * 500, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        campioni[nome] = (c, n)
        riga += 1

    # L'erba anche a una scala più grande (17 m), mescolata a metà: la ripetizione si nota meno.
    uv_erba2 = uv_mondo(materiale, xy, 1700.0, -2000, -1100)
    erba2 = campiona(materiale, colori["Erba"], uv_erba2, -1700, -1100, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    mezzo = nodo(materiale, unreal.MaterialExpressionConstant, -1500, -1200)
    mezzo.set_editor_property("r", 0.5)
    erba = lerp(materiale, campioni["Erba"][0], "RGB", erba2, "RGB", mezzo, "", -1300, -1100)
    # (08/10) R4: con l'erba vera sopra, il prato dipinto sotto era troppo chiaro e giallo: tra un ciuffo e l'altro e
    # oltre gli 80 m (dove l'erba vera finisce) si vedeva un tappeto pallido. Lo si scurisce verso il verde oliva dei fili.
    tinta = nodo(materiale, unreal.MaterialExpressionConstant3Vector, -1300, -950)
    tinta.set_editor_property("constant", unreal.LinearColor(ERBA_TINTA[0], ERBA_TINTA[1], ERBA_TINTA[2], 1.0))
    erba_scura = nodo(materiale, unreal.MaterialExpressionMultiply, -1150, -1050)
    collega(erba, "", erba_scura, "A")
    collega(tinta, "", erba_scura, "B")
    erba = erba_scura

    # Colore: erba -> terra (B) -> ghiaia (A) -> roccia (R) -> neve (G).
    c1 = lerp(materiale, erba, "", campioni["Terra"][0], "RGB", m, "B", -1000, -400)
    # (08/10) R4: la ghiaia ripetuta ogni 2,5 m faceva un "selciato" di celle tutte uguali: la si mescola a metà con
    # se stessa a 13 m (come l'erba), così le celle non si mettono più in fila.
    uv_ghiaia2 = uv_mondo(materiale, xy, 1300.0, -2000, -1300)
    ghiaia2 = campiona(materiale, colori["Ghiaia"], uv_ghiaia2, -1700, -1300, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    mezzo_g = nodo(materiale, unreal.MaterialExpressionConstant, -1500, -1350)
    mezzo_g.set_editor_property("r", 0.5)
    ghiaia = lerp(materiale, campioni["Ghiaia"][0], "RGB", ghiaia2, "RGB", mezzo_g, "", -1300, -1300)
    c2 = lerp(materiale, c1, "", ghiaia, "", m, "A", -800, -400)
    variazione_globale[0] = variazione
    auto = roccia_automatica(materiale, variazione, -1000, -4200)
    if auto is not None and ROCCIA_AUTO_ANCHE_MASCHERE:
        roccia = auto[0]
    else:
        roccia = roccia_vera(materiale, colori["Roccia"], -1000, -2400)
    c3 = lerp(materiale, c2, "", roccia, "", m, "R", -600, -400)
    c4 = lerp(materiale, c3, "", campioni["Neve"][0], "RGB", m, "G", -400, -400)
    # (28/12) la roccia automatica sopra a tutto (anche alla neve: sulle pareti ripide la neve non sta)
    if auto is not None:
        c4 = lerp(materiale, c4, "", auto[0], "", auto[2], "", -300, -300)
    neve_a = neve_automatica(materiale, variazione, -1000, -5200)
    if neve_a is not None:
        c4 = lerp(materiale, c4, "", campioni["Neve"][0], "RGB", neve_a, "", -250, -250)

    # Macchie grandi (50 m): un po' più chiaro o più scuro qua e là.
    uv_var = uv_mondo(materiale, xy, 5000.0, -2000, -1500)
    var = campiona(materiale, variazione, uv_var, -1700, -1500, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    scuro = nodo(materiale, unreal.MaterialExpressionConstant, -1300, -1650)
    scuro.set_editor_property("r", 0.8)
    chiaro = nodo(materiale, unreal.MaterialExpressionConstant, -1300, -1550)
    chiaro.set_editor_property("r", 1.12)
    fattore = lerp(materiale, scuro, "", chiaro, "", var, "R", -1100, -1550)
    finale = nodo(materiale, unreal.MaterialExpressionMultiply, -200, -400)
    collega(c4, "", finale, "A")
    collega(fattore, "", finale, "B")
    # (07/10) Bagnato (maschere2.R): la roccia e la ghiaia sotto gli spruzzi diventano più scure e lucide.
    m2 = None
    if maschere2 is not None:
        m2 = campiona(materiale, maschere2, uv_valle, -1800, -2900, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        scurito = nodo(materiale, unreal.MaterialExpressionMultiply, -150, -600)
        scurito.set_editor_property("const_b", BAGNATO_SCURO)
        collega(finale, "", scurito, "A")
        finale = lerp(materiale, finale, "", scurito, "", m2, "R", -50, -450)
    mel.connect_material_property(finale, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Normali, con le stesse maschere.
    n1 = lerp(materiale, campioni["Erba"][1], "RGB", campioni["Terra"][1], "RGB", m, "B", -1000, 400)
    n2 = lerp(materiale, n1, "", campioni["Ghiaia"][1], "RGB", m, "A", -800, 400)
    piatta = nodo(materiale, unreal.MaterialExpressionConstant3Vector, -1000, 750)
    piatta.set_editor_property("constant", unreal.LinearColor(0.0, 0.0, 1.0, 0.0))
    quanto = nodo(materiale, unreal.MaterialExpressionConstant, -1000, 850)
    quanto.set_editor_property("r", ROCCIA_PIATTA)
    roccia_n = lerp(materiale, campioni["Roccia"][1], "RGB", piatta, "", quanto, "", -800, 750)
    if auto is not None and ROCCIA_AUTO_ANCHE_MASCHERE:
        n3 = lerp(materiale, n2, "", auto[1], "", m, "R", -600, 400)
    else:
        n3 = lerp(materiale, n2, "", roccia_n, "", m, "R", -600, 400)
    n4 = lerp(materiale, n3, "", campioni["Neve"][1], "RGB", m, "G", -400, 400)
    if auto is not None:
        n4 = lerp(materiale, n4, "", auto[1], "", auto[2], "", -300, 500)
    if neve_a is not None:
        n4 = lerp(materiale, n4, "", campioni["Neve"][1], "RGB", neve_a, "", -250, 550)
    mel.connect_material_property(n4, "", unreal.MaterialProperty.MP_NORMAL)

    # Ruvidità: l'erba e la terra opache, la neve un poco lucida.
    ruvido = nodo(materiale, unreal.MaterialExpressionConstant, -600, 900)
    ruvido.set_editor_property("r", 0.9)
    lucido = nodo(materiale, unreal.MaterialExpressionConstant, -600, 1000)
    lucido.set_editor_property("r", 0.55)
    ruvidita = lerp(materiale, ruvido, "", lucido, "", m, "G", -400, 950)
    if m2 is not None:
        bagnata = nodo(materiale, unreal.MaterialExpressionConstant, -400, 1100)
        bagnata.set_editor_property("r", 0.25)
        ruvidita = lerp(materiale, ruvidita, "", bagnata, "", m2, "R", -250, 1000)
    if auto is not None:
        ruvida_auto = nodo(materiale, unreal.MaterialExpressionConstant, -300, 1150)
        ruvida_auto.set_editor_property("r", ROCCIA_AUTO_RUVIDA)
        ruvidita = lerp(materiale, ruvidita, "", ruvida_auto, "", auto[2], "", -150, 1050)
    if neve_a is not None:
        ruvida_neve = nodo(materiale, unreal.MaterialExpressionConstant, -300, 1250)
        ruvida_neve.set_editor_property("r", 0.55)
        ruvidita = lerp(materiale, ruvidita, "", ruvida_neve, "", neve_a, "", -100, 1150)
    mel.connect_material_property(ruvidita, "", unreal.MaterialProperty.MP_ROUGHNESS)

    # (08/10) R4: dove seminare l'erba vera (LandscapeGrassType di crea_erba_valle.py). "Prato" = dove il terreno è
    # erba (né terra, né ghiaia, né roccia, né neve); "Felci" = prato bagnato (maschere2.R: lungo fiumi e cascata).
    erba_tipi = {}
    for nome in ("Prato", "Felci"):
        percorso_lgt = "/Game/Valle/Erba/LGT_" + nome
        if libreria.does_asset_exist(percorso_lgt):
            erba_tipi[nome] = libreria.load_asset(percorso_lgt)
    if erba_tipi:
        resto = None
        for canale in ("B", "A", "R", "G"):
            meno = nodo(materiale, unreal.MaterialExpressionOneMinus, -300, 1400 + len(canale) * 0)
            collega(m, canale, meno, "")
            if resto is None:
                resto = meno
            else:
                per = nodo(materiale, unreal.MaterialExpressionMultiply, -200, 1400)
                collega(resto, "", per, "A")
                collega(meno, "", per, "B")
                resto = per
        if auto is not None:
            # (28/12) niente erba vera sulla roccia automatica
            non_roccia = nodo(materiale, unreal.MaterialExpressionOneMinus, -350, 1550)
            collega(auto[2], "", non_roccia, "")
            per_r = nodo(materiale, unreal.MaterialExpressionMultiply, -250, 1550)
            collega(resto, "", per_r, "A")
            collega(non_roccia, "", per_r, "B")
            resto = per_r
        if neve_a is not None:
            # niente erba vera sotto la neve delle cime
            non_neve = nodo(materiale, unreal.MaterialExpressionOneMinus, -350, 1600)
            collega(neve_a, "", non_neve, "")
            per_n = nodo(materiale, unreal.MaterialExpressionMultiply, -250, 1600)
            collega(resto, "", per_n, "A")
            collega(non_neve, "", per_n, "B")
            resto = per_n
        if senza_erba is not None:
            # (05/11) niente erba vera su strade, piazza e sotto le case del villaggio
            se = campiona(materiale, senza_erba, uv_valle, -700, 1700, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
            via = nodo(materiale, unreal.MaterialExpressionOneMinus, -500, 1700)
            collega(se, "R", via, "")
            per_se = nodo(materiale, unreal.MaterialExpressionMultiply, -250, 1650)
            collega(resto, "", per_se, "A")
            collega(via, "", per_se, "B")
            resto = per_se
            unreal.log("[Valdorso] Valle: niente erba vera dove dice T_SenzaErba (villaggio)")
        uscite = {"Prato": resto}
        if m2 is not None:
            felci = nodo(materiale, unreal.MaterialExpressionMultiply, -100, 1550)
            collega(resto, "", felci, "A")
            collega(m2, "R", felci, "B")
            uscite["Felci"] = felci
        erba = nodo(materiale, unreal.MaterialExpressionLandscapeGrassOutput, 100, 1400)
        voci = []
        for nome, tipo in erba_tipi.items():
            if nome not in uscite:
                continue
            voce = unreal.GrassInput()
            voce.set_editor_property("name", nome)
            voce.set_editor_property("grass_type", tipo)
            voci.append(voce)
        erba.set_editor_property("grass_types", voci, unreal.PropertyAccessChangeNotifyMode.ALWAYS)
        for voce in voci:
            nome = str(voce.get_editor_property("name"))
            if not mel.connect_material_expressions(uscite[nome], "", erba, nome):
                unreal.log_warning("[Valdorso] Valle: non riesco a collegare l'erba '{}'".format(nome))
        unreal.log("[Valdorso] Valle: erba vera su: " + ", ".join(str(v.get_editor_property("name")) for v in voci))
    else:
        unreal.log("[Valdorso] Valle: niente erba vera (manca /Game/Valle/Erba: prima crea_erba_valle.py)")

    mel.layout_material_expressions(materiale)
    mel.recompile_material(materiale)
    libreria.save_loaded_asset(materiale)
    unreal.log("[Valdorso] Valle: creato " + percorso)

    # 3. Sul paesaggio del livello aperto.
    for attore in paesaggi:
        attore.set_editor_property("landscape_material", materiale)
    unreal.log("[Valdorso] Valle: materiale messo sul paesaggio. Fatto.")


esegui()
