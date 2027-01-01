#!/usr/bin/env python3
"""
Capture & écoute temps réel du flux audio I2S (44.1 kHz stéréo 16 bits)
de l'ESP32-S3-Zero via son port USB-CDC natif (/dev/ttyACM0).

Protocole firmware :
  - Envoi 'c\\n' -> démarre le streaming de paquets binaires :
      [4 octets 'STYA'] [uint16 seq] [uint16 len=1024] [1024 octets PCM S16_LE stéréo]
  - Envoi 'x\\n' -> arrête le streaming.

Exemples :
  python3 scripts/esp_capture_wav.py --sec 15            # Enregistre 15 s en .wav
  python3 scripts/esp_capture_wav.py --sec 10 --play     # Enregistre 10 s puis lit avec aplay
  python3 scripts/esp_capture_wav.py --live              # Écoute en direct sur le Pi (Ctrl+C pour stopper)
  python3 scripts/esp_capture_wav.py --live -o jam.wav   # Écoute en direct + enregistre en même temps !
"""

import argparse
import glob
import math
import os
import queue
import select
import shutil
import struct
import subprocess
import sys
import termios
import threading
import time
import wave
from datetime import datetime

SAMPLE_RATE = 44100
CHANNELS = 2
SAMPLE_WIDTH = 2  # int16_t
MAGIC = b"STYA"


def auto_detect_port():
    for pattern in ("/dev/ttyACM*", "/dev/ttyUSB*"):
        matches = sorted(glob.glob(pattern))
        if matches:
            return matches[0]
    return None


