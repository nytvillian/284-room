#include "PluginEditor.h"
static const juce::Colour bg{0xff0b1512}, gold{0xfff2c14e}, mint{0xff78dcb4}, cream{0xffe8f3ec};
Room284Editor::Room284Editor(Room284Processor&p):AudioProcessorEditor(&p),proc(p){
    setSize(720,520);
    for(auto*s:{&widthSlider,&gainSlider}){ s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::TextBoxRight,false,60,20);
        s->setColour(juce::Slider::thumbColourId,gold); addAndMakeVisible(s); }
    widthAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,"width",widthSlider);
    gainAtt=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,"gain",gainSlider);
    startTimerHz(30);
}
juce::Rectangle<float> Room284Editor::roomArea() const { return getLocalBounds().toFloat().reduced(30).withTrimmedTop(50).withTrimmedBottom(90); }
juce::Point<float> Room284Editor::project(float x,float y,float z) const {
    auto r=roomArea(); float s=1.0f/(1.0f+z*0.35f);
    return { r.getCentreX()+x*r.getWidth()*0.42f*s,
             r.getCentreY()-y*r.getHeight()*0.38f*s - z*r.getHeight()*0.10f*s };
}
void Room284Editor::paint(juce::Graphics&g){
    g.fillAll(bg);
    g.setColour(cream); g.setFont(juce::Font(26.0f,juce::Font::bold));
    g.drawText("284 ROOM",30,14,300,32,juce::Justification::centredLeft);
    g.setColour(gold); g.setFont(13.0f);
    g.drawText("nytvillian - 3D room panner",430,20,260,24,juce::Justification::centredRight);
    // room wireframe
    const float c[8][3]={{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1},{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1}};
    const int e[12][2]={{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},{6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
    g.setColour(mint.withAlpha(0.35f));
    for(auto&edge:e) g.drawLine({project(c[edge[0]][0],c[edge[0]][1],c[edge[0]][2]),
                                 project(c[edge[1]][0],c[edge[1]][1],c[edge[1]][2])},1.5f);
    g.setColour(cream.withAlpha(0.65f)); g.setFont(12.0f);
    auto r=roomArea();
    g.drawText("BACK WALL",r.getCentreX()-50,r.getY()-4,100,16,juce::Justification::centred);
    g.drawText("FRONT / LISTENER",r.getCentreX()-70,r.getBottom()-14,140,16,juce::Justification::centred);
    g.drawText("L",r.getX()-18,r.getCentreY()-8,16,16,juce::Justification::centred);
    g.drawText("R",r.getRight()+4,r.getCentreY()-8,16,16,juce::Justification::centred);
    // orb
    float x=*proc.apvts.getRawParameterValue("x"), y=*proc.apvts.getRawParameterValue("y"), z=*proc.apvts.getRawParameterValue("z");
    auto o=project(x,y,z); float rad=22.0f/(1.0f+z*0.35f)+6;
    juce::ColourGradient grad(juce::Colours::white,o.x-rad*0.3f,o.y-rad*0.3f,gold,o.x+rad,o.y+rad,true);
    g.setGradientFill(grad); g.fillEllipse(o.x-rad,o.y-rad,rad*2,rad*2);
    g.setColour(gold.withAlpha(0.5f)); g.drawEllipse(o.x-rad-7,o.y-rad-7,(rad+7)*2,(rad+7)*2,1.5f);
    g.setColour(cream); g.setFont(14.0f);
    g.drawText(juce::String::formatted("X %.0f   Y %.0f   Z %.0f   (drag orb - scroll = front/back)",x*100,y*100,z*100),
               0,getHeight()-78,getWidth(),20,juce::Justification::centred);
    g.drawText("WIDTH",30,getHeight()-48,70,20,juce::Justification::centredLeft);
    g.drawText("GAIN",380,getHeight()-48,60,20,juce::Justification::centredLeft);
}
void Room284Editor::resized(){
    widthSlider.setBounds(100,getHeight()-50,240,24);
    gainSlider.setBounds(440,getHeight()-50,240,24);
}
static void setParam(juce::AudioProcessorValueTreeState&s,const char*id,float v){
    if(auto*p=s.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-1.0f,1.0f,v)));
}
void Room284Editor::mouseDrag(const juce::MouseEvent&e){
    auto r=roomArea(); float z=*proc.apvts.getRawParameterValue("z");
    float s=1.0f/(1.0f+z*0.35f);
    float x=(e.position.x-r.getCentreX())/(r.getWidth()*0.42f*s);
    float y=(r.getCentreY()-z*r.getHeight()*0.10f*s-e.position.y)/(r.getHeight()*0.38f*s);
    setParam(proc.apvts,"x",x); setParam(proc.apvts,"y",y);
}
void Room284Editor::mouseDown(const juce::MouseEvent&e){ mouseDrag(e); }
void Room284Editor::mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails&w){
    float z=*proc.apvts.getRawParameterValue("z");
    setParam(proc.apvts,"z",z-w.deltaY*0.6f);
}
