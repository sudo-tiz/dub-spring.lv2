// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <math.h>
#include <string.h>

#include "../src/dub_spring.c"

int
main(void)
{
  const LV2_Descriptor* descriptor = lv2_descriptor(0);
  LV2_Handle instance = descriptor->instantiate(descriptor, 48000.0, NULL, NULL);
  assert(instance);

  float in_l[256], in_r[256], out_l[256], out_r[256];
  float decay = 2.0f, damping = 35.0f, drip = 60.0f;
  float drive = 0.0f, width = 100.0f, mix = 100.0f, output = 100.0f;
  float* ports[] = {in_l, in_r, out_l, out_r, &decay, &damping, &drip, &drive, &width, &mix, &output};
  for (uint32_t port = 0; port < 11; ++port) {
    descriptor->connect_port(instance, port, ports[port]);
  }
  descriptor->activate(instance);

  float peak = 0.0f;
  float tail = 0.0f;
  double tail_energy = 0.0;
  unsigned sample = 0;
  for (unsigned block = 0; block < 188; ++block) {
    memset(in_l, 0, sizeof(in_l));
    memset(in_r, 0, sizeof(in_r));
    if (block == 0) in_l[0] = 1.0f;
    descriptor->run(instance, 256);
    for (unsigned i = 0; i < 256; ++i, ++sample) {
      assert(isfinite(out_l[i]) && isfinite(out_r[i]));
      peak = fmaxf(peak, fmaxf(fabsf(out_l[i]), fabsf(out_r[i])));
      if (sample > 4800) {
        tail = fmaxf(tail, fmaxf(fabsf(out_l[i]), fabsf(out_r[i])));
        tail_energy += (double)out_l[i] * out_l[i] + (double)out_r[i] * out_r[i];
      }
    }
  }
  assert(peak > 0.01f);
  assert(tail > 0.00001f);

  descriptor->activate(instance);
  drip = 0.0f;
  double zero_drip_energy = 0.0;
  sample = 0;
  for (unsigned block = 0; block < 188; ++block) {
    memset(in_l, 0, sizeof(in_l));
    memset(in_r, 0, sizeof(in_r));
    if (block == 0) in_l[0] = 1.0f;
    descriptor->run(instance, 256);
    for (unsigned i = 0; i < 256; ++i, ++sample) {
      if (sample > 4800) {
        zero_drip_energy += (double)out_l[i] * out_l[i] + (double)out_r[i] * out_r[i];
      }
    }
  }
  assert(fabs(tail_energy - zero_drip_energy) > 1e-8);

  descriptor->cleanup(instance);
  return 0;
}
