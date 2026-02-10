#include "../../../c-core/core.h"
#include "raylib.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define PIXEL_SCALE 20
#define FRAME_BUFFER_SIZE 64 * 32

typedef struct {
  u8 memory[4096];
  bool frame_buffer[FRAME_BUFFER_SIZE];
  u16 stack[16];
  u8 variable_registers[16]; // -> V
  u16 index_register;        // -> I
  u16 program_counter;       // -> PC
  u8 stack_pointer;
  u8 delay_timer;
  u8 sound_timer;
  bool dirty;
} Chip8;

typedef struct {
  u16 op;
  u16 x;
  u16 y;
  u16 n;
  u16 nn;
  u16 nnn;
  u16 type;
} Opcode;

Opcode decodeOpcode(Chip8 *c) {
  u16 opcode =
      (c->memory[c->program_counter] << 8) | c->memory[c->program_counter + 1];

  return (Opcode){
      .op = opcode,
      .x = (opcode & 0x0F00) >> 8,
      .y = (opcode & 0x00F0) >> 4,
      .n = opcode & 0x000F,
      .nn = opcode & 0x00FF,
      .nnn = opcode & 0x0FFF,
      .type = opcode & 0xF000,
  };
}

int loadRom(Chip8 *c) {
  FILE *file = fopen("./rom/2-ibm-logo.ch8", "rb");
  fseek(file, 0, SEEK_END);
  u64 file_size = ftell(file);
  assert(file_size <= 3584);

  fseek(file, 0, SEEK_SET);
  fread(&c->memory[0x200], file_size, 1, file);
  fclose(file);

  return 0;
}

double elapsed_ms(struct timespec start, struct timespec end) {
  return (end.tv_sec - start.tv_sec) * 1000.0 +
         (end.tv_nsec - start.tv_nsec) / 1e6;
}

int main() {
  InitWindow(64 * PIXEL_SCALE, 34 * PIXEL_SCALE,
             "raylib [core] example -basic window");

  SetTargetFPS(60);

  Chip8 machine_state = {0};

  loadRom(&machine_state);

  machine_state.program_counter = 0x200;

  Color pixel_buffer[FRAME_BUFFER_SIZE];

  Texture2D screen_texture = LoadTextureFromImage(GenImageColor(64, 32, BLACK));

  // u8 Zero[5] = {0xF0, 0x90, 0x90, 0x90, 0xF0};
  //
  // for (int j = 0; j < 5; j++) {
  //   for (int i = 0; i < 8; i++) {
  //     machine_state.frame_buffer[i * 32 + j] = (Zero[j] >> i) & 1;
  //   }
  // }

  // ClearBackground(BLACK);

  while (!WindowShouldClose()) {
    struct timespec t_start, t_end;
    // --- CPU Operations ---
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (int cycle = 0; cycle < 10; cycle++) {
      Opcode opcode = decodeOpcode(&machine_state);
      machine_state.program_counter += 2;

      switch (opcode.type) {
      case 0x0000: {
        ClearBackground(BLACK);
        for (int i = 0; i < FRAME_BUFFER_SIZE; i++) {
          machine_state.frame_buffer[i] = 0;
        }
      } break;
      case 0x1000: {
        // printf("jump %d", opcode.nnn);
        machine_state.program_counter = opcode.nnn;

        // return 0;
      } break;
      case 0x6000: {
        assert(opcode.x < 16);
        machine_state.variable_registers[opcode.x] = opcode.nn;
      } break;
      case 0x7000: {
        machine_state.variable_registers[opcode.x] += opcode.nn;
      } break;
      case 0xA000: {
        machine_state.index_register = opcode.nnn;
      } break;
      case 0xD000: {
        // for (int i = 0; i < 16; i++) {
        //   printf("var reg [%d] = %d\n", i,
        //   machine_state.variable_registers[i]);
        // }
        // printf("opcode.x 0x%.4X, %d\n", (opcode.x), (opcode.x));
        // printf("opcode.y 0x%.4X, %d\n", (opcode.y), (opcode.y));
        // printf("opcode.n 0x%.4X, %d\n", (opcode.n), (opcode.n));
        // printf("opcode.index_register 0x%.4X, %d\n",
        //        (machine_state.memory[machine_state.index_register]),
        //        (machine_state.index_register));

        for (int y = 0; y < opcode.n; y++) {
          for (int x = 7; x >= 0; x--) {
            u16 reg_x = machine_state.variable_registers[opcode.x];
            u16 reg_y = machine_state.variable_registers[opcode.y];
            machine_state.frame_buffer[(7 + reg_x - x) * 32 + (reg_y + y)] =
                machine_state.frame_buffer[(7 + reg_x - x) * 32 + (reg_y + y)] ^
                ((machine_state.memory[machine_state.index_register + y] >> x) &
                 1);
          }
        }

        machine_state.dirty = true;

      } break;
      }
    }

    /* run CPU instructions here */
    clock_gettime(CLOCK_MONOTONIC, &t_end);
    printf("CPU step: %.3f ms\n", elapsed_ms(t_start, t_end));

    // --- Rendering ---
    if (machine_state.dirty) {
      printf("drawing");

      clock_gettime(CLOCK_MONOTONIC, &t_start);
      for (int y = 0; y < 32; y++) {
        for (int x = 0; x < 64; x++) {
          int index = x * 32 + y;
          int px_idx = y * 64 + x;
          pixel_buffer[px_idx] =
              machine_state.frame_buffer[index] ? RAYWHITE : BLACK;
          // if (machine_state.frame_buffer[]) {
          //   DrawRectangle(x * PIXEL_SCALE, y * PIXEL_SCALE, PIXEL_SCALE,
          //                 PIXEL_SCALE, RAYWHITE);
          // }
        }
      }
    }

    UpdateTexture(screen_texture, pixel_buffer);

    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(screen_texture, (Rectangle){0, 0, 64, 32},
                   (Rectangle){0, 0, 64 * PIXEL_SCALE, 32 * PIXEL_SCALE},
                   (Vector2){0, 0}, 0.0f, WHITE);
    clock_gettime(CLOCK_MONOTONIC, &t_end);
    printf("Render step: %.3f ms\n", elapsed_ms(t_start, t_end));
    machine_state.dirty = false;

    EndDrawing();

    /* draw graphics here */

    // break;

    struct timespec end_ts;
    clock_gettime(CLOCK_MONOTONIC, &end_ts);
    u64 sec_delta = end_ts.tv_sec - t_start.tv_sec;
    u64 nsec_delta = end_ts.tv_nsec - t_start.tv_nsec;
    // u64 start_ms =
    //     (t_start.tv_sec * 1000000ULL) + (start_ts.tv_nsec / 1000ULL);
    // u64 end_ms = (end_ts.tv_sec * 1000000ULL) + (end_ts.tv_nsec / 1000ULL);
    //
    // u64 delta = end_ms - start_ms;
    u64 delta_time = (sec_delta * 1000000000) + nsec_delta;

    // printf("start: %llu \n", start_ms);
    // printf("end: %llu \n", end_ms);
    printf("delta: %llu %d\n", delta_time, delta_time < 16670000);

    // sleep(1);

    if (delta_time < 16670000) {
      u64 remain_time = 16670000 - delta_time;
      usleep(remain_time / 1000);

      // nanosleep(&(struct timespec){.tv_sec = sec_delta, .tv_nsec =
      // nsec_delta},
      //           NULL);
    }
  }

  UnloadTexture(screen_texture);

  CloseWindow();

  return 0;
}
