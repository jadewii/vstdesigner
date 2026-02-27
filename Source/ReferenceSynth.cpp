#include "ReferenceSynth.h"

ReferenceSynth::ReferenceSynth() {}

void ReferenceSynth::prepareToPlay(int /*samplesPerBlockExpected*/,
                                   double sampleRate) {
  currentSampleRate = sampleRate;
  updateFrequency(arpNotes[0]);
  samplesUntilNextNote =
      (int)((60.0 / bpm) * (4.0 / noteResolution) * currentSampleRate);
}

void ReferenceSynth::releaseResources() {}

void ReferenceSynth::updateFrequency(float freq) {
  auto cyclesPerSample = (freq * (double)pitchMod) / currentSampleRate;
  phaseDelta = cyclesPerSample * 2.0 * juce::MathConstants<double>::pi;
}

void ReferenceSynth::setWaveform(Waveform newWaveform) {
  waveform = newWaveform;
}
void ReferenceSynth::setArpEnabled(bool shouldBeEnabled) {
  arpEnabled = shouldBeEnabled;
}
void ReferenceSynth::setPlaying(bool shouldPlay) {
  if (shouldPlay && !isPlaying) {
    isPlaying = true;
    isStopping = false;
  } else if (!shouldPlay && isPlaying) {
    isPlaying = false;
    isStopping = true;
  }
}

void ReferenceSynth::setParameterValue(const std::string &targetModule,
                                       const std::string &targetParam,
                                       float value) {
  std::cout << "ReferenceSynth received param change: " << targetModule
            << " -> " << targetParam << " = " << value << std::endl;

  juce::String mod(targetModule);
  juce::String param(targetParam);
  mod = mod.toLowerCase();
  param = param.toLowerCase();

  // Simple parameter mapping for the reference synth preview
  if (mod.contains("tape") || mod.contains("lofi")) {
    if (param.contains("wow") || param.contains("flutter")) {
      // Modulate pitch slightly (0.95 to 1.05 range)
      pitchMod = 1.0f + (value * 0.1f - 0.05f);
    }
  } else if (param.contains("volume") || param.contains("gain")) {
    // Generic volume mapping for non-module-specific controls
    previewParameterMod = value;
  }
}

void ReferenceSynth::getNextAudioBlock(
    const juce::AudioSourceChannelInfo &bufferToFill) {
  static int blockCounter = 0;
  if (blockCounter++ % 100 == 0) {
    std::cout << "ReferenceSynth: getNextAudioBlock (playing: "
              << (int)isPlaying << ", stopping: " << (int)isStopping
              << ", env: " << amplitudeEnv << ")" << std::endl;
  }

  if (!isPlaying && !isStopping) {
    bufferToFill.clearActiveBufferRegion();
    return;
  }

  auto *leftOut =
      bufferToFill.buffer->getWritePointer(0, bufferToFill.startSample);
  auto *rightOut =
      bufferToFill.buffer->getNumChannels() > 1
          ? bufferToFill.buffer->getWritePointer(1, bufferToFill.startSample)
          : nullptr;

  const int noteDurationSamples =
      (int)((60.0 / bpm) * (4.0 / noteResolution) * currentSampleRate);

  for (int sample = 0; sample < bufferToFill.numSamples; ++sample) {
    if (arpEnabled) {
      if (samplesUntilNextNote <= 0) {
        currentNoteIndex = (currentNoteIndex + 1) % 6;
        updateFrequency(arpNotes[currentNoteIndex]);
        samplesUntilNextNote = noteDurationSamples;
      }
      samplesUntilNextNote--;
    } else {
      updateFrequency(261.63f); // Fixed C4 if no arp
    }

    float currentSample = 0.0f;

    switch (waveform) {
    case Waveform::Sine:
      currentSample = (float)std::sin(currentPhase);
      break;
    case Waveform::Square:
      currentSample =
          currentPhase < juce::MathConstants<double>::pi ? 1.0f : -1.0f;
      break;
    case Waveform::Triangle:
      currentSample =
          (float)(1.0 -
                  std::abs((currentPhase / juce::MathConstants<double>::pi) -
                           1.0)) *
              2.0f -
          1.0f;
      break;
    case Waveform::Saw:
      currentSample =
          (float)(currentPhase / juce::MathConstants<double>::pi) - 1.0f;
      break;
    }

    // Envelope: simple decay for arp notes
    float env = 1.0f;
    if (arpEnabled) {
      int samplesSinceNoteStart = noteDurationSamples - samplesUntilNextNote;
      if (samplesSinceNoteStart < 441) { // 10ms attack
        env = samplesSinceNoteStart / 441.0f;
      } else {
        float progress =
            (float)samplesSinceNoteStart / (float)noteDurationSamples;
        env = 1.0f - progress;
      }
    }

    // Global amplitude envelope to prevent popping
    if (isPlaying) {
      amplitudeEnv = juce::jmin(1.0, amplitudeEnv + 0.005);
    } else if (isStopping) {
      amplitudeEnv = juce::jmax(0.0, amplitudeEnv - 0.005);
      if (amplitudeEnv <= 0.0)
        isStopping = false;
    }

    currentSample *=
        0.2f * env * (float)amplitudeEnv * previewParameterMod; // Volume

    leftOut[sample] = currentSample;
    if (rightOut != nullptr) {
      rightOut[sample] = currentSample;
    }

    currentPhase += phaseDelta;
    while (currentPhase >= 2.0 * juce::MathConstants<double>::pi) {
      currentPhase -= 2.0 * juce::MathConstants<double>::pi;
    }
  }
}

void ReferenceSynth::resetParameters() {
  previewParameterMod = 1.0f;
  pitchMod = 1.0f;
}
