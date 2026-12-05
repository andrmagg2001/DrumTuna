#include "Parameters.h"

namespace drumtuna::plugin
{

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;

    // Settings for a tuning session, not for a mix: none of them is worth automating.
    const auto choice = AudioParameterChoiceAttributes().withAutomatable (false);
    const auto integer = AudioParameterIntAttributes().withAutomatable (false);

    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::drum, 1 }, "Drum",
                                                        StringArray { "Kick", "Snare", "Rack tom", "Floor tom" }, 2, choice));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::mode, 1 }, "Mode",
                                                        StringArray { "Strike", "Lugs" }, 0, choice));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ids::lugCount, 1 }, "Lugs", 3, 16, 6, integer));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ids::strikesPerLug, 1 }, "Strikes per lug", 1, 8, 2, integer));
    layout.add (std::make_unique<AudioParameterInt> (ParameterID { ids::average, 1 }, "Strikes to average", 1, 16, 4, integer));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::threshold, 1 }, "Strike threshold",
                                                       NormalisableRange<float> (6.0f, 36.0f, 1.0f), 18.0f,
                                                       AudioParameterFloatAttributes().withAutomatable (false).withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::input, 1 }, "Input",
                                                        StringArray { "Left + Right", "Left", "Right" }, 0, choice));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::slot, 1 }, "Drum in the kit",
                                                        StringArray { "Kick", "Snare", "Tom 1", "Tom 2", "Tom 3", "Floor 1", "Floor 2" },
                                                        2, choice));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::reference, 1 }, "Reference tom",
                                                        StringArray { "Tom 1", "Tom 2", "Tom 3", "Floor 1", "Floor 2" }, 0, choice));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::scheme, 1 }, "Tom intervals",
                                                        StringArray { "Fourths", "Major thirds", "Minor thirds", "Major chord",
                                                                      "Minor chord", "Fifths" },
                                                        0, choice));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::snap, 1 }, "Targets on notes", true,
                                                      AudioParameterBoolAttributes().withAutomatable (false)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::a4, 1 }, "Reference A4",
                                                       NormalisableRange<float> (415.0f, 466.0f, 0.1f), 440.0f,
                                                       AudioParameterFloatAttributes().withAutomatable (false).withLabel ("Hz")));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::notation, 1 }, "Note names",
                                                        StringArray { "C D E", "Do Re Mi" }, 0, choice));
    return layout;
}

} // namespace drumtuna::plugin
