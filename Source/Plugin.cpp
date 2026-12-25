#include <juce_audio_utils/juce_audio_utils.h>
#include "Dsp.h"

using APVTS = juce::AudioProcessorValueTreeState;

static APVTS::ParameterLayout makeParams()
{
    juce::NormalisableRange<float> ms (20.0f, 2000.0f, 1.0f);
    ms.setSkewForCentre (250.0f);
    return { std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "vibrato", 1 }, "Vibrato (ms)", ms, 500.0f),
             std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "noise", 1 }, "White noise (%)",
                 juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f) };
}

class LiminalProcessor : public juce::AudioProcessor
{
public:
    LiminalProcessor()
        : AudioProcessor (BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                           .withOutput ("Out", juce::AudioChannelSet::stereo())),
          params (*this, nullptr, "LIMINAL", makeParams()) {}

    float noiseGain() const
    {
        const float x = params.getRawParameterValue ("noise")->load() / 100.0f;
        return x * x;   // curva più naturale
    }
    double periodMs() const { return params.getRawParameterValue ("vibrato")->load(); }

    void prepareToPlay (double sr, int) override { dsp.prepare (sr, periodMs(), noiseGain()); }
    void releaseResources() override {}

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto out = l.getMainOutputChannelSet();
        return out == l.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        dsp.process (b.getArrayOfWritePointers(), juce::jmin (2, b.getNumChannels()),
                     b.getNumSamples(), periodMs(), noiseGain());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Liminal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& d) override
    {
        if (auto xml = params.copyState().createXml()) copyXmlToBinary (*xml, d);
    }
    void setStateInformation (const void* d, int n) override
    {
        if (auto xml = getXmlFromBinary (d, n)) params.replaceState (juce::ValueTree::fromXml (*xml));
    }

    APVTS params;
    LiminalDsp dsp;
};

// Manopole come quelle di un vecchio quadro elettrico
struct DialLook : juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float p,
                           float a0, float a1, juce::Slider&) override
    {
        auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (8);
        const float rad = juce::jmin (r.getWidth(), r.getHeight()) / 2;
        const auto c = r.getCentre();
        g.setColour (juce::Colour (0xff3b3418));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * i / 10.0f;
            g.drawLine ({ c.getPointOnCircumference (rad - 3, a), c.getPointOnCircumference (rad + 4, a) }, 1.5f);
        }
        const float k = rad - 9;
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - k + 3, c.y - k + 6, k * 2, k * 2);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeee6bd), c.x - k, c.y - k,
                                                 juce::Colour (0xff9c8f55), c.x + k, c.y + k, true));
        g.fillEllipse (c.x - k, c.y - k, k * 2, k * 2);
        const float a = a0 + p * (a1 - a0);
        g.setColour (juce::Colour (0xff221d0c));
        g.drawLine ({ c.getPointOnCircumference (k * 0.25f, a), c.getPointOnCircumference (k * 0.9f, a) }, 5.0f);
    }
};

class LiminalEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LiminalEditor (LiminalProcessor& p)
        : AudioProcessorEditor (p),
          vibratoAtt (p.params, "vibrato", vibrato),
          noiseAtt (p.params, "noise", noise)
    {
        for (auto* s : { &vibrato, &noise })
        {
            s->setLookAndFeel (&look);
            s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 100, 24);
            s->setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8dc8a));
            s->setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff221d0c));
            s->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible (*s);
        }
        vibrato.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " ms"; };
        noise.textFromValueFunction   = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
        vibrato.updateText();
        noise.updateText();
        setSize (520, 360);
        startTimerHz (20);
    }

    ~LiminalEditor() override
    {
        vibrato.setLookAndFeel (nullptr);
        noise.setLookAndFeel (nullptr);
    }

    void resized() override
    {
        vibrato.setBounds (70, 140, 150, 160);
        noise.setBounds (300, 140, 150, 160);
    }

    void paint (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();

        // carta da parati gialla
        g.fillAll (juce::Colour (0xffc2b250));
        for (int x = 0; x < getWidth(); x += 26)
        {
            g.setColour (juce::Colour (0xffb3a243));
            g.fillRect (x, 0, 10, getHeight());
            g.setColour (juce::Colour (0xff9f8f38));
            for (int y = 8; y < getHeight(); y += 22)
            {
                g.drawLine (x + 13.0f, (float) y, x + 18.0f, y + 6.0f);
                g.drawLine (x + 18.0f, y + 6.0f, x + 23.0f, (float) y);
            }
        }

        // controsoffitto e neon
        g.setColour (juce::Colour (0xffd8d0a2));
        g.fillRect (0.0f, 0.0f, w, 52.0f);
        g.setColour (juce::Colour (0xff9b946c));
        for (int x = 0; x < getWidth(); x += 65) g.drawVerticalLine (x, 0, 52);
        g.drawHorizontalLine (26, 0, w);
        g.drawHorizontalLine (52, 0, w);
        for (float x : { 66.0f, 326.0f })
        {
            g.setColour (juce::Colour (0xfffffde6).withAlpha (light * 0.25f));
            g.fillRect (x - 8, 0.0f, 146.0f, 36.0f);
            g.setColour (juce::Colour (0xfffffde6).withAlpha (light));
            g.fillRect (x, 2.0f, 130.0f, 23.0f);
        }

        // moquette umida
        g.setColour (juce::Colour (0xff75672c));
        g.fillRect (0.0f, h - 42, w, 42.0f);
        juce::Random rnd (7);
        for (int i = 0; i < 900; ++i)
        {
            g.setColour (rnd.nextBool() ? juce::Colour (0xff5b501f) : juce::Colour (0xff8d7e3c));
            g.fillRect (rnd.nextFloat() * w, h - 41 + rnd.nextFloat() * 40, 2.0f, 1.0f);
        }

        // penombra ai bordi e sfarfallio
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, w / 2, h / 2,
                                                 juce::Colours::black.withAlpha (0.5f), 0, h, true));
        g.fillRect (0, 52, getWidth(), getHeight() - 52);
        g.setColour (juce::Colours::black.withAlpha ((1.0f - light) * 0.2f));
        g.fillAll();

        const juce::String mono = juce::Font::getDefaultMonospacedFontName();
        g.setColour (juce::Colour (0xff221d0c));
        g.setFont (juce::Font (juce::FontOptions (mono, 44.0f, juce::Font::bold)));
        g.drawText ("liminal", 0, 68, getWidth(), 48, juce::Justification::centred);
        g.setFont (juce::Font (juce::FontOptions (mono, 17.0f, juce::Font::bold)));
        g.drawText ("vibrato", 70, 122, 150, 20, juce::Justification::centred);
        g.drawText ("white noise", 300, 122, 150, 20, juce::Justification::centred);
    }

private:
    void timerCallback() override
    {
        const float next = rnd.nextFloat() < 0.025f ? 0.45f + rnd.nextFloat() * 0.3f : 0.95f;
        if (next != light) { light = next; repaint(); }
    }

    DialLook look;
    juce::Slider vibrato, noise;
    APVTS::SliderAttachment vibratoAtt, noiseAtt;
    juce::Random rnd;
    float light = 0.95f;
};

juce::AudioProcessorEditor* LiminalProcessor::createEditor() { return new LiminalEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LiminalProcessor(); }
