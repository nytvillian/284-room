#pragma once
#include "PluginProcessor.h"
class Room284Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit Room284Editor(Room284Processor&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&) override;
private:
    void timerCallback() override { repaint(); }
    juce::Point<float> project(float x,float y,float z) const;
    juce::Rectangle<float> roomArea() const;
    Room284Processor& proc;
    juce::Slider widthSlider, gainSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAtt, gainAtt;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Room284Editor)
};
