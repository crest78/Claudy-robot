# Caméra de Claudy (ESP32-S3-CAM + OV2640)

Pas encore testée (carte pas encore reçue). Fiche de test : `docs/pieces_19dec.md`, étapes 8 et 9.

- **Flasher** : `claudy_camera_COMPLET_0x0.bin` à l'adresse **0x0** (esptool-js dans Chrome, port USB de la carte ; si elle ne se connecte pas : tenir BOOT, appuyer RST, lâcher BOOT).
- **Wi-Fi** : la box si elle est enregistrée (Internet, http://claudy-cam.local), sinon « Claudy robot » en **192.168.4.201**, sinon son propre Wi-Fi « Claudy-cam » (claudy1234) → http://192.168.4.1.
- **Page** `/` : image, « Qu'est-ce que tu vois ? », réglages (clé API, modèle, plafond de photos par jour, Wi-Fi de la box, retourner/miroir).
- **Adresses** pour l'appli : `/photo` (JPEG), `/decris?q=...` (JSON `texte`), `/etat`, `/reglages`.
- **API Claude** : modèle `claude-opus-5-5` par défaut, effort bas, 2 phrases max. Une photo ≈ 1 centime ; `claude-haiku-5-5` (à taper dans « Modèle ») coûte beaucoup moins. Plafond par défaut : 30 photos par jour, compté dans la carte.
- **Brochage** : celui de l'ESP32-S3-EYE (le plus courant sur les ESP32-S3-CAM). Si l'image ne vient jamais (« caméra : erreur 0x… » au moniteur série 115200) : envoyer une photo des deux faces de la carte dans le fil, on adapte.
- **Compiler** : cœur ESP32 2.0.17, carte ESP32S3 Dev Module, Flash 16 Mo, PSRAM OPI, bibliothèque ArduinoJson 7.
