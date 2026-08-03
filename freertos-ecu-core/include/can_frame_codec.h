/*
 * AutoCore RT — P2 Driver et bus CAN
 * Codec pur (aucune dépendance FreeRTOS ni SocketCAN) pour le format de
 * trame CAN utilisé entre la cible temps réel (P1) et la passerelle Linux
 * (P2/P3). Le cahier des charges fixe les identifiants CAN (0x100, 0x200)
 * mais pas le format des octets de charge utile : celui-ci est défini ici,
 * une seule fois, et partagé par l'émetteur (can_driver_task) et le
 * récepteur Linux (can-driver/src/can_receiver.c) pour garantir qu'ils
 * restent en accord.
 *
 * Format (gros-boutiste / "network order", octet de poids fort en tête) :
 *
 *   Trame moteur   (CAN_ID_ENGINE_RPM,     0x100), DLC = 4 octets
 *     [0-1] rpm            uint16
 *     [2-3] temperatureC   int16
 *
 *   Trame batterie (CAN_ID_BATTERY_STATUS, 0x200), DLC = 5 octets
 *     [0-1] voltageMilliV  uint16
 *     [2]   chargePercent  uint8
 *     [3-4] temperatureC   int16
 *
 * Le tick FreeRTOS (timestampTick) n'est pas transmis : il n'a de sens que
 * du côté émetteur. Au décodage, ce champ est mis à 0.
 */

#ifndef CAN_FRAME_CODEC_H
#define CAN_FRAME_CODEC_H

#include <stdint.h>

#include "ecu_types.h"

#define CAN_FRAME_ENGINE_DLC     4u
#define CAN_FRAME_BATTERY_DLC    5u

/* Encode pEngine/pBattery dans pPayload (buffer fourni par l'appelant,
 * d'au moins CAN_FRAME_*_DLC octets). Retourne le DLC à utiliser dans la
 * trame CAN. */
uint8_t CanCodec_EncodeEngine( const EngineData_t * pEngine, uint8_t * pPayload );
uint8_t CanCodec_EncodeBattery( const BatteryData_t * pBattery, uint8_t * pPayload );

/* Décode pPayload (dlc octets reçus) dans *pOut. Retourne 1 si dlc est
 * suffisant, 0 sinon (trame ignorée par l'appelant dans ce cas). canId et
 * timestampTick de *pOut sont renseignés par l'appelant/le décodeur, pas
 * déduits du payload. */
int CanCodec_DecodeEngine( const uint8_t * pPayload, uint8_t dlc, EngineData_t * pOut );
int CanCodec_DecodeBattery( const uint8_t * pPayload, uint8_t dlc, BatteryData_t * pOut );

#endif /* CAN_FRAME_CODEC_H */
