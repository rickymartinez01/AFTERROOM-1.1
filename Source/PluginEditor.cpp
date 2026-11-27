#include "PluginEditor.h"

AfterroomAudioProcessorEditor::AfterroomAudioProcessorEditor(AfterroomAudioProcessor& p)
    : AudioProcessorEditor(&p), audio(p)
{
    setSize(820, 560);

    title.setText("AFTERROOM", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(31.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffeee7dc));
    addAndMakeVisible(title);

    subtitle.setText("STUDIO SPACE  /  ROOM & CHAMBER PROCESSOR", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffb49a78));
    addAndMakeVisible(subtitle);

    mode.addItem("REVERB", 1);
    mode.addItem("RE-MIC", 2);
    space.addItem("TIGHT ROOM", 1);
    space.addItem("LIVE ROOM", 2);
    space.addItem("WOOD ROOM", 3);
    space.addItem("LARGE STUDIO", 4);
    addAndMakeVisible(mode);
    addAndMakeVisible(space);
    modeAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audio.parameters, "mode", mode);
    spaceAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audio.parameters, "space", space);

    // El orden importa: coincide con la distribución de resized()
    addKnob("SIZE", "size");
    addKnob("DECAY", "decay");
    addKnob("DAMPING", "damping");
    addKnob("DIFFUSION", "diffusion");
    addKnob("DISTANCE", "distance");
    addKnob("CLOSE", "close");
    addKnob("MID", "mid");
    addKnob("FAR", "far");
    addKnob("CHAMBER", "chamber");
    addKnob("CH. DECAY", "chamberdecay");
    addKnob("WIDTH", "width");
    addKnob("LOW", "low");
    addKnob("MID EQ", "midEq");
    addKnob("HIGH", "high");
    addKnob("COMP", "comp");
    addKnob("MIX", "mix");
    addKnob("INPUT", "input");
    addKnob("OUTPUT", "output");
}

void AfterroomAudioProcessorEditor::addKnob(const juce::String& name, const juce::String& paramId)
{
    auto k = std::make_unique<LabeledKnob>();

    auto& s = k->slider;
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 68, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffc18b54));
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff494039));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff1d4a7));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe9dfd1));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(s);

    k->label.setText(name, juce::dontSendNotification);
    k->label.setJustificationType(juce::Justification::centred);
    k->label.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    k->label.setColour(juce::Label::textColourId, juce::Colour(0xffc5b7a4));
    addAndMakeVisible(k->label);

    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audio.parameters, paramId, s);
    knobs.push_back(std::move(k));
}

void AfterroomAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171614));
    g.setColour(juce::Colour(0xff24211d)); g.fillRoundedRectangle(14, 14, 792, 532, 12);
    g.setColour(juce::Colour(0xff3b332b)); g.drawRoundedRectangle(14, 14, 792, 532, 12, 1.0f);
    g.setColour(juce::Colour(0xffb77d45)); g.fillRect(30, 77, 760, 1);
    g.setColour(juce::Colour(0xff302a24)); g.fillRoundedRectangle(30, 91, 760, 112, 7);
    g.setColour(juce::Colour(0xffc18b54));
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("ROOM ENGINE", 42, 98, 130, 16, juce::Justification::left);

    // Visualización esquemática de la sala
    g.setColour(juce::Colour(0xff594b3d)); g.drawRoundedRectangle(220, 119, 380, 65, 5, 1.2f);
    g.setColour(juce::Colour(0xffb77d45)); g.fillEllipse(395, 143, 15, 15);
    g.setColour(juce::Colour(0xffe0c39b)); g.fillEllipse(280, 136, 10, 10);
    g.setColour(juce::Colour(0xffc18b54)); g.fillEllipse(510, 132, 12, 12);
    g.setColour(juce::Colour(0xff9a8975)); g.drawText("SOURCE", 350, 163, 100, 14, juce::Justification::centred);

    g.setColour(juce::Colour(0xffb49a78));
    g.drawText("MIC POSITIONS  •  CLOSE / MID / FAR", 42, 215, 350, 18, juce::Justification::left);
    g.setColour(juce::Colour(0xff3b332b)); g.fillRoundedRectangle(30, 239, 760, 126, 7);
    g.setColour(juce::Colour(0xffb77d45)); g.drawText("CHAMBER & STEREO", 42, 246, 250, 16, juce::Justification::left);
    g.setColour(juce::Colour(0xff3b332b)); g.fillRoundedRectangle(30, 379, 760, 145, 7);
    g.setColour(juce::Colour(0xffb77d45)); g.drawText("STUDIO PROCESSING", 42, 386, 250, 16, juce::Justification::left);

    g.setColour(juce::Colour(0xff8c7965));
    g.setFont(juce::Font(juce::FontOptions(8.5f)));
    g.drawText("RYDER MUSIC  •  ORIGINAL ROOM ALGORITHM  •  V 0.1.1", 42, 529, 500, 12, juce::Justification::left);
}

void AfterroomAudioProcessorEditor::resized()
{
    title.setBounds(34, 24, 330, 42);
    subtitle.setBounds(36, 61, 400, 14);
    mode.setBounds(610, 31, 85, 27);
    space.setBounds(700, 31, 90, 27);

    constexpr int w = 82, h = 86;
    for (int i = 0; i < (int) knobs.size(); ++i)
    {
        int x = 0, y = 0;
        if (i < 5)        { x = 40 + i * 145;         y = 111; }
        else if (i < 11) { x = 43 + (i - 5) * 122;   y = 266; }
        else             { x = 43 + (i - 11) * 105;  y = 405; }

        auto& k = *knobs[(size_t) i];
        k.slider.setBounds(x, y, w, h);
        k.label.setBounds(x, y - 13, w, 13);
    }
}
