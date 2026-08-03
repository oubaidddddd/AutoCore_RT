# P1 — AutoCore RT — FreeRTOS ECU Core

Cœur applicatif temps réel de la plateforme **AutoCore RT**. Ce sous-projet
simule les composants logiciels `Engine` et `Battery` sous forme de tâches
FreeRTOS, publiant leurs mesures sur une file partagée qui préfigure la
future trame CAN (voir P2).

## Architecture

```
EngineTask (100 ms, prio 2)  ---\
                                  >---> xTelemetryQueue ---> CanDriverTask (prio 1) ---> SocketCAN (vcan0) + stdout
BatteryTask (100 ms, prio 2) ---/

SupervisorTask (1000 ms, prio 3) ---> surveille Engine/Battery/CanDriver (marge de pile,
                                       charge CPU, messages perdus) ---> stdout
```

- **EngineTask** / **BatteryTask** : tâches périodiques (`vTaskDelayUntil`),
  aucune allocation dynamique après l'initialisation.
- **xTelemetryQueue** : file FreeRTOS unique transportant des messages
  tagués (`TelemetryMsg_t`), correspondant aux identifiants CAN `0x100`
  (moteur) et `0x200` (batterie) définis dans le cahier des charges.
- **CanDriverTask** (P2) : consomme la file et émet une vraie trame
  SocketCAN par message (`can_driver_task_posix.c`, sur l'interface
  virtuelle `vcan0` ou celle définie par `CAN_DRIVER_IFACE`), en plus
  d'un log console. Le format des octets est défini dans
  `can_frame_codec.h`, partagé avec le récepteur Linux de
  `can-driver/`. Sur le port QEMU, faute de contrôleur CAN modélisé sur
  `mps2-an385`, `can_driver_task_qemu_stub.c` conserve le log console
  seul (comportement de l'ancien `CanStubTask` de P1). Voir
  `../can-driver/README.md` pour la validation de bout en bout.
- **SupervisorTask** : tâche de supervision (watchdog logiciel). Toutes
  les secondes, affiche la marge de pile restante d'Engine/Battery/
  CanDriver (`uxTaskGetStackHighWaterMark`), la charge CPU par tâche
  (`uxTaskGetSystemState`, appelée directement pour éviter tout malloc
  en cours de fonctionnement) et le nombre de messages perdus faute de
  place dans `xTelemetryQueue` (compteurs dans `telemetry_stats.c`).
  Priorité `idle+3`, volontairement supérieure à celle des tâches
  surveillées : un superviseur doit pouvoir s'exécuter même si les
  tâches qu'il surveille saturent le CPU, sinon il ne détecterait
  jamais ce cas précis. Reste sous la tâche timer FreeRTOS
  (`configMAX_PRIORITIES-1`) pour ne jamais perturber le noyau.
  *Limite connue* : sur le port POSIX, `ulPortGetRunTime()` s'appuie sur
  `times()` (résolution ~10 ms, compteur processus) — les pourcentages
  CPU affichés peuvent légèrement dépasser 100 % cumulés ; c'est un
  artefact de précision du port hôte, pas un défaut applicatif.
- **sensor_sim** / **telemetry_stats** / **can_frame_codec** :
  bibliothèques pures (aucune dépendance FreeRTOS) testées indépendamment
  du firmware (voir `test/`).

## Portage matériel

Deux ports sont disponibles, compilant **les mêmes fichiers applicatifs**
(`src/engine_task.c`, `src/battery_task.c`, `src/supervisor_task.c`,
`src/sensor_sim.c`, `src/telemetry_stats.c`, `src/can_frame_codec.c`) —
seuls la configuration FreeRTOS, le démarrage bas niveau, et
l'implémentation de `CanDriverTask` (SocketCAN réel vs. log console,
faute de contrôleur CAN sur la carte QEMU) changent :

| | Port POSIX (`build/`) | Port QEMU ARM (`build-qemu/`) |
|---|---|---|
| Config FreeRTOS | `posix/FreeRTOSConfig.h` | `qemu/FreeRTOSConfig.h` |
| Port FreeRTOS | `GCC_POSIX` (pthreads) | `GCC_ARM_CM3` |
| Démarrage | `main()` direct (host) | `qemu/startup_mps2.c` (vecteurs Cortex-M3) |
| Sortie console | `printf` → stdout Linux | `printf` → semihosting ARM (`qemu/syscalls_semihosting.c`) |
| Tas FreeRTOS | 4 Mo (host, sans contrainte) | 64 Ko (dimensionné cible embarquée) |

