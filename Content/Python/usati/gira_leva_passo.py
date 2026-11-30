# Valdorso - Gira la leva della grata del passo (30/11/2026, scritto da Claude; una volta sola, poi va in usati/).
# Foto di Fra del 30/11: tirata, l'asta della leva entrava nella torre. Il modello SM_Leva e' specchiato (scala Y -1)
# e cosi' la rotazione andava al contrario di quello che vuole la chat 3D ("si tira verso la valle").
# Correzione: l'attore "Passo ~ leva della grata" gira di 180 gradi e il modello sull'asta di 180 al contrario
# (da -90 a +90): la leva si vede identica, ma l'asta gira dall'altra parte. Niente C++, niente da compilare.
# La stessa correzione e' gia' in crea_mura.py, quindi rilanciando "Mura: 13" resta giusta.
# Uso: L_Valle aperto, Tools -> Execute Python Script -> nuovi/gira_leva_passo.py, poi File -> Save All.
# Il resoconto va in Saved/Claude/leva_passo.txt.
import os

import unreal

ETICHETTA = "Passo ~ leva della grata"
RESOCONTO = os.path.join(unreal.Paths.project_saved_dir(), "Claude", "leva_passo.txt")
righe = []


def scrivi(t):
    righe.append(t)
    unreal.log("[Valdorso] leva del passo: " + t)


def main():
    sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    trovate = [a for a in sub.get_all_level_actors() if a.get_actor_label() == ETICHETTA]
    if not trovate:
        scrivi("NON TROVATA: nessun attore '%s' (L_Valle e' aperto? la zona del passo e' caricata?)" % ETICHETTA)
        return
    for leva in trovate:
        asta = leva.get_editor_property("asta")
        rel = asta.get_editor_property("relative_rotation")
        if abs(rel.yaw - 90.0) < 1.0:
            scrivi("gia' girata (modello a +90): non tocco niente")
            continue
        rot = leva.get_actor_rotation()
        leva.modify()
        asta.modify()
        leva.set_actor_rotation(unreal.Rotator(roll=rot.roll, pitch=rot.pitch, yaw=rot.yaw + 180.0), False)
        asta.set_relative_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=90.0), False, False)
        scrivi("GIRATA: attore da yaw %.2f a %.2f, modello da %.1f a 90; ora salva (File -> Save All)"
               % (rot.yaw, rot.yaw + 180.0, rel.yaw))


try:
    main()
except Exception as e:  # noqa: BLE001
    scrivi("ERRORE: %s" % e)
finally:
    try:
        os.makedirs(os.path.dirname(RESOCONTO), exist_ok=True)
        with open(RESOCONTO, "w", encoding="utf-8") as f:
            f.write("\n".join(righe) + "\n")
    except Exception:  # noqa: BLE001
        pass
