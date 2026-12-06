#ifndef TOF_H
#define TOF_H

#include <Arduino.h>
#include <VL53L0X.h>
#include <Wire.h>

#define MUX_ADDR 0x70   // TCA9548A default address

// Multiplexer channel each sensor is wired to: CHECK AGAINST YOUR WIRING
#define CH_F_LOW 0
#define CH_F_HIGH 1
#define CH_FL 2
#define CH_BL 3
#define CH_FR 4

// One object per sensor. All stay at 0x29; the mux keeps them separate.
extern VL53L0X tof_f_low;    // front middle, bottom platform
extern VL53L0X tof_f_high;   // front middle, 2nd platform
extern VL53L0X tof_fl;       // front left  (pointing left)
extern VL53L0X tof_bl;       // back left   (pointing left)
extern VL53L0X tof_fr;       // front right (pointing right)

void setup_tof();
int read_distance(VL53L0X &sensor, uint8_t channel);

#endif