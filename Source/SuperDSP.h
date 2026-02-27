#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

// =============================================================================
//  SuperReverb v2.0 — Production Dattorro Modulated Tank
//  Based on: Dattorro (1997) "Effect Design Part 1: Reverberator and Other
//  Filters"
//
//  Signal Flow:
//    Input → Pre-Delay → Input Diffusion (4x AP) → Tank L/R (cross-coupled)
//         → Modulated AP + Delay + Lowpass → Output Taps → Wet/Dry Mix
// =============================================================================

class AllPassDelay {
public:
  void prepare(float sampleRate, float maxDelayMs) {
    int maxSamples = (int)(sampleRate * maxDelayMs / 1000.0f) + 4;
    buffer.assign((size_t)maxSamples, 0.0f);
    bufferSize = maxSamples;
    writePos = 0;
  }

  void setDelaySamples(int samples) {
    delaySamples = juce::jlimit(1, bufferSize - 1, samples);
  }

  float processSample(float input, float g) {
    int readPos = (writePos - delaySamples + bufferSize) % bufferSize;
    float delayed = buffer[(size_t)readPos];

    float output = -g * input + delayed;
    buffer[(size_t)writePos] = input + g * delayed;

    writePos = (writePos + 1) % bufferSize;
    return output;
  }

  void reset() { std::fill(buffer.begin(), buffer.end(), 0.0f); }

private:
  std::vector<float> buffer;
  int bufferSize = 0;
  int writePos = 0;
  int delaySamples = 1;
};

class ModulatedAllPassDelay {
public:
  void prepare(float sampleRate, float maxDelayMs) {
    sr = sampleRate;
    int maxSamples = (int)(sampleRate * maxDelayMs / 1000.0f) + 8;
    buffer.assign((size_t)maxSamples, 0.0f);
    bufferSize = maxSamples;
    writePos = 0;
    lfoPhase = 0.0f;
  }

  float processSample(float input, float g, float baseDelaySamples,
                      float lfoRateHz, float lfoDepthSamples) {
    lfoPhase += lfoRateHz / sr;
    if (lfoPhase >= 1.0f)
      lfoPhase -= 1.0f;
    float lfo = std::sin(lfoPhase * juce::MathConstants<float>::twoPi);

    float delaySamplesF = baseDelaySamples + lfo * lfoDepthSamples;
    delaySamplesF = juce::jlimit(1.0f, (float)(bufferSize - 2), delaySamplesF);

    int d0 = (int)delaySamplesF;
    float frac = delaySamplesF - (float)d0;

    int r0 = (writePos - d0 + bufferSize) % bufferSize;
    int r1 = (writePos - d0 - 1 + bufferSize) % bufferSize;
    float delayed =
        buffer[(size_t)r0] + frac * (buffer[(size_t)r1] - buffer[(size_t)r0]);

    float output = -g * input + delayed;
    buffer[(size_t)writePos] = input + g * delayed;
    writePos = (writePos + 1) % bufferSize;
    return output;
  }

  void setLfoPhaseOffset(float offsetNormalized) {
    lfoPhase = offsetNormalized;
  }

  void reset() { std::fill(buffer.begin(), buffer.end(), 0.0f); }

private:
  std::vector<float> buffer;
  int bufferSize = 0;
  int writePos = 0;
  float lfoPhase = 0.0f;
  float sr = 44100.0f;
};

class SimpleDelay {
public:
  void prepare(float /*sampleRate*/, int maxSamples) {
    buffer.assign((size_t)maxSamples + 4, 0.0f);
    bufferSize = (int)buffer.size();
    writePos = 0;
  }

  void setDelaySamples(int samples) {
    delaySamples = juce::jlimit(1, bufferSize - 1, samples);
  }

  float processSample(float input) {
    buffer[(size_t)writePos] = input;
    int readPos = (writePos - delaySamples + bufferSize) % bufferSize;
    float out = buffer[(size_t)readPos];
    writePos = (writePos + 1) % bufferSize;
    return out;
  }

  void reset() { std::fill(buffer.begin(), buffer.end(), 0.0f); }

private:
  std::vector<float> buffer;
  int bufferSize = 0;
  int writePos = 0;
  int delaySamples = 1;
};

