// SPDX-License-Identifier: GPL-3.0-only
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lv2/core/lv2.h>
#include <lv2/units/units.h>

#define PLUGIN_URI "urn:lv2-plugins:dub-spring"
#define COMB_COUNT 4
#define ALLPASS_COUNT 4

enum {
  PORT_IN_L,
  PORT_IN_R,
  PORT_OUT_L,
  PORT_OUT_R,
  PORT_DECAY,
  PORT_DAMPING,
  PORT_DRIP,
  PORT_DRIVE,
  PORT_WIDTH,
  PORT_MIX,
  PORT_OUTPUT
};

typedef struct {
  float* buffer;
  uint32_t size;
  uint32_t pos;
  float seconds;
  float state;
  float feedback;
  float damping;
  float dispersion;
  float dispersion_x;
  float dispersion_y;
} Comb;

typedef struct {
  float* buffer;
  uint32_t size;
  uint32_t pos;
  float gain;
} Allpass;

typedef struct {
  float previous;
  float y1;
  float y2;
  float a1;
  float a2;
  float b0;
} SpringMode;

typedef struct {
  const float* in_l;
  const float* in_r;
  float* out_l;
  float* out_r;
  const float* decay;
  const float* damping;
  const float* drip;
  const float* drive;
  const float* width;
  const float* mix;
  const float* output;
  Comb combs[2][COMB_COUNT];
  Allpass diffusers[2][ALLPASS_COUNT];
  SpringMode modes[2][2];
  double sample_rate;
  float smooth_alpha;
  float hp_alpha;
  float hp_state[2];
  float drive_gain;
  float drip_smooth;
  float width_smooth;
  float mix_smooth;
  float output_smooth;
} DubSpring;

static float
control(const float* port, float fallback, float min, float max)
{
  const float value = port ? *port : fallback;
  return isfinite(value) ? fminf(max, fmaxf(min, value)) : fallback;
}

static bool
alloc_delay(float** buffer, uint32_t* size, double sample_rate, float seconds)
{
  *size = (uint32_t)ceil(sample_rate * seconds) + 1;
  *buffer = (float*)calloc(*size, sizeof(float));
  return *buffer != NULL;
}

static void
free_buffers(DubSpring* self)
{
  for (unsigned ch = 0; ch < 2; ++ch) {
    for (unsigned i = 0; i < COMB_COUNT; ++i) {
      free(self->combs[ch][i].buffer);
    }
    for (unsigned i = 0; i < ALLPASS_COUNT; ++i) {
      free(self->diffusers[ch][i].buffer);
    }
  }
}

static LV2_Handle
instantiate(const LV2_Descriptor* descriptor, double rate, const char* path,
            const LV2_Feature* const* features)
{
  (void)descriptor;
  (void)path;
  (void)features;
  if (!isfinite(rate) || rate < 8000.0 || rate > 768000.0) {
    return NULL;
  }

  static const float comb_times[2][COMB_COUNT] = {
    {0.0297f, 0.0371f, 0.0411f, 0.0437f},
    {0.0311f, 0.0397f, 0.0453f, 0.0471f}
  };
  static const float allpass_times[2][ALLPASS_COUNT] = {
    {0.0043f, 0.0017f, 0.0101f, 0.0037f},
    {0.0049f, 0.0021f, 0.0113f, 0.0041f}
  };
  static const float mode_frequencies[2][2] = {
    {610.0f, 1310.0f}, {770.0f, 1580.0f}
  };

  DubSpring* self = (DubSpring*)calloc(1, sizeof(DubSpring));
  if (!self) {
    return NULL;
  }
  self->sample_rate = rate;
  self->smooth_alpha = 1.0f - expf(-1.0f / (0.01f * (float)rate));
  self->hp_alpha = 1.0f - expf(-2.0f * 3.14159265f * 30.0f / (float)rate);
  self->drive_gain = 1.0f;
  self->drip_smooth = 0.6f;
  self->width_smooth = 1.0f;
  self->mix_smooth = 1.0f;
  self->output_smooth = 1.0f;
  const float radius = expf(-1.0f / (0.06f * (float)rate));
  for (unsigned ch = 0; ch < 2; ++ch) {
    for (unsigned i = 0; i < 2; ++i) {
      SpringMode* mode = &self->modes[ch][i];
      const float omega = 6.28318530718f * mode_frequencies[ch][i] / (float)rate;
      mode->a1 = 2.0f * radius * cosf(omega);
      mode->a2 = -radius * radius;
      mode->b0 = 0.45f * sinf(omega);
    }
  }

  for (unsigned ch = 0; ch < 2; ++ch) {
    for (unsigned i = 0; i < COMB_COUNT; ++i) {
      Comb* comb = &self->combs[ch][i];
      comb->seconds = comb_times[ch][i];
      if (!alloc_delay(&comb->buffer, &comb->size, rate, comb->seconds)) {
        free_buffers(self);
        free(self);
        return NULL;
      }
    }
    for (unsigned i = 0; i < ALLPASS_COUNT; ++i) {
      Allpass* allpass = &self->diffusers[ch][i];
      if (!alloc_delay(&allpass->buffer, &allpass->size, rate, allpass_times[ch][i])) {
        free_buffers(self);
        free(self);
        return NULL;
      }
    }
  }
  return self;
}

