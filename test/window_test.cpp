// Window check (Linux, needs a display such as Xvfb): opens the real window, uses the preset menu several times in a row,
// then picks every factory preset and compares every fader and knob with the plugin's settings. Exit code 0 = pass.
// The 2.0.0 menu opened once and never again, because its list never told the ComboBox it had closed.
#include <map>
#include <sstream>
#include <juce_audio_utils/juce_audio_utils.h>
#define private public
#define protected public
#include "../Source/PluginEditor.h"
#undef private
#undef protected
#include <dlfcn.h>
static int fails=0; static int xerr(void*,void*){return 0;}
static void run(int ms){ juce::MessageManager::getInstance()->runDispatchLoopUntil(ms); }
static bool menuOpen(){ for(int i=0;i<juce::Desktop::getInstance().getNumComponents();++i){auto*c=juce::Desktop::getInstance().getComponent(i); if(c->isVisible()&&c->getName()=="menu") return true;} return false; }
static void click(juce::Component&c){ auto now=juce::Time::getCurrentTime(); auto src=juce::Desktop::getInstance().getMainMouseSource(); juce::MouseEvent e(src,{10.f,10.f},juce::ModifierKeys::leftButtonModifier,1.f,0,0,0,0,&c,&c,now,{10.f,10.f},now,1,false); c.mouseDown(e); c.mouseUp(e); }
int main(){ juce::ScopedJuceInitialiser_GUI gui; if(auto*h=dlopen("libX11.so.6",RTLD_NOW)) ((void*(*)(int(*)(void*,void*)))dlsym(h,"XSetErrorHandler"))(xerr); setvbuf(stdout,nullptr,_IOLBF,0); TormentProcessor p; p.prepareToPlay(48000,256);
 TormentEditor e(p); e.setVisible(true); e.addToDesktop(0); run(200); auto&P=e.panel;
 for(int k=0;k<4;++k){ juce::Desktop::setMousePosition({600,300}); run(50); click(P.presetBox); run(250); bool o=menuOpen(); printf("%s open menu, try %d\n",o?"ok  ":"FAIL",k+1); if(!o)++fails; 
   if(k==2) juce::PopupMenu::dismissAllActiveMenus(); else for(int i=0;i<juce::Desktop::getInstance().getNumComponents();++i){auto*c=juce::Desktop::getInstance().getComponent(i); if(c->getName()=="menu"){ c->exitModalState(k+3); } } run(250); printf("   now on %s\n",P.presetBox.getText().toRawUTF8()); }
 int bad=0; for(int i=0;i<p.getNumFactoryPresets();++i){ P.presetBox.setSelectedId(i+1,juce::sendNotificationSync); run(120);
  const char* lv[]={"droneLevel","pianoLevel","ghostLevel","symphonyLevel","organLevel","metalLevel","airLevel","whisperLevel","bellLevel","chainLevel","heartLevel"};
  juce::String s; for(size_t k=0;k<P.sounds.size();++k){ float v=(float)P.sounds[k].strip->fader.getValue(),w=p.apvts.getRawParameterValue(lv[k])->load(); if(std::abs(v-w)>.01){printf("FAIL fader %s %g vs %g\n",lv[k],v,w);++bad;} if(v>0) s<<P.sounds[k].title<<" "<<juce::roundToInt(v*100)<<"  "; }
  for(auto&k:P.knobs){ auto*pr=p.apvts.getParameter(k->slider.getComponentID()); float w=pr->convertFrom0to1(pr->getValue()); if(std::abs(k->slider.getValue()-w)>std::max(.02f,std::abs(w)*.01f)){printf("FAIL knob %s shows %g is %g\n",k->label.getText().toRawUTF8(),k->slider.getValue(),w);++bad;} }
  printf("%-22s card: %-15s faders: %s\n",p.getProgramName(i).toRawUTF8(),P.sounds[(size_t)P.selected].title.toRawUTF8(),s.toRawUTF8()); }
 printf("%d wrong values, %d menu failures\n",bad,fails); fflush(stdout); _Exit(bad+fails); }
