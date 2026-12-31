#include "../Source/Processor.h"
#include "Routing.h"

int main() try {
    juce::ScopedJuceInitialiser_GUI init;
    Processor p;
    if (p.getChannelCountOfBus(true, 1) != 0)
        throw std::runtime_error("key enabled by default");
    testRouting(p, true);
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
    Processor standalone;
    juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
    if (standalone.supportsExternalKey() || standalone.getBus(true, 1)->enable(true))
        throw std::runtime_error("unexpected standalone auxiliary input");
    juce::MemoryBlock state;
    p.getStateInformation(state);
    standalone.setStateInformation(state.getData(), int(state.getSize()));
    if (*standalone.state.getRawParameterValue("scSource") != 0)
        throw std::runtime_error("Standalone must use INT");
    return 0;
} catch (const std::exception &ex) {
    std::cerr << ex.what() << '\n';
    return 1;
}
