#!/usr/bin/env python3
"""
AutoCore RT — P2 Driver et bus CAN
Validation de bout en bout : lance le firmware P1 (port POSIX), capture les
trames qu'il emet reellement sur l'interface CAN (vcan0 par defaut) via
python-can, et verifie que 100% des trames recues sont conformes au format
attendu (identifiant, DLC, bornes physiques issues de sensor_sim.h).

Ce script decode les octets independamment du code C (can_frame_codec.c)
afin de valider le format de trame de maniere independante, pas seulement
la coherence interne du firmware.

Prerequis :
  - interface CAN virtuelle presente : sudo ip link add dev vcan0 type vcan
                                        sudo ip link set up vcan0
  - firmware P1 compile : voir freertos-ecu-core/build/autocore_p1
  - pip install python-can pytest

Usage :
  pytest can-driver/scripts/test_e2e_can.py -v
  CAN_DRIVER_IFACE=vcan0 pytest can-driver/scripts/test_e2e_can.py -v
"""

import os
import struct
import subprocess
import time
from pathlib import Path

import can
import pytest

CAN_ID_ENGINE_RPM = 0x100
CAN_ID_BATTERY_STATUS = 0x200

ENGINE_RPM_MIN, ENGINE_RPM_MAX = 800, 6000
ENGINE_TEMP_MIN_C, ENGINE_TEMP_MAX_C = 70, 105
BATTERY_VOLTAGE_MIN_MV, BATTERY_VOLTAGE_MAX_MV = 11800, 14400
BATTERY_CHARGE_MIN_PCT, BATTERY_CHARGE_MAX_PCT = 0, 100
BATTERY_TEMP_MIN_C, BATTERY_TEMP_MAX_C = 15, 45

CAPTURE_DURATION_S = 3.0
MIN_FRAMES_PER_ID = 5

REPO_ROOT = Path(__file__).resolve().parents[2]
FIRMWARE_PATH = REPO_ROOT / "freertos-ecu-core" / "build" / "autocore_p1"
CAN_IFACE = os.environ.get("CAN_DRIVER_IFACE", "vcan0")


def decode_engine(data: bytes):
    """Doit rester en accord avec can_frame_codec.c (CanCodec_EncodeEngine)."""
    assert len(data) >= 4, f"DLC insuffisant pour une trame ENGINE : {len(data)}"
    rpm = struct.unpack(">H", data[0:2])[0]
    temp_c = struct.unpack(">h", data[2:4])[0]
    return rpm, temp_c


def decode_battery(data: bytes):
    """Doit rester en accord avec can_frame_codec.c (CanCodec_EncodeBattery)."""
    assert len(data) >= 5, f"DLC insuffisant pour une trame BATTERY : {len(data)}"
    voltage_mv = struct.unpack(">H", data[0:2])[0]
    charge_pct = data[2]
    temp_c = struct.unpack(">h", data[3:5])[0]
    return voltage_mv, charge_pct, temp_c


@pytest.fixture(scope="module")
def can_bus():
    bus = can.interface.Bus(channel=CAN_IFACE, interface="socketcan")
    yield bus
    bus.shutdown()


@pytest.fixture(scope="module")
def firmware_process(can_bus):
    if not FIRMWARE_PATH.exists():
        pytest.skip(
            f"Firmware non compile : {FIRMWARE_PATH} introuvable. "
            "Compiler d'abord freertos-ecu-core (cmake + make)."
        )

    env = dict(os.environ)
    env["CAN_DRIVER_IFACE"] = CAN_IFACE
    proc = subprocess.Popen(
        [str(FIRMWARE_PATH)],
        env=env,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    time.sleep(0.3)  # laisse le temps au firmware de creer la file/taches
    yield proc
    proc.terminate()
    proc.wait(timeout=5)


@pytest.fixture(scope="module")
def captured_frames(can_bus, firmware_process):
    frames = []
    deadline = time.monotonic() + CAPTURE_DURATION_S
    while time.monotonic() < deadline:
        msg = can_bus.recv(timeout=0.5)
        if msg is not None:
            frames.append(msg)
    return frames


def test_frames_are_captured_on_the_bus(captured_frames):
    assert len(captured_frames) > 0, (
        f"Aucune trame recue sur '{CAN_IFACE}' en {CAPTURE_DURATION_S}s — "
        "le firmware emet-il bien sur cette interface ?"
    )


def test_engine_frames_are_well_formed_and_in_bounds(captured_frames):
    engine_frames = [f for f in captured_frames if f.arbitration_id == CAN_ID_ENGINE_RPM]
    assert len(engine_frames) >= MIN_FRAMES_PER_ID, (
        f"Seulement {len(engine_frames)} trame(s) ENGINE recue(s), "
        f"{MIN_FRAMES_PER_ID} attendues au minimum sur {CAPTURE_DURATION_S}s"
    )

    for frame in engine_frames:
        assert frame.dlc == 4, f"DLC ENGINE inattendu : {frame.dlc}"
        rpm, temp_c = decode_engine(bytes(frame.data))
        assert ENGINE_RPM_MIN <= rpm <= ENGINE_RPM_MAX, f"rpm hors bornes : {rpm}"
        assert ENGINE_TEMP_MIN_C <= temp_c <= ENGINE_TEMP_MAX_C, f"temperature hors bornes : {temp_c}"


def test_battery_frames_are_well_formed_and_in_bounds(captured_frames):
    battery_frames = [f for f in captured_frames if f.arbitration_id == CAN_ID_BATTERY_STATUS]
    assert len(battery_frames) >= MIN_FRAMES_PER_ID, (
        f"Seulement {len(battery_frames)} trame(s) BATTERY recue(s), "
        f"{MIN_FRAMES_PER_ID} attendues au minimum sur {CAPTURE_DURATION_S}s"
    )

    for frame in battery_frames:
        assert frame.dlc == 5, f"DLC BATTERY inattendu : {frame.dlc}"
        voltage_mv, charge_pct, temp_c = decode_battery(bytes(frame.data))
        assert BATTERY_VOLTAGE_MIN_MV <= voltage_mv <= BATTERY_VOLTAGE_MAX_MV, f"tension hors bornes : {voltage_mv}"
        assert BATTERY_CHARGE_MIN_PCT <= charge_pct <= BATTERY_CHARGE_MAX_PCT, f"charge hors bornes : {charge_pct}"
        assert BATTERY_TEMP_MIN_C <= temp_c <= BATTERY_TEMP_MAX_C, f"temperature hors bornes : {temp_c}"


def test_no_unexpected_can_ids(captured_frames):
    known_ids = {CAN_ID_ENGINE_RPM, CAN_ID_BATTERY_STATUS}
    unexpected = {f.arbitration_id for f in captured_frames} - known_ids
    assert not unexpected, f"Identifiants CAN inattendus recus : {[hex(i) for i in unexpected]}"
