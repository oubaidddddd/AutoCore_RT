# P2 — AutoCore RT — Driver et bus CAN

Sous-projet assurant la liaison entre l'ECU temps réel (P1,
`freertos-ecu-core/`) et le monde Linux via un bus CAN structuré,
conformément au cahier des charges (section P2).

## Ce que fait ce sous-projet

- **Côté cible temps réel** (`freertos-ecu-core/src/can_driver_task_posix.c`) :
  `CanDriverTask` émet une vraie trame SocketCAN par message reçu sur la
  file de télémétrie, sur l'interface virtuelle `vcan0` (ou celle définie
  par `CAN_DRIVER_IFACE`).
- **Côté Linux** (`can-driver/src/can_receiver.c`) : écoute la même
  interface, décode les trames reçues et affiche les valeurs physiques
  décodées.
- **Format de trame** : défini une seule fois dans
  `freertos-ecu-core/include/can_frame_codec.h`, partagé par l'émetteur et
  le récepteur pour garantir qu'ils restent en accord (voir ce fichier
  pour le détail octet par octet).

```
EngineTask/BatteryTask (P1) -> xTelemetryQueue -> CanDriverTask
                                                       |
                                                 (SocketCAN, vcan0)
                                                       |
                                                  can_receiver (P2)
```

## Prérequis

Interface CAN virtuelle (une fois par session, ou de façon permanente via
une règle udev/systemd si besoin) :

```bash
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
```

Aucune commande ultérieure (compilation, exécution, tests) n'a besoin de
`sudo` : envoyer/recevoir sur une interface SocketCAN déjà créée est une
opération utilisateur normale.

Dépendances Python pour le test de bout en bout :
```bash
pip3 install --user python-can pytest
```

## Compilation et exécution

Ce sous-projet réutilise directement `can_frame_codec.c`/`.h` et
`ecu_types.h` de `freertos-ecu-core/` (même repo, dépendance de conception
assumée : P2 valide justement ce que P1 émet) :

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j4

./can_receiver vcan0        # écoute et décode en continu (Ctrl+C pour arrêter)
ctest --output-on-failure   # tests unitaires du codec
```

Démonstration manuelle complète (deux terminaux) :
```bash
# Terminal 1
cd can-driver/build && ./can_receiver vcan0

# Terminal 2
cd freertos-ecu-core/build && ./autocore_p1
```

## Tests

- `test/CMakeLists.txt` (Unity) : réutilise
  `freertos-ecu-core/test/test_can_frame_codec.c` — round-trip
  encodage/décodage, valeurs limites (température négative, rpm saturé),
  rejet des trames trop courtes.
- `scripts/test_e2e_can.py` (python-can + pytest) : lance le firmware P1
  réel, capture les trames qu'il émet effectivement sur `vcan0`, et
  vérifie — en décodant les octets indépendamment du code C — que 100%
  des trames reçues sont bien formées et dans les bornes physiques
  définies par `sensor_sim.h`. Correspond directement au critère
  d'acceptation du cahier des charges pour P2.

```bash
python3 -m pytest can-driver/scripts/test_e2e_can.py -v
```

## Limites connues

- Émission CAN réelle uniquement sur le port POSIX (host Linux). Le port
  QEMU (`mps2-an385`) n'a pas de contrôleur CAN modélisé : la carte
  virtuelle en est simplement dépourvue. Le driver s'y limite donc à
  l'ancien comportement de log console (`can_driver_task_qemu_stub.c`),
  sans régression sur le reste du firmware.
- Le portage vers un vrai contrôleur CAN physique (bxCAN sur STM32,
  option matérielle du cahier des charges) réutiliserait
  `can_frame_codec.h` sans modification — seul le point d'écriture bas
  niveau (registres du contrôleur au lieu d'un socket Linux) changerait.

## Prochaines étapes

- **P3** : remplacer `can_receiver.c` par la véritable RTE (API
  read/write générique, Data Manager thread-safe, intégration en service
  autonome).
