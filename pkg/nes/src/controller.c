#include "controller.h"


void init_joypad(struct JoyPad* joyPad, uint8_t player){
    joyPad->status = 0;
    joyPad->reg = 0;
    joyPad->player = player;
}

uint8_t read_joypad(struct JoyPad* joyPad){
    uint8_t val = joyPad->reg & 1;
    joyPad->reg >>= 1;
    joyPad->reg |= 0x80;
    return val;
}


void update_joypad(struct JoyPad* joyPad, uint16_t key, uint8_t pressed){
    if(!pressed) {
        joyPad->status &= ~key;
        if(key == TURBO_A) {
            joyPad->status &= ~BUTTON_A;
        }
        if(key == TURBO_B) {
            joyPad->status &= ~BUTTON_B;
        }
    } else {
        joyPad->status |= key;
        if(key == TURBO_A) {
            joyPad->status |= BUTTON_A;
        }
        if(key == TURBO_B) {
            joyPad->status |= BUTTON_B;
        }
    }
}

void turbo_trigger(struct JoyPad* joyPad){
    joyPad->status ^= joyPad->status >> 8;
}