def open_raw_serial(port_path):
    """Ouvre le port USB-CDC en mode raw (zéro dépendance pyserial requise)."""
    fd = os.open(port_path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attrs = termios.tcgetattr(fd)
    # Mode raw pur (pas de traduction CR/LF, pas d'écho, pas de XON/XOFF)
    attrs[0] = 0
    attrs[1] = 0
    attrs[2] = (attrs[2] & ~(termios.CSIZE | termios.PARENB | termios.CSTOPB)) | termios.CS8 | termios.CREAD | termios.CLOCAL
    attrs[3] = 0
    attrs[4] = termios.B115200
    attrs[5] = termios.B115200
    attrs[6][termios.VMIN] = 0
    attrs[6][termios.VTIME] = 0
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    termios.tcflush(fd, termios.TCIOFLUSH)
    return fd


def compute_levels(pcm_bytes):
    n = len(pcm_bytes) // 2
    if n == 0:
        return -99.0, -99.0
    samples = struct.unpack("<" + str(n) + "h", pcm_bytes)
    peak = max(abs(s) for s in samples)
    sq = sum(s * s for s in samples) / n
    rms = math.sqrt(sq)
    pk_db = 20.0 * math.log10(peak / 32768.0) if peak > 0 else -99.0
    rms_db = 20.0 * math.log10(rms / 32768.0) if rms > 0 else -99.0
    return pk_db, rms_db


def main():
    ap = argparse.ArgumentParser(description="Capture / écoute directe I2S de l'ESP32-S3 via USB-CDC")
    ap.add_argument("-p", "--port", help="Port série (défaut : auto /dev/ttyACM0)")
    ap.add_argument("-o", "--out", help="Fichier WAV de sortie (défaut : esp_capture_YYYYMMDD_HHMMSS.wav)")
    ap.add_argument("-s", "--sec", type=float, default=0.0, help="Durée en secondes (0 = jusqu'à Ctrl+C)")
    ap.add_argument("--live", action="store_true", help="Écoute en direct via aplay (sans attendre la fin)")
    ap.add_argument("--play", action="store_true", help="Joue le fichier WAV automatiquement à la fin")
    ap.add_argument("--latency", type=int, default=70, help="Tampon aplay en ms pour --live (défaut : 70 ms)")
    args = ap.parse_args()

    port = args.port or auto_detect_port()
    if not port:
        print("Erreur : aucun port /dev/ttyACM* trouvé. Vérifie que l'ESP32-S3 est branché en USB.", file=sys.stderr)
        sys.exit(1)

    save_wav = (not args.live) or bool(args.out)
    out_path = args.out
    if save_wav and not out_path:
        out_path = "esp_capture_" + datetime.now().strftime("%Y%m%d_%H%M%S") + ".wav"

    aplay_proc = None
    aplay_cmd = None
    if args.live:
        aplay_bin = shutil.which("aplay")
        if not aplay_bin:
            print("Erreur : 'aplay' introuvable pour le mode --live.", file=sys.stderr)
            sys.exit(1)
        buf_us = max(20000, args.latency * 1000)
        per_us = max(5000, buf_us // 4)
        aplay_cmd = [
            aplay_bin, "-q", "-t", "raw",
            "-f", "S16_LE", "-r", str(SAMPLE_RATE), "-c", str(CHANNELS),
            "--buffer-time=" + str(buf_us),
            "--period-time=" + str(per_us),
        ]
        aplay_proc = subprocess.Popen(aplay_cmd, stdin=subprocess.PIPE, bufsize=0)

    wav_file = None
    if save_wav:
        wav_file = wave.open(out_path, "wb")
        wav_file.setnchannels(CHANNELS)
        wav_file.setsampwidth(SAMPLE_WIDTH)
        wav_file.setframerate(SAMPLE_RATE)

    fd = open_raw_serial(port)
    print(f"[ESP-AUDIO] Connecté à {port} (44.1 kHz stéréo 16 bits)")
    if args.live:
        print(f"[ESP-AUDIO] Mode --live actif (tampon aplay ~{args.latency} ms)")
    if save_wav:
        print(f"[ESP-AUDIO] Enregistrement -> {out_path}")
    print("[ESP-AUDIO] Ctrl+C pour arrêter.")

    # Thread consommateur séparé pour aplay + écriture WAV (ne bloque JAMAIS la lecture USB-CDC !)
    pcm_q = queue.Queue(maxsize=256)
    stop_evt = threading.Event()
    wav_closed = threading.Event()

    def sink_worker():
        nonlocal aplay_proc
        try:
            while not stop_evt.is_set() or not pcm_q.empty():
                try:
                    block = pcm_q.get(timeout=0.05)
                except queue.Empty:
                    continue
                if block is None:
                    break
                if wav_file:
                    wav_file.writeframesraw(block)
                if aplay_proc and aplay_proc.stdin:
                    try:
                        aplay_proc.stdin.write(block)
                    except (BrokenPipeError, OSError):
                        try:
                            aplay_proc.stdin.close()
                        except Exception:
                            pass
                        try:
                            aplay_proc.wait(timeout=0.5)
                        except Exception:
                            aplay_proc.kill()
                        aplay_proc = None
                        if aplay_cmd and not stop_evt.is_set():
                            try:
                                aplay_proc = subprocess.Popen(aplay_cmd, stdin=subprocess.PIPE, bufsize=0)
                            except Exception:
                                aplay_proc = None
        finally:
            if wav_file:
                try:
                    wav_file.close()
                except Exception:
                    pass
                wav_closed.set()

    worker = threading.Thread(target=sink_worker, daemon=True)
    worker.start()

    # Démarre le flux binaire sur l'ESP32-S3 (avec relance auto tant qu'aucun paquet n'est reçu)
    try:
        os.write(fd, b"c\n")
    except (BlockingIOError, OSError):
        pass

    buf = bytearray()
    total_frames = 0
    packets_ok = 0
    packets_dropped = 0
    last_seq = None
    t_start = time.monotonic()
    t_last_ui = t_start
    t_last_retry = t_start
    t_last_pkt = t_start
    last_pk, last_rms = -99.0, -99.0

    try:
        while True:
            if args.sec > 0 and (total_frames / SAMPLE_RATE) >= args.sec:
                break

            rlist, _, _ = select.select([fd], [], [], 0.05)
            if rlist:
                try:
                    chunk = os.read(fd, 16384)
                except BlockingIOError:
                    chunk = None
                except OSError as exc:
                    print(f"\n[ESP-AUDIO] Port série déconnecté ({exc}).", file=sys.stderr)
                    break
                if chunk == b"":
                    print("\n[ESP-AUDIO] Flux USB-CDC fermé (ESP32 déconnecté ou redémarré).", file=sys.stderr)
                    break
                if chunk:
                    buf.extend(chunk)
            else:
                now = time.monotonic()
                if packets_ok == 0 and (now - t_last_retry) >= 0.6:
                    t_last_retry = now
                    try:
                        os.write(fd, b"c\n")
                    except (BlockingIOError, OSError):
                        pass
                    sys.stdout.write(f"\r  En attente du flux STYA sur {port} ({now - t_start:.1f}s)...   ")
                    sys.stdout.flush()
                elif packets_ok > 0 and (now - t_last_pkt) >= 1.2 and (now - t_last_retry) >= 1.0:
                    # Watchdog anti-gel USB-CDC : relance silencieusement le flux si l'ESP32 s'est figé
                    t_last_retry = now
                    try:
                        os.write(fd, b"c\n")
                    except (BlockingIOError, OSError):
                        pass

            # Extraction de tous les paquets 'STYA' complets (taille fixe firmware : 1024 octets = 256 frames stéréo)
            while True:
                idx = buf.find(MAGIC)
                if idx < 0:
                    if len(buf) > 3:
                        del buf[:-3]
                    break
                if idx > 0:
                    del buf[:idx]
                if len(buf) < 8:
                    break
                seq, payload_len = struct.unpack_from("<HH", buf, 4)
                if payload_len != 1024:
                    # Faux positif sur le magic : on saute 1 octet et on resynchronise
                    del buf[:1]
                    continue
                if len(buf) < 8 + payload_len:
                    break

                pcm = bytes(buf[8 : 8 + payload_len])
                del buf[: 8 + payload_len]

                if last_seq is not None:
                    expected = (last_seq + 1) & 0xFFFF
                    if seq != expected:
                        packets_dropped += (seq - expected) & 0xFFFF
                last_seq = seq
                packets_ok += 1
                t_last_pkt = time.monotonic()
                total_frames += payload_len // (CHANNELS * SAMPLE_WIDTH)

                if wav_file or aplay_proc:
                    try:
                        pcm_q.put_nowait(pcm)
                    except queue.Full:
                        packets_dropped += 1

                now = time.monotonic()
                if now - t_last_ui >= 0.25:
                    t_last_ui = now
                    last_pk, last_rms = compute_levels(pcm)
                    dur = total_frames / SAMPLE_RATE
                    sys.stdout.write(
                        f"\r  {dur:6.1f}s | Peak {last_pk:5.1f} dBFS | RMS {last_rms:5.1f} dBFS | pkts={packets_ok} drop={packets_dropped}   "
                    )
                    sys.stdout.flush()

    except KeyboardInterrupt:
        pass
    finally:
        try:
            os.write(fd, b"x\n")
            time.sleep(0.05)
        except (BlockingIOError, OSError):
            pass
        try:
            os.close(fd)
        except OSError:
            pass
        stop_evt.set()
        try:
            pcm_q.put_nowait(None)
        except queue.Full:
            pass
        worker.join(timeout=2.5)
        if aplay_proc:
            try:
                if aplay_proc.stdin:
                    aplay_proc.stdin.close()
                aplay_proc.wait(timeout=1.5)
            except Exception:
                aplay_proc.kill()
        if wav_file and not wav_closed.is_set() and not worker.is_alive():
            try:
                wav_file.close()
            except Exception:
                pass

    dur = total_frames / SAMPLE_RATE
    print(f"\n[ESP-AUDIO] Terminé : {dur:.2f} s ({packets_ok} paquets, {packets_dropped} perdus).")
    if save_wav and total_frames > 0:
        print(f"[ESP-AUDIO] Fichier prêt : {os.path.abspath(out_path)}")
        if args.play and shutil.which("aplay"):
            print("[ESP-AUDIO] Lecture avec aplay...")
            subprocess.run(["aplay", out_path])


if __name__ == "__main__":
    main()