class SuperReverb {
public:
  void prepare(double sampleRate, int /*maxBlockSize*/) {
    sr = (float)sampleRate;

    int maxPreDelaySamples = (int)(sr * 0.1f) + 4;
    preDelayBuffer.assign((size_t)maxPreDelaySamples, 0.0f);
    preDelayBufSize = maxPreDelaySamples;
    preDelayWrite = 0;

    float scale = sr / 29761.0f;
    diff1.prepare(sr, 20.0f);
    diff1.setDelaySamples((int)(142 * scale));
    diff2.prepare(sr, 20.0f);
    diff2.setDelaySamples((int)(107 * scale));
    diff3.prepare(sr, 20.0f);
    diff3.setDelaySamples((int)(379 * scale));
    diff4.prepare(sr, 20.0f);
    diff4.setDelaySamples((int)(277 * scale));

    float apBase1L = 672 * scale;
    float apBase1R = 908 * scale;
    float apBase2L = 1800 * scale;
    float apBase2R = 2656 * scale;

    tankAP1L.prepare(sr, 60.0f);
    tankAP1LBase = apBase1L;
    tankAP1R.prepare(sr, 60.0f);
    tankAP1RBase = apBase1R;
    tankAP2L.prepare(sr, 80.0f);
    tankAP2LBase = apBase2L;
    tankAP2R.prepare(sr, 80.0f);
    tankAP2RBase = apBase2R;

    tankAP1L.setLfoPhaseOffset(0.00f);
    tankAP1R.setLfoPhaseOffset(0.25f);
    tankAP2L.setLfoPhaseOffset(0.50f);
    tankAP2R.setLfoPhaseOffset(0.75f);

    delayL1.prepare(sr, (int)(sr * 0.2f));
    delayL1.setDelaySamples((int)(4453 * scale));
    delayL2.prepare(sr, (int)(sr * 0.2f));
    delayL2.setDelaySamples((int)(3720 * scale));
    delayR1.prepare(sr, (int)(sr * 0.2f));
    delayR1.setDelaySamples((int)(4217 * scale));
    delayR2.prepare(sr, (int)(sr * 0.2f));
    delayR2.setDelaySamples((int)(3163 * scale));

    decaySmoothed.reset(sr, 0.05);
    dampingSmoothed.reset(sr, 0.05);
    modDepthSmoothed.reset(sr, 0.05);
    mixSmoothed.reset(sr, 0.05);
    preDelaySmoothed.reset(sr, 0.02);

    decaySmoothed.setCurrentAndTargetValue(0.6f);
    dampingSmoothed.setCurrentAndTargetValue(0.5f);
    modDepthSmoothed.setCurrentAndTargetValue(0.5f);
    mixSmoothed.setCurrentAndTargetValue(0.3f);
    preDelaySmoothed.setCurrentAndTargetValue(0.0f);

    lastL = lastR = 0.0f;
    reset();
  }

  void setParameters(float /*size*/, float damping, float decay,
                     float modDepth = 0.5f, float mix = 0.3f,
                     float preDelayMs = 0.0f) {
    decaySmoothed.setTargetValue(0.3f + decay * 0.58f);
    float cutoff = 18000.0f * std::pow(500.0f / 18000.0f, damping);
    dampingCutoff = cutoff;
    dampingSmoothed.setTargetValue(damping);
    modDepthSmoothed.setTargetValue(modDepth * 16.0f);
    mixSmoothed.setTargetValue(mix);
    float preDelaySamples = (preDelayMs / 1000.0f) * sr;
    preDelaySmoothed.setTargetValue(preDelaySamples);
  }

  void process(juce::dsp::ProcessContextReplacing<float> &context) {
    auto &block = context.getOutputBlock();
    int numSamples = (int)block.getNumSamples();

    for (int i = 0; i < numSamples; ++i) {
      float inL = block.getSample(0, i);
      float inR = block.getSample(1, i);

      float decay = decaySmoothed.getNextValue();
      float modDepth = modDepthSmoothed.getNextValue();
      float mix = mixSmoothed.getNextValue();
      float preDelay = preDelaySmoothed.getNextValue();

      float monoIn = (inL + inR) * 0.5f;
      monoIn = processPreDelay(monoIn, (int)preDelay);

      float x = diff1.processSample(monoIn, 0.75f);
      x = diff2.processSample(x, 0.75f);
      x = diff3.processSample(x, 0.625f);
      x = diff4.processSample(x, 0.625f);

      float feedL = x + lastR * decay;
      feedL = softClip(feedL);

      float tL =
          tankAP1L.processSample(feedL, 0.5f, tankAP1LBase, 0.10f, modDepth);
      tL = delayL1.processSample(tL);
      tL = processLowpassL(tL);
      tL = tankAP2L.processSample(tL * decay, 0.5f, tankAP2LBase, 0.07f,
                                  modDepth * 0.7f);
      tL = delayL2.processSample(tL);

      lastL = juce::jlimit(-1.0f, 1.0f, tL);

      float feedR = x + lastL * decay;
      feedR = softClip(feedR);

      float tR =
          tankAP1R.processSample(feedR, 0.5f, tankAP1RBase, 0.13f, modDepth);
      tR = delayR1.processSample(tR);
      tR = processLowpassR(tR);
      tR = tankAP2R.processSample(tR * decay, 0.5f, tankAP2RBase, 0.09f,
                                  modDepth * 0.7f);
      tR = delayR2.processSample(tR);

      lastR = juce::jlimit(-1.0f, 1.0f, tR);

      float wetL = lastR * 0.6f + lastL * 0.2f;
      float wetR = lastL * 0.6f + lastR * 0.2f;

      block.setSample(0, i, inL * (1.0f - mix) + wetL * mix);
      block.setSample(1, i, inR * (1.0f - mix) + wetR * mix);
    }
  }

