#ifndef TOPHAT_H
#define TOPHAT_H

#include <Arduino.h>

extern uint8_t health;

void setup_tophat();
void count_packet();
int updateTophat();
uint8_t tophat_receive();
void tophat_send(uint8_t data);

#endif