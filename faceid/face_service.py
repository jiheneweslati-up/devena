# -*- coding: utf-8 -*-
"""
Devena - service de reconnaissance faciale (appele par l'application Qt).

Usage :  python face_service.py capture [--samples 5] [--timeout 40] [--camera 0] [--no-liveness]

Ouvre la camera, verifie qu'une personne reelle est devant (elle doit tourner la tete
d'un cote puis de l'autre), puis calcule la "signature" du visage (embedding SFace, 128 valeurs).
La photo n'est jamais enregistree : seule la signature est renvoyee.

Sortie (derniere ligne sur stdout, en JSON) :
  {"ok": true,  "embedding": "<base64 de 128 float32>", "dim": 128}
  {"ok": false, "error": "message"}
"""
import argparse
import base64
import json
import os
import sys
import time


def sortie(donnees, code=0):
    print(json.dumps(donnees), flush=True)
    sys.exit(code)


try:
    import cv2
    import numpy as np
except ImportError:
    sortie({"ok": False, "error": "OpenCV n'est pas installe. Lancez installer_faceid.bat."}, 1)

ICI = os.path.dirname(os.path.abspath(__file__))
MODELE_DETECTION = os.path.join(ICI, "models", "face_detection_yunet_2023mar.onnx")
MODELE_RECONNAISSANCE = os.path.join(ICI, "models", "face_recognition_sface_2021dec.onnx")
FENETRE = "Devena - Reconnaissance faciale"


def ouvrir_camera(index):
    if os.name == "nt":
        cam = cv2.VideoCapture(index, cv2.CAP_DSHOW)
        if cam.isOpened():
            return cam
    cam = cv2.VideoCapture(index)
    return cam if cam.isOpened() else None


def ecrire(image, texte, y, couleur=(238, 217, 29)):
    cv2.putText(image, texte, (20, y), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 0), 4, cv2.LINE_AA)
    cv2.putText(image, texte, (20, y), cv2.FONT_HERSHEY_SIMPLEX, 0.7, couleur, 2, cv2.LINE_AA)


def capturer(args):
    for chemin in (MODELE_DETECTION, MODELE_RECONNAISSANCE):
        if not os.path.isfile(chemin):
            sortie({"ok": False, "error": "Modele manquant : " + os.path.basename(chemin)
                    + ". Lancez installer_faceid.bat."}, 1)

    camera = ouvrir_camera(args.camera)
    if camera is None:
        sortie({"ok": False, "error": "Camera introuvable ou deja utilisee."}, 1)

    detecteur = cv2.FaceDetectorYN.create(MODELE_DETECTION, "", (320, 320), 0.9, 0.3, 5000)
    reconnaisseur = cv2.FaceRecognizerSF.create(MODELE_RECONNAISSANCE, "")

    vu_cote_a = vu_cote_b = args.no_liveness   # verification de vivacite
    signatures = []
    debut = time.time()
    image_numero = 0
    cv2.namedWindow(FENETRE, cv2.WINDOW_AUTOSIZE)
    try:
        cv2.setWindowProperty(FENETRE, cv2.WND_PROP_TOPMOST, 1)
    except Exception:
        pass

    try:
        while True:
            if time.time() - debut > args.timeout:
                sortie({"ok": False, "error": "Temps ecoule : aucun visage valide capture."}, 1)

            ok, image = camera.read()
            if not ok or image is None:
                continue
            image = cv2.flip(image, 1)          # effet miroir, plus naturel pour l'utilisateur
            image_numero += 1
            hauteur, largeur = image.shape[:2]
            detecteur.setInputSize((largeur, hauteur))
            _, visages = detecteur.detect(image)
            nombre = 0 if visages is None else len(visages)

            if nombre == 0:
                ecrire(image, "Aucun visage detecte", 35, (80, 80, 255))
            elif nombre > 1:
                ecrire(image, "Une seule personne devant la camera", 35, (80, 80, 255))
            else:
                visage = visages[0]
                x, y, w, h = [int(v) for v in visage[:4]]
                cv2.rectangle(image, (x, y), (x + w, y + h), (238, 217, 29), 2)
                points = visage[4:14].reshape(5, 2)    # yeux, nez, coins de la bouche
                oeil_min = min(points[0][0], points[1][0])
                oeil_max = max(points[0][0], points[1][0])
                ecart = max(oeil_max - oeil_min, 1.0)
                position_nez = (points[2][0] - oeil_min) / ecart   # 0.5 = de face

                if not (vu_cote_a and vu_cote_b):
                    if position_nez < 0.30:
                        vu_cote_a = True
                    if position_nez > 0.70:
                        vu_cote_b = True
                    etat = ("ok" if vu_cote_a else "..") + " / " + ("ok" if vu_cote_b else "..")
                    ecrire(image, "Tournez lentement la tete d'un cote puis de l'autre", 35)
                    ecrire(image, "Verification : " + etat, 65)
                elif 0.38 < position_nez < 0.62:
                    ecrire(image, "Regardez la camera... %d/%d" % (len(signatures), args.samples), 35)
                    if image_numero % 3 == 0:
                        recadre = reconnaisseur.alignCrop(image, visage)
                        signature = reconnaisseur.feature(recadre).flatten().astype(np.float32)
                        norme = float(np.linalg.norm(signature))
                        if norme > 0:
                            signatures.append(signature / norme)
                else:
                    ecrire(image, "Regardez la camera de face", 35)

            ecrire(image, "Echap : annuler", hauteur - 20, (200, 200, 200))
            cv2.imshow(FENETRE, image)
            touche = cv2.waitKey(1) & 0xFF
            if touche == 27:
                sortie({"ok": False, "error": "Annule par l'utilisateur."}, 2)
            if image_numero > 5 and cv2.getWindowProperty(FENETRE, cv2.WND_PROP_VISIBLE) < 1:
                sortie({"ok": False, "error": "Annule par l'utilisateur."}, 2)
            if len(signatures) >= args.samples:
                break
    finally:
        camera.release()
        cv2.destroyAllWindows()

    moyenne = np.mean(signatures, axis=0)
    moyenne = moyenne / float(np.linalg.norm(moyenne))
    # Les captures doivent se ressembler : sinon image instable ou changement de personne
    if min(float(np.dot(s, moyenne)) for s in signatures) < 0.6:
        sortie({"ok": False, "error": "Captures trop differentes. Restez immobile et recommencez."}, 1)

    sortie({"ok": True,
            "embedding": base64.b64encode(moyenne.astype("<f4").tobytes()).decode("ascii"),
            "dim": int(moyenne.shape[0])})


def main():
    parser = argparse.ArgumentParser(description="Devena - reconnaissance faciale")
    parser.add_argument("mode", choices=["capture"])
    parser.add_argument("--samples", type=int, default=5)
    parser.add_argument("--timeout", type=int, default=40)
    parser.add_argument("--camera", type=int, default=0)
    parser.add_argument("--no-liveness", action="store_true")
    args = parser.parse_args()
    capturer(args)


if __name__ == "__main__":
    main()