C'est tout l'intérêt de la séparation RTE / BSW inspirée d'AUTOSAR : la
logique métier ne sait pas sur quel port elle tourne.

### Port QEMU (`mps2-an385`, Cortex-M3)

```bash
mkdir -p build-qemu && cd build-qemu
cmake .. -DCMAKE_TOOLCHAIN_FILE=../qemu/arm-none-eabi.cmake -DCMAKE_BUILD_TYPE=Debug
make -j4

qemu-system-arm -M mps2-an385 -cpu cortex-m3 -nographic -semihosting \
    -kernel autocore_p1_qemu
```
`Ctrl+A` puis `X` pour quitter QEMU. Le firmware affiche les mêmes
messages `[CAN 0x100]`/`[CAN 0x200]` et les mêmes bilans `SupervisorTask`
que sur le port POSIX — validé sur plusieurs cycles sans dépassement de
pile ni perte de message.

Pour aller plus loin vers une vraie carte (STM32 Nucleo) : remplacer
`qemu/FreeRTOSConfig.h`, `qemu/mps2_an385.ld` et `qemu/startup_mps2.c`
par les équivalents du microcontrôleur ciblé (carte mémoire, table de
vecteurs, horloge réelle) ; remplacer `can_driver_task_qemu_stub.c` par
une implémentation écrivant dans les registres d'un vrai contrôleur CAN
(ex. bxCAN), en réutilisant `can_frame_codec.h` sans modification.

*Limite connue* : `configGENERATE_RUN_TIME_STATS` est désactivé sur ce
port (contrairement au port POSIX) — le port ARM_CM3 n'a pas de compteur
de temps CPU "gratuit" comme `times()` sous Linux ; il faudrait câbler un
timer CMSDK libre pour l'activer. `SupervisorTask` gère ce cas sans
modification (voir `qemu/FreeRTOSConfig.h`) : seule la ligne de charge
CPU par tâche disparaît, la marge de pile et les messages perdus restent
affichés normalement.

## Compilation et exécution (port POSIX)

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j4

./autocore_p1        # lance le firmware simulé (Ctrl+C pour arrêter)
ctest --output-on-failure   # exécute les tests unitaires Unity
```

## Tests

`test/test_sensor_sim.c` valide, indépendamment de FreeRTOS :
- que chaque capteur reste dans ses bornes physiques sur un grand nombre
  de pas (pas de dérive) ;
- le déterminisme (même `stepIndex` → même valeur) ;
- la variabilité (le capteur ne renvoie pas une constante).

`test/test_telemetry_stats.c` valide, indépendamment de FreeRTOS, que les
compteurs de messages perdus démarrent à zéro et que chacun n'incrémente
que son propre compteur (pas de contamination croisée engine/battery).

`test/test_can_frame_codec.c` valide, indépendamment de FreeRTOS, le
round-trip encodage/décodage des trames CAN (voir `can_frame_codec.h`),
les valeurs limites (température négative, rpm hors bornes) et le rejet
des trames trop courtes. Ce même fichier est réutilisé par
`can-driver/test/` (voir P2).

Validation de bout en bout du driver CAN (émission réelle sur `vcan0`,
capture et vérification indépendante via python-can) : voir
[`../can-driver/README.md`](../can-driver/README.md).

## Prochaines étapes

- **P2 terminé** : `CanDriverTask` émet de vraies trames SocketCAN sur
  `vcan0` (port POSIX) ; voir `can-driver/` pour le récepteur Linux et la
  validation de bout en bout.
- **P3** : remplacer `can-driver/src/can_receiver.c` par la véritable RTE
  (API read/write générique, Data Manager thread-safe).
- Portage optionnel vers une carte STM32 Nucleo réelle avec un vrai
  contrôleur CAN (bxCAN) — le port QEMU `mps2-an385` ci-dessus est déjà
  fonctionnel pour la logique applicative.
