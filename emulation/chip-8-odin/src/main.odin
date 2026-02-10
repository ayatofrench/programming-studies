package main

import "core:fmt"
import k2 "lib:karl2d"

// typedef struct {
//   u8 memory[4096];
//   bool frame_buffer[FRAME_BUFFER_SIZE];
//   u16 stack[16];
//   u8 variable_registers[16]; // -> V
//   u16 index_register;        // -> I
//   u16 program_counter;       // -> PC
//   u8 stack_pointer;
//   u8 delay_timer;
//   u8 sound_timer;
//   bool dirty;
// } Chip8;

FRAME_BUFFER_SIZE :: 10

Chip8 :: struct {
  memory: [4096]u8,
  frame_buffer: [FRAME_BUFFER_SIZE]bool,
  stack: [16]u16,
  variable_registers: [16]u8,
  index_register: u16,
  program_counter: u16,
  stack_pointer: u8,
  delay_timer: u8,
  sound_timer: u8,
  dirty: bool,
}

OpCode :: struct {
  op: u16,
  x: u16,
  y: u16,
  n: u16,
  nn: u16,
  nnn: u16,
  type: u16,
}

decodeOpcode :: proc(c: ^Chip8) -> OpCode {
  opcode := cast(u16)c.memory[c.program_counter] << 8 | cast(u16)c.memory[c.program_counter + 1]
  return OpCode{
    op = opcode,
    x = (opcode & 0x0F00) >> 8,
    y = (opcode & 0x00F0) >> 4,
    n = opcode & 0x000F,
    nn = opcode & 0x00FF,
    nnn = opcode & 0x0FFF,
    type = opcode & 0xF000,
  }
}

main :: proc() {
    k2.init(1280, 720, "Greetings from Karl2D!")

    for k2.update() {
        k2.clear(k2.LIGHT_BLUE)
        k2.draw_text("Hellope!", {50, 50}, 100, k2.DARK_BLUE)
        k2.present()
    }

    k2.shutdown()
}
