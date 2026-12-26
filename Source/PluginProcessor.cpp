#include "PluginProcessor.h"
#include "PluginEditor.h"
static juce::AudioProcessorValueTreeState::ParameterLayout layout(){
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add=[&](const char*id,const char*name,float lo,float hi,float def){
        p.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi,0.001f),def));};
    add("x","Left / Right",-1,1,0); add("y","Down / Up",-1,1,0); add("z","Front / Back",-1,1,0);
    add("width","Width",0,2,1); add("gain","Output Gain",-24,12,0);
    return {p.begin(),p.end()};
}
Room284Processor::Room284Processor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                   .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"PARAMS",layout()) {}
bool Room284Processor::isBusesLayoutSupported(const BusesLayout&l) const {
    return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()==juce::AudioChannelSet::stereo();
}
void Room284Processor::prepareToPlay(double sr,int){ panner.prepare(sr); }
void Room284Processor::processBlock(juce::AudioBuffer<float>&buf,juce::MidiBuffer&){
    juce::ScopedNoDenormals noDenormals;
    panner.setParams(*apvts.getRawParameterValue("x"),*apvts.getRawParameterValue("y"),
                     *apvts.getRawParameterValue("z"),*apvts.getRawParameterValue("width"),
                     *apvts.getRawParameterValue("gain"));
    if(buf.getNumChannels()>=2)
        panner.processBlock(buf.getWritePointer(0),buf.getWritePointer(1),buf.getNumSamples());
}
juce::AudioProcessorEditor* Room284Processor::createEditor(){ return new Room284Editor(*this); }
void Room284Processor::getStateInformation(juce::MemoryBlock&d){
    if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d);
}
void Room284Processor::setStateInformation(const void*data,int size){
    if(auto xml=getXmlFromBinary(data,size)) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Room284Processor(); }
