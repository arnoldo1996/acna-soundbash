#include "ColourProcessor.h"
#include "FXProcessor.h"
#include "GranularEngine.h"
#include "ModulationEngine.h"
#include "SpectralProcessor.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace
{
    int failures = 0;
    int checks = 0;

    void check (bool condition, const std::string& message)
    {
        ++checks;

        if (condition)
        {
            std::cout << "PASS  " << message << '\n';
        }
        else
        {
            ++failures;
            std::cout << "FAIL  " << message << '\n';
        }
    }

    void fillSine (juce::AudioBuffer<float>& buffer, double sampleRate, double frequency,
                   float amplitude = 0.4f, int startSample = 0, int length = -1)
    {
        const int end = length < 0 ? buffer.getNumSamples() : juce::jmin (buffer.getNumSamples(), startSample + length);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = startSample; i < end; ++i)
                buffer.setSample (ch, i, amplitude * (float) std::sin (juce::MathConstants<double>::twoPi
                                                                      * frequency * (double) i / sampleRate));
    }

    void addSine (juce::AudioBuffer<float>& buffer, double sampleRate, double frequency,
                  float amplitude)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.addSample (ch, i, amplitude * (float) std::sin (juce::MathConstants<double>::twoPi
                                                                       * frequency * (double) i / sampleRate));
    }

    void fillNoise (juce::AudioBuffer<float>& buffer, unsigned int seed)
    {
        juce::Random random ((juce::int64) seed);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample (ch, i, (random.nextFloat() * 2.0f - 1.0f) * 0.25f);
    }

    void processBlocks (soundbash::SpectralProcessor& processor,
                        juce::AudioBuffer<float>& buffer,
                        int blockSize)
    {
        for (int start = 0; start < buffer.getNumSamples(); start += blockSize)
        {
            const int blockLength = juce::jmin (blockSize, buffer.getNumSamples() - start);
            juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(),
                                            buffer.getNumChannels(),
                                            start,
                                            blockLength);
            processor.process (block);
        }
    }

    double rms (const juce::AudioBuffer<float>& buffer, int start, int length, int channel = 0)
    {
        if (length <= 0)
            return 0.0;

        double sum = 0.0;
        for (int i = 0; i < length; ++i)
        {
            const double value = buffer.getSample (channel, start + i);
            sum += value * value;
        }

        return std::sqrt (sum / (double) length);
    }

    bool allFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (ch, i)))
                    return false;

        return true;
    }

    double correlation (const juce::AudioBuffer<float>& first, int firstStart,
                        const juce::AudioBuffer<float>& second, int secondStart,
                        int length, int channel)
    {
        double sumXY = 0.0;
        double sumXX = 0.0;
        double sumYY = 0.0;

        for (int i = 0; i < length; ++i)
        {
            const double x = first.getSample (channel, firstStart + i);
            const double y = second.getSample (channel, secondStart + i);
            sumXY += x * y;
            sumXX += x * x;
            sumYY += y * y;
        }

        if (sumXX < 1.0e-20 || sumYY < 1.0e-20)
            return 0.0;

        return sumXY / std::sqrt (sumXX * sumYY);
    }

    double magnitudeAt (const juce::AudioBuffer<float>& buffer, int start, int length,
                        double sampleRate, double frequency, int channel = 0)
    {
        double real = 0.0;
        double imaginary = 0.0;

        for (int i = 0; i < length; ++i)
        {
            const double window = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi
                                                        * (double) i / (double) (length - 1));
            const double value = (double) buffer.getSample (channel, start + i) * window;
            const double phase = juce::MathConstants<double>::twoPi * frequency
                                 * (double) i / sampleRate;
            real += value * std::cos (phase);
            imaginary -= value * std::sin (phase);
        }

        return std::sqrt (real * real + imaginary * imaginary) / (double) length;
    }

    void testSpectralIdentity()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 96000;
        const int latency = soundbash::SpectralProcessor::latencySamples;

        juce::AudioBuffer<float> input (2, length);
        input.clear();
        fillSine (input, sampleRate, 220.0, 0.35f);
        addSine (input, sampleRate, 440.0, 0.15f);
        addSine (input, sampleRate, 880.0, 0.08f);

        juce::AudioBuffer<float> output (2, length);
        output.makeCopyOf (input);

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f);
        processBlocks (processor, output, blockSize);

        const int compareStart = latency + 100;
        const int compareLength = length - compareStart;
        const double correlationValue = correlation (output, compareStart,
                                                     input, compareStart - latency,
                                                     compareLength, 0);
        const double inputLevel = rms (input, compareStart - latency, compareLength);
        const double outputLevel = rms (output, compareStart, compareLength);
        const double ratio = outputLevel / juce::jmax (1.0e-9, inputLevel);

        check (allFinite (output), "spectral identity: output is finite");
        check (correlationValue > 0.97, "spectral identity: delay-aligned reconstruction correlates with input");
        check (ratio > 0.85 && ratio < 1.15, "spectral identity: reconstruction preserves level");
    }

    void testSampleRates()
    {
        for (double sampleRate : { 44100.0, 88200.0, 96000.0 })
        {
            constexpr int blockSize = 512;
            const int latency = soundbash::SpectralProcessor::latencySamples;
            const int length = (int) (sampleRate * 0.75);
            const int compareStart = latency + 2000;

            if (length <= compareStart + 1000)
                continue;

            juce::AudioBuffer<float> input (2, length);
            input.clear();
            fillSine (input, sampleRate, 220.0, 0.35f);

            juce::AudioBuffer<float> output (2, length);
            output.makeCopyOf (input);

            soundbash::SpectralProcessor processor;
            processor.prepare (sampleRate, 2, blockSize);
            processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                     0.0f, 0.5f, 0.0f, 2.0f, 1.0f);
            processBlocks (processor, output, blockSize);

            const double correlationValue = correlation (output, compareStart,
                                                         input, compareStart - latency,
                                                         length - compareStart, 0);

            check (allFinite (output) && correlationValue > 0.95,
                   "spectral identity at " + std::to_string ((int) sampleRate) + " Hz");
        }
    }

    void testFreeze()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int toneLength = 24000;
        constexpr int totalLength = 48000;

        juce::AudioBuffer<float> buffer (2, totalLength);
        buffer.clear();
        fillSine (buffer, sampleRate, 440.0, 0.4f, 0, toneLength);

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f);
        processBlocks (processor, buffer, blockSize);

        const int frozenStart = toneLength + 5000;
        const int frozenLength = totalLength - frozenStart - 2000;
        const double frozenLevel = rms (buffer, frozenStart, frozenLength);

        check (allFinite (buffer), "freeze: output is finite");
        check (frozenLevel > 1.0e-4, "freeze: spectral snapshot continues through silence");
    }

    void testHarmonicReconstruction()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 72000;

        juce::AudioBuffer<float> buffer (2, length);
        buffer.clear();
        fillSine (buffer, sampleRate, 55.0, 0.40f);
        addSine (buffer, sampleRate, 110.0, 0.24f);
        addSine (buffer, sampleRate, 165.0, 0.16f);
        addSine (buffer, sampleRate, 220.0, 0.12f);
        addSine (buffer, sampleRate, 275.0, 0.08f);

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.9f, -2.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f);
        processBlocks (processor, buffer, blockSize);

        const int start = soundbash::SpectralProcessor::latencySamples + 5000;
        const double level = rms (buffer, start, length - start);

        check (allFinite (buffer), "harmonic reconstruction: output is finite");
        check (level > 1.0e-4 && level < 2.0, "harmonic reconstruction: output level is bounded");
    }

    void testFormantDesigner()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 72000;

        juce::AudioBuffer<float> buffer (2, length);
        fillNoise (buffer, 1471u);

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (0.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.9f, 0.65f, -7.0f, 4.5f, 1.0f);
        processBlocks (processor, buffer, blockSize);

        const int start = soundbash::SpectralProcessor::latencySamples + 5000;
        const double level = rms (buffer, start, length - start);

        check (allFinite (buffer), "formant designer: output is finite");
        check (level > 1.0e-4 && level < 2.0, "formant designer: output level is bounded");
    }

    void testFrequencyShift()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 96000;

        juce::AudioBuffer<float> buffer (2, length);
        buffer.clear();
        fillSine (buffer, sampleRate, 440.0, 0.4f);

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (0.0f, 0.0f, 0.0f, 100.0f, 0.0f, 0.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f);
        processBlocks (processor, buffer, blockSize);

        const int start = soundbash::SpectralProcessor::latencySamples + 8000;
        const int analysisLength = 16384;
        const double original = magnitudeAt (buffer, start, analysisLength, sampleRate, 440.0);
        const double shifted = magnitudeAt (buffer, start, analysisLength, sampleRate, 540.0);

        check (allFinite (buffer), "partial shift: output is finite");
        check (shifted > original * 3.0, "partial shift: energy moves from 440 Hz to 540 Hz");
    }

    void testColourExciter()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int length = 48000;

        juce::AudioBuffer<float> input (2, length);
        input.clear();
        fillSine (input, sampleRate, 3000.0, 0.35f);

        juce::AudioBuffer<float> output (2, length);
        output.makeCopyOf (input);

        soundbash::ColourProcessor processor;
        processor.prepare (sampleRate, 2, 512);
        processor.setParameters (8.0f, 0.5f, 0.8f, 0.7f, 1.0f);
        processor.process (output);

        const int start = 4000;
        const int analysisLength = 16384;
        const double inputThirdHarmonic = magnitudeAt (input, start, analysisLength, sampleRate, 9000.0);
        const double outputThirdHarmonic = magnitudeAt (output, start, analysisLength, sampleRate, 9000.0);
        const double level = rms (output, start, length - start);

        check (allFinite (output), "colour exciter: output is finite");
        check (level > 1.0e-4 && level < 2.0, "colour exciter: output level is bounded");
        check (outputThirdHarmonic > inputThirdHarmonic * 2.0,
               "colour exciter: generates high-band harmonic content");
    }

    void testSpectralGate()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 48000;

        juce::AudioBuffer<float> buffer (2, length);
        buffer.clear();
        fillSine (buffer, sampleRate, 220.0, 0.40f);
        juce::Random random (0x9e1d);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < length; ++i)
                buffer.addSample (ch, i, 0.03f * (random.nextFloat() * 2.0f - 1.0f));

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f, 0.90f);
        processBlocks (processor, buffer, blockSize);

        const int start = soundbash::SpectralProcessor::latencySamples + 3000;

        check (allFinite (buffer), "spectral gate: output is finite");
        check (rms (buffer, start, length - start) > 1.0e-4,
               "spectral gate: preserves the tone");
    }

    void testColourOversampling()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int length = 24000;

        soundbash::ColourProcessor processor;
        processor.prepare (sampleRate, 2, 512);
        processor.setOversamplingFactor (2);
        processor.setParameters (8.0f, 0.4f, 0.6f, 0.6f, 1.0f);

        juce::AudioBuffer<float> buffer (2, length);
        fillSine (buffer, sampleRate, 3000.0, 0.30f);

        for (int start = 0; start < length; start += 512)
        {
            const int blockLength = juce::jmin (512, length - start);
            juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(), 2, start, blockLength);
            processor.process (block);
        }

        check (allFinite (buffer), "colour oversampling: 2x output is finite");
        check (processor.getOversamplingLatency() > 0,
               "colour oversampling: 2x reports latency");

        processor.setOversamplingFactor (4);
        juce::AudioBuffer<float> buffer4 (2, length);
        fillSine (buffer4, sampleRate, 3000.0, 0.30f);

        for (int start = 0; start < length; start += 512)
        {
            const int blockLength = juce::jmin (512, length - start);
            juce::AudioBuffer<float> block (buffer4.getArrayOfWritePointers(), 2, start, blockLength);
            processor.process (block);
        }

        check (allFinite (buffer4), "colour oversampling: 4x output is finite");

        processor.setOversamplingFactor (1);
        check (processor.getOversamplingLatency() == 0,
               "colour oversampling: off reports zero latency");
    }

    void processFXBlocks (soundbash::FXProcessor& processor,
                          juce::AudioBuffer<float>& buffer,
                          double bpm,
                          int blockSize = 512)
    {
        for (int start = 0; start < buffer.getNumSamples(); start += blockSize)
        {
            const int length = juce::jmin (blockSize, buffer.getNumSamples() - start);
            juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(),
                                            buffer.getNumChannels(),
                                            start,
                                            length);
            processor.process (block, bpm);
        }
    }

    void testFX()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int length = 48000;

        soundbash::FXProcessor delay;
        delay.prepare (sampleRate, 512, 2);
        delay.setParameters (100.0f, 0.30f, 0.50f, false, 0,
                             0.40f, 0.30f, 0.0f,
                             0.50f, 0.50f, 0.0f,
                             1.0f, 0.0f,
                             true, false, false);

        juce::AudioBuffer<float> warmup (2, 24000);
        warmup.clear();
        processFXBlocks (delay, warmup, 120.0);

        juce::AudioBuffer<float> impulse (2, length);
        impulse.clear();
        impulse.setSample (0, 0, 0.8f);
        impulse.setSample (1, 0, 0.8f);
        processFXBlocks (delay, impulse, 120.0);

        float echoPeak = 0.0f;
        for (int i = 4600; i < 5100; ++i)
            echoPeak = juce::jmax (echoPeak, std::abs (impulse.getSample (0, i)));

        check (allFinite (impulse), "FX delay: output is finite");
        check (echoPeak > 0.10f, "FX delay: produces a 100 ms echo");

        soundbash::FXProcessor widthProcessor;
        widthProcessor.prepare (sampleRate, 512, 2);
        widthProcessor.setParameters (250.0f, 0.30f, 0.0f, false, 0,
                                      0.40f, 0.30f, 0.0f,
                                      0.50f, 0.50f, 0.0f,
                                      0.0f, 0.0f,
                                      false, false, false);

        juce::AudioBuffer<float> side (2, length);
        side.clear();

        for (int i = 0; i < length; ++i)
        {
            side.setSample (0, i, 0.25f);
            side.setSample (1, i, -0.25f);
        }

        processFXBlocks (widthProcessor, side, 120.0);
        check (rms (side, length / 2, length / 2) < 0.01,
               "FX stereo: width 0 collapses a side-only signal");

        soundbash::FXProcessor space;
        space.prepare (sampleRate, 512, 2);
        space.setParameters (250.0f, 0.30f, 0.0f, false, 0,
                             0.50f, 0.40f, 0.50f,
                             0.60f, 0.40f, 0.50f,
                             1.0f, 0.0f,
                             false, true, true);

        juce::AudioBuffer<float> sine (2, length);
        sine.clear();
        fillSine (sine, sampleRate, 220.0, 0.30f);
        processFXBlocks (space, sine, 120.0);

        check (allFinite (sine), "FX chorus/reverb: output is finite");
        check (rms (sine, 4000, length - 8000) > 1.0e-4,
               "FX chorus/reverb: produces audio");
    }

    void testFXModules()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int length = 24000;

        // Chain order round-trip and scrambling.
        soundbash::FXProcessor ordered;
        ordered.prepare (sampleRate, 512, 2);
        const std::array<int, 6> order { 3, 0, 5, 1, 2, 4 };
        ordered.setOrder (order);
        check (ordered.getOrder() == order, "FX chain: order round-trips");

        ordered.setParameters (250.0f, 0.35f, 0.25f, false, 0,
                               0.40f, 0.35f, 0.20f,
                               0.50f, 0.50f, 0.20f,
                               1.0f, 0.0f,
                               true, true, true,
                               0.40f, 0.65f, 0.25f, 0.35f, true,
                               8.0f, 3, 0.30f, true,
                               0, 1600.0f, 1.2f, 0.60f, true);

        juce::AudioBuffer<float> reordered (2, length);
        fillSine (reordered, sampleRate, 220.0, 0.30f);
        processFXBlocks (ordered, reordered, 120.0);
        check (allFinite (reordered), "FX chain: reordered chain is finite");
        check (rms (reordered, 4000, length - 8000) > 1.0e-4,
               "FX chain: reordered chain produces audio");

        // Phaser.
        soundbash::FXProcessor phaser;
        phaser.prepare (sampleRate, 512, 2);
        phaser.setParameters (250.0f, 0.0f, 0.0f, false, 0,
                              0.40f, 0.0f, 0.0f,
                              0.50f, 0.50f, 0.0f,
                              1.0f, 0.0f,
                              false, false, false,
                              0.50f, 0.85f, 0.30f, 1.0f, true,
                              8.0f, 4, 0.0f, false,
                              0, 1200.0f, 1.0f, 0.0f, false);

        juce::AudioBuffer<float> phaserBuffer (2, length);
        fillSine (phaserBuffer, sampleRate, 440.0, 0.30f);
        processFXBlocks (phaser, phaserBuffer, 120.0);
        check (allFinite (phaserBuffer), "FX phaser: output is finite");
        check (rms (phaserBuffer, 4000, length - 8000) > 1.0e-4,
               "FX phaser: produces audio");

        // Crusher.
        soundbash::FXProcessor crusher;
        crusher.prepare (sampleRate, 512, 2);
        crusher.setParameters (250.0f, 0.0f, 0.0f, false, 0,
                               0.40f, 0.0f, 0.0f,
                               0.50f, 0.50f, 0.0f,
                               1.0f, 0.0f,
                               false, false, false,
                               0.25f, 0.0f, 0.0f, 0.0f, false,
                               2.0f, 8, 1.0f, true,
                               0, 1200.0f, 1.0f, 0.0f, false);

        juce::AudioBuffer<float> crusherBuffer (2, length);
        fillSine (crusherBuffer, sampleRate, 220.0, 0.30f);
        processFXBlocks (crusher, crusherBuffer, 120.0);
        check (allFinite (crusherBuffer), "FX crusher: output is finite");
        check (rms (crusherBuffer, 4000, length - 8000) > 1.0e-4,
               "FX crusher: produces audio");

        // Filter attenuation.
        soundbash::FXProcessor lowpass;
        lowpass.prepare (sampleRate, 512, 2);
        lowpass.setParameters (250.0f, 0.0f, 0.0f, false, 0,
                               0.40f, 0.0f, 0.0f,
                               0.50f, 0.50f, 0.0f,
                               1.0f, 0.0f,
                               false, false, false,
                               0.25f, 0.0f, 0.0f, 0.0f, false,
                               8.0f, 4, 0.0f, false,
                               0, 400.0f, 1.0f, 1.0f, true);

        juce::AudioBuffer<float> filtered (2, length);
        fillSine (filtered, sampleRate, 5000.0, 0.30f);
        processFXBlocks (lowpass, filtered, 120.0);
        const double filteredLevel = rms (filtered, 4000, length - 8000);

        check (allFinite (filtered), "FX filter: output is finite");
        check (filteredLevel < 0.06, "FX filter: low-pass attenuates high frequencies");
    }

    void testModulation()
    {
        using Mod = soundbash::ModulationEngine;

        Mod mod;
        mod.prepare (48000.0);

        Mod::Parameters params;
        params.lfo[0] = { 1.0f, 0, 1.0f, 0.0f, false, 2 };
        params.envelopes[0] = { 1.0f, 1.0f, 0.5f, 100.0f };
        params.enabled.fill (false);
        params.enabled[Mod::lfo1] = true;
        params.enabled[Mod::env1] = true;
        params.slots[0] = { Mod::lfo1, Mod::morph, 1.0f };
        mod.setParameters (params);
        mod.reset();

        mod.update (12000, 120.0); // quarter of a 1 Hz cycle

        check (std::isfinite (mod.getSourceValue (Mod::lfo1)),
               "modulation: LFO output is finite");
        check (mod.getSourceValue (Mod::lfo1) > 0.9f,
               "modulation: LFO reaches its positive quarter-cycle");
        check (std::abs (mod.getModulationOffset (Mod::morph)
                         - mod.getSourceValue (Mod::lfo1)) < 0.01f,
               "modulation: matrix routes LFO 1 to Spectral Morph");

        mod.noteOn (60, 1.0f);
        for (int i = 0; i < 20; ++i)
            mod.update (512, 120.0);

        check (mod.getSourceValue (Mod::env1) > 0.4f
               && mod.getSourceValue (Mod::env1) < 0.6f,
               "modulation: envelope reaches sustain");

        mod.noteOff (60);
        for (int i = 0; i < 20; ++i)
            mod.update (512, 120.0);

        check (mod.getSourceValue (Mod::env1) < 0.1f,
               "modulation: envelope releases");

        Mod stepMod;
        stepMod.prepare (48000.0);

        Mod::Parameters stepParams;
        stepParams.enabled.fill (false);
        stepParams.enabled[Mod::step1] = true;
        stepParams.step.rate = 2;
        stepParams.step.gate = 1.0f;
        stepParams.step.values.fill (0.8f);
        stepMod.setParameters (stepParams);
        stepMod.reset();
        stepMod.update (6000, 120.0); // one 1/16 step at 120 BPM

        check (stepMod.getCurrentStep() >= 1, "modulation: step sequencer advances");
        check (std::abs (stepMod.getSourceValue (Mod::step1)) > 0.1f,
               "modulation: step sequencer produces a source value");
    }

    void testGranularPlayback()
    {        constexpr double sampleRate = 48000.0;
        constexpr int length = 48000;

        juce::AudioBuffer<float> sample (2, length);
        sample.clear();
        fillSine (sample, sampleRate, 220.0, 0.5f);

        auto sharedSample = std::make_shared<juce::AudioBuffer<float>> (std::move (sample));

        soundbash::GranularEngine engine;
        engine.prepare (sampleRate, 512, 2);
        engine.setSample (sharedSample, sampleRate);
        engine.setParameters (50.0f, 20.0f, 0.10f, 0.0f, 0.0f, 0.0f, 1.0f);
        engine.noteOn (60, 1.0f);

        juce::AudioBuffer<float> output (2, length);
        output.clear();
        engine.process (output);

        const double level = rms (output, 4000, length - 8000);

        check (allFinite (output), "granular playback: output is finite");
        check (level > 1.0e-4, "granular playback: MIDI note starts sample playback");

        engine.noteOff (60);
        engine.allNotesOff();
    }
    void testFftSizes()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int length = 24000;
        const int sizes[] = { 512, 1024, 2048, 4096 };

        for (int size : sizes)
        {
            soundbash::SpectralProcessor processor;
            processor.prepare (sampleRate, 2, 512);
            processor.setFftSize (size);

            check (processor.getFftSize() == size,
                   "FFT size " + std::to_string (size) + ": applied");
            check (processor.getLatencySamples() == size - 1,
                   "FFT size " + std::to_string (size) + ": latency follows size");

            juce::AudioBuffer<float> buffer (2, length);
            fillSine (buffer, sampleRate, 440.0, 0.35f);

            processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                     0.0f, 0.5f, 0.0f, 2.0f, 1.0f, 0.0f,
                                     0.5f, 0.5f, 0.0f);
            processBlocks (processor, buffer, 512);

            const int start = processor.getLatencySamples() + 4000;

            check (allFinite (buffer), "FFT size " + std::to_string (size) + ": output is finite");
            check (rms (buffer, start, length - start) > 1.0e-3,
                   "FFT size " + std::to_string (size) + ": reconstructs audio");
        }
    }

    void testSpectralVector()
    {
        constexpr double sampleRate = 48000.0;
        constexpr int blockSize = 512;
        constexpr int length = 48000;

        soundbash::SpectralProcessor processor;
        processor.prepare (sampleRate, 2, blockSize);
        processor.setFftSize (2048);
        processor.setParameters (0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.0f, 0.5f, 0.0f, 2.0f, 1.0f, 0.0f,
                                 0.5f, 0.5f, 0.0f);

        juce::AudioBuffer<float> tone440 (2, length);
        fillSine (tone440, sampleRate, 440.0, 0.35f);
        processBlocks (processor, tone440, blockSize);

        processor.requestSnapshotCapture (0);
        juce::AudioBuffer<float> captureBlock (2, 4096);
        fillSine (captureBlock, sampleRate, 440.0, 0.35f, 0, 4096);
        processBlocks (processor, captureBlock, blockSize);

        check (processor.hasSnapshot (0), "spectral vector: captures slot A");

        float bandEnergy = 0.0f;

        for (int band = 48; band <= 66; ++band)
            bandEnergy += processor.getSnapshotBand (0, band);

        check (bandEnergy > 1.0e-5f, "spectral vector: slot A stores the 440 Hz region");

        juce::AudioBuffer<float> tone880 (2, length);
        fillSine (tone880, sampleRate, 880.0, 0.35f);
        processBlocks (processor, tone880, blockSize);

        processor.requestSnapshotCapture (1);
        processBlocks (processor, tone880, blockSize);

        check (processor.hasSnapshot (1), "spectral vector: captures slot B");

        juce::MemoryBlock snapshotState;
        processor.getSnapshotData (snapshotState);
        check (snapshotState.getSize() > 0, "spectral vector: serialises snapshots");

        processor.clearSnapshot (0);
        check (! processor.hasSnapshot (0), "spectral vector: clears a slot");

        check (processor.setSnapshotData (snapshotState), "spectral vector: restores snapshots");
        check (processor.hasSnapshot (0) && processor.hasSnapshot (1),
               "spectral vector: restored slots are valid");

        juce::AudioBuffer<float> morphed (2, length);
        fillSine (morphed, sampleRate, 660.0, 0.30f);
        processor.setParameters (0.0f, 0.10f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                 0.35f, 0.5f, 0.0f, 2.0f, 1.0f, 0.0f,
                                 0.9f, 0.2f, 0.5f);
        processBlocks (processor, morphed, blockSize);

        check (allFinite (morphed), "spectral vector: morph output is finite");
        check (rms (morphed, 4000, length - 8000) > 1.0e-4,
               "spectral vector: morph produces audio");
    }
}

int main()
{
    std::cout << "SOUNDBASH DSP tests\n";
    std::cout << "-------------------\n";

    testSpectralIdentity();
    testSampleRates();
    testFreeze();
    testHarmonicReconstruction();
    testFormantDesigner();
    testSpectralGate();
    testFftSizes();
    testSpectralVector();
    testFrequencyShift();
    testColourExciter();
    testColourOversampling();
    testFX();
    testFXModules();
    testModulation();
    testGranularPlayback();

    std::cout << "-------------------\n";
    std::cout << checks - failures << " / " << checks << " checks passed\n";

    if (failures > 0)
    {
        std::cout << failures << " FAILURE(S)\n";
        return 1;
    }

    std::cout << "All DSP tests passed.\n";
    return 0;
}