static void
connect_port(LV2_Handle instance, uint32_t port, void* data)
{
  DubSpring* self = (DubSpring*)instance;
  switch (port) {
  case PORT_IN_L: self->in_l = (const float*)data; break;
  case PORT_IN_R: self->in_r = (const float*)data; break;
  case PORT_OUT_L: self->out_l = (float*)data; break;
  case PORT_OUT_R: self->out_r = (float*)data; break;
  case PORT_DECAY: self->decay = (const float*)data; break;
  case PORT_DAMPING: self->damping = (const float*)data; break;
  case PORT_DRIP: self->drip = (const float*)data; break;
  case PORT_DRIVE: self->drive = (const float*)data; break;
  case PORT_WIDTH: self->width = (const float*)data; break;
  case PORT_MIX: self->mix = (const float*)data; break;
  case PORT_OUTPUT: self->output = (const float*)data; break;
  }
}

static float
comb_tick(Comb* comb, float input, float feedback, float damping,
          float dispersion, float smooth)
{
  const float delayed = comb->buffer[comb->pos];
  comb->feedback += smooth * (feedback - comb->feedback);
  comb->damping += smooth * (damping - comb->damping);
  comb->dispersion += smooth * (dispersion - comb->dispersion);
  comb->state = delayed * (1.0f - comb->damping) + comb->state * comb->damping;
  const float scattered = comb->dispersion * comb->state + comb->dispersion_x
                          - comb->dispersion * comb->dispersion_y;
  comb->dispersion_x = comb->state;
  comb->dispersion_y = scattered;
  comb->buffer[comb->pos] = input + scattered * comb->feedback;
  comb->pos = comb->pos + 1 == comb->size ? 0 : comb->pos + 1;
  return delayed;
}

static float
allpass_tick(Allpass* allpass, float input, float gain, float smooth)
{
  allpass->gain += smooth * (gain - allpass->gain);
  const float delayed = allpass->buffer[allpass->pos];
  const float output = delayed - allpass->gain * input;
  allpass->buffer[allpass->pos] = input + allpass->gain * output;
  allpass->pos = allpass->pos + 1 == allpass->size ? 0 : allpass->pos + 1;
  return output;
}

static float
mode_tick(SpringMode* mode, float input)
{
  const float raw = mode->b0 * (input - mode->previous)
                    + mode->a1 * mode->y1 + mode->a2 * mode->y2;
  const float y = tanhf(raw);
  mode->previous = input;
  mode->y2 = mode->y1;
  mode->y1 = y;
  return y;
}

static void
activate(LV2_Handle instance)
{
  DubSpring* self = (DubSpring*)instance;
  for (unsigned ch = 0; ch < 2; ++ch) {
    for (unsigned i = 0; i < COMB_COUNT; ++i) {
      Comb* comb = &self->combs[ch][i];
      memset(comb->buffer, 0, comb->size * sizeof(float));
      comb->pos = 0;
      comb->state = comb->feedback = comb->damping = 0.0f;
      comb->dispersion = comb->dispersion_x = comb->dispersion_y = 0.0f;
    }
    for (unsigned i = 0; i < ALLPASS_COUNT; ++i) {
      Allpass* allpass = &self->diffusers[ch][i];
      memset(allpass->buffer, 0, allpass->size * sizeof(float));
      allpass->pos = 0;
      allpass->gain = 0.0f;
    }
    for (unsigned i = 0; i < 2; ++i) {
      self->modes[ch][i].previous = 0.0f;
      self->modes[ch][i].y1 = self->modes[ch][i].y2 = 0.0f;
    }
  }
  self->hp_state[0] = self->hp_state[1] = 0.0f;
  self->drive_gain = powf(10.0f, 0.05f * control(self->drive, 0.0f, 0.0f, 24.0f));
  self->drip_smooth = control(self->drip, 60.0f, 0.0f, 100.0f) * 0.01f;
  self->width_smooth = control(self->width, 100.0f, 0.0f, 100.0f) * 0.01f;
  self->mix_smooth = control(self->mix, 100.0f, 0.0f, 100.0f) * 0.01f;
  self->output_smooth = control(self->output, 100.0f, 0.0f, 100.0f) * 0.01f;
}

