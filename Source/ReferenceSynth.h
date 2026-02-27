#pragma once
#include <JuceHeader.h>

class ReferenceSynth : public juce::AudioSource {
public:
  ReferenceSynth();
  ~ReferenceSynth() override = default;

  void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
  void releaseResources() override;
  void
  getNextAudioBlock(const juce::AudioSourceChannelInfo &bufferToFill) override;

  enum class Waveform { Sine = 1, Square, Triangle, Saw };
  void setWaveform(Waveform newWaveform);
  void setArpEnabled(bool shouldBeEnabled);
  void setPlaying(bool shouldPlay);
  void setParameterValue(const std::string &targetModule,
                         const std::string &targetParam, float value);
  void resetParameters();

private:
  double currentSampleRate = 44100.0;
  double currentPhase = 0.0;
  double phaseDelta = 0.0;

  Waveform waveform = Waveform::Sine;
  bool arpEnabled = false;
  bool isPlaying = false;
  bool isStopping = false;
  double amplitudeEnv = 0.0;
  float previewParameterMod = 1.0f;
  float pitchMod = 1.0f;

  // Arp logic
  int currentNoteIndex = 0;
  int samplesUntilNextNote = 0;
  // C minor pentatonic notes (MIDI: 60, 63, 65, 67, 70, 72)
  const float arpNotes[6] = {261.63f, 311.13f, 349.23f,
                             392.00f, 466.16f, 523.25f};
  const double bpm = 120.0;
  const int noteResolution = 8; // 8th notes

  void updateFrequency(float freq);
};