  void reset() {
    diff1.reset();
    diff2.reset();
    diff3.reset();
    diff4.reset();
    tankAP1L.reset();
    tankAP1R.reset();
    tankAP2L.reset();
    tankAP2R.reset();
    delayL1.reset();
    delayL2.reset();
    delayR1.reset();
    delayR2.reset();
    if (!preDelayBuffer.empty())
      std::fill(preDelayBuffer.begin(), preDelayBuffer.end(), 0.0f);
    lastL = lastR = 0.0f;
  }

private:
  float processPreDelay(float input, int delaySamples) {
    if (preDelayBuffer.empty())
      return input;
    delaySamples = juce::jlimit(0, preDelayBufSize - 1, delaySamples);
    preDelayBuffer[(size_t)preDelayWrite] = input;
    int readPos =
        (preDelayWrite - delaySamples + preDelayBufSize) % preDelayBufSize;
    float out = preDelayBuffer[(size_t)readPos];
    preDelayWrite = (preDelayWrite + 1) % preDelayBufSize;
    return out;
  }

  float processLowpassL(float x) {
    float lpCoeff = 1.0f - std::exp(-juce::MathConstants<float>::twoPi *
                                    dampingCutoff / sr);
    lowpassStateL = lowpassStateL + lpCoeff * (x - lowpassStateL);
    return lowpassStateL;
  }

  float processLowpassR(float x) {
    float lpCoeff = 1.0f - std::exp(-juce::MathConstants<float>::twoPi *
                                    dampingCutoff / sr);
    lowpassStateR = lowpassStateR + lpCoeff * (x - lowpassStateR);
    return lowpassStateR;
  }

  inline float softClip(float x) { return std::tanh(x * 0.8f) * 1.25f; }

  float sr = 44100.0f;
  std::vector<float> preDelayBuffer;
  int preDelayBufSize = 0;
  int preDelayWrite = 0;
  AllPassDelay diff1, diff2, diff3, diff4;
  ModulatedAllPassDelay tankAP1L, tankAP1R, tankAP2L, tankAP2R;
  float tankAP1LBase = 0, tankAP1RBase = 0;
  float tankAP2LBase = 0, tankAP2RBase = 0;
  SimpleDelay delayL1, delayL2, delayR1, delayR2;
  float lowpassStateL = 0.0f, lowpassStateR = 0.0f;
  float dampingCutoff = 8000.0f;
  float lastL = 0.0f, lastR = 0.0f;
  juce::SmoothedValue<float> decaySmoothed;
  juce::SmoothedValue<float> dampingSmoothed;
  juce::SmoothedValue<float> modDepthSmoothed;
  juce::SmoothedValue<float> mixSmoothed;
  juce::SmoothedValue<float> preDelaySmoothed;
};

class SuperFilter {
public:
  void prepare(const juce::dsp::ProcessSpec &spec) {
    spec2x = spec;
    spec2x.sampleRate *= 2;
    filter.prepare(spec2x);
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    oversampling = std::make_unique<juce::dsp::Oversampling<float>>(
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
    oversampling->initProcessing(spec.maximumBlockSize);
  }
  void setCutoffFrequency(float freq) { filter.setCutoffFrequency(freq); }
  void setResonance(float res) { filter.setResonance(res); }
  void reset() {
    filter.reset();
    oversampling->reset();
  }
  void process(juce::dsp::ProcessContextReplacing<float> &context) {
    auto block2x = oversampling->processSamplesUp(context.getInputBlock());
    juce::dsp::ProcessContextReplacing<float> context2x(block2x);
    filter.process(context2x);
    oversampling->processSamplesDown(context.getOutputBlock());
  }

private:
  juce::dsp::StateVariableTPTFilter<float> filter;
  std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
  juce::dsp::ProcessSpec spec2x;
};