static void
run(LV2_Handle instance, uint32_t n_samples)
{
  DubSpring* self = (DubSpring*)instance;
  if (!self->out_l || !self->out_r || !n_samples) {
    return;
  }

  const float decay = control(self->decay, 2.0f, 0.2f, 8.0f);
  const float damping = control(self->damping, 35.0f, 0.0f, 100.0f) * 0.0095f;
  const float drip = control(self->drip, 60.0f, 0.0f, 100.0f) * 0.01f;
  const float drive_db = control(self->drive, 0.0f, 0.0f, 24.0f);
  const float drive_target = powf(10.0f, drive_db / 20.0f);
  const float width_target = control(self->width, 100.0f, 0.0f, 100.0f) * 0.01f;
  const float mix_target = control(self->mix, 100.0f, 0.0f, 100.0f) * 0.01f;
  const float output_target = control(self->output, 100.0f, 0.0f, 100.0f) * 0.01f;
  const float diffuser_gain = 0.25f + drip * 0.55f;
  const float dispersion = drip * 0.85f;
  float feedback[2][COMB_COUNT];
  for (unsigned ch = 0; ch < 2; ++ch) {
    for (unsigned i = 0; i < COMB_COUNT; ++i) {
      feedback[ch][i] = powf(0.001f, self->combs[ch][i].seconds / decay);
    }
  }

  for (uint32_t frame = 0; frame < n_samples; ++frame) {
    const float dry_l = self->in_l ? self->in_l[frame] : 0.0f;
    const float dry_r = self->in_r ? self->in_r[frame] : 0.0f;
    self->drive_gain += self->smooth_alpha * (drive_target - self->drive_gain);
    self->drip_smooth += self->smooth_alpha * (drip - self->drip_smooth);
    self->width_smooth += self->smooth_alpha * (width_target - self->width_smooth);
    self->mix_smooth += self->smooth_alpha * (mix_target - self->mix_smooth);
    self->output_smooth += self->smooth_alpha * (output_target - self->output_smooth);

    const float input[2] = {dry_l, dry_r};
    float tank_in[2];
    for (unsigned ch = 0; ch < 2; ++ch) {
      self->hp_state[ch] += self->hp_alpha * (input[ch] - self->hp_state[ch]);
      const float high_passed = input[ch] - self->hp_state[ch];
      const float spring_mode = mode_tick(&self->modes[ch][0], high_passed)
                                + mode_tick(&self->modes[ch][1], high_passed);
      const float excited = high_passed + self->drip_smooth * 0.25f * spring_mode;
      tank_in[ch] = self->drive_gain > 1.001f ? tanhf(excited * self->drive_gain) : excited;
    }
    float tank_out[2] = {0.0f, 0.0f};

    for (unsigned ch = 0; ch < 2; ++ch) {
      for (unsigned i = 0; i < 2; ++i) {
        tank_in[ch] = allpass_tick(&self->diffusers[ch][i], tank_in[ch],
                                    diffuser_gain, self->smooth_alpha);
      }
      for (unsigned i = 0; i < COMB_COUNT; ++i) {
        tank_out[ch] += comb_tick(&self->combs[ch][i], tank_in[ch],
                                  feedback[ch][i], damping, dispersion, self->smooth_alpha);
      }
      tank_out[ch] *= 0.5f;
      for (unsigned i = 2; i < ALLPASS_COUNT; ++i) {
        tank_out[ch] = allpass_tick(&self->diffusers[ch][i], tank_out[ch],
                                     diffuser_gain, self->smooth_alpha);
      }
    }

    const float mid = 0.5f * (tank_out[0] + tank_out[1]);
    const float side = 0.5f * (tank_out[0] - tank_out[1]) * self->width_smooth;
    const float wet_l = mid + side;
    const float wet_r = mid - side;
    self->out_l[frame] = (dry_l * (1.0f - self->mix_smooth) + wet_l * self->mix_smooth)
                         * self->output_smooth;
    self->out_r[frame] = (dry_r * (1.0f - self->mix_smooth) + wet_r * self->mix_smooth)
                         * self->output_smooth;
  }
}

static void
cleanup(LV2_Handle instance)
{
  DubSpring* self = (DubSpring*)instance;
  free_buffers(self);
  free(self);
}

static const LV2_Descriptor descriptor = {
  PLUGIN_URI, instantiate, connect_port, activate, run, NULL, cleanup, NULL
};

LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index)
{
  return index == 0 ? &descriptor : NULL;
}
