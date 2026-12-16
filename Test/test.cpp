#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
static void synth(juce::AudioBuffer<float>& b,double& ph,double f0,double sr,float amp,juce::Random& rnd,bool sibil){
  for(int i=0;i<b.getNumSamples();++i){ double v=0; for(int h=1;h<=12;++h) v+=std::sin(ph*h)/h; ph+=2*M_PI*f0/sr;
    float s=(float)v*amp*.35f+rnd.nextFloat()*.002f-.001f; if(sibil) s+=(rnd.nextFloat()-.5f)*amp*.6f;
    for(int c=0;c<2;++c) b.setSample(c,i,s); } }
static void snap(juce::Component& c,int w,int h,const char* path){ c.setBounds(0,0,w,h);
  juce::Image img(juce::Image::ARGB,w,h,true); juce::Graphics g(img); g.fillAll(UI::bg1); c.paintEntireComponent(g,true);
  juce::File f(path); f.deleteFile(); juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img,os); }
int main(){ setvbuf(stdout,nullptr,_IONBF,0); puts("start");
  juce::ScopedJuceInitialiser_GUI init; VFProcessor p; p.setPlayConfigDetails(2,2,48000,512); p.prepareToPlay(48000,512);
  juce::Random rnd(1); double ph=0; int bad=0;
  for(int pi=0;pi<(int)presets().size();++pi){ p.applyPreset(pi); float pk=0; double e=0; long n=0;
    for(int blk=0;blk<200;++blk){ juce::AudioBuffer<float> b(2,512); synth(b,ph,180+pi*5,48000,(blk%50<30)?.6f:.02f,rnd,blk%7==0); juce::MidiBuffer m; p.processBlock(b,m);
      for(int i=0;i<512;++i) for(int c=0;c<2;++c){ float v=b.getSample(c,i); if(!std::isfinite(v)) ++bad; pk=std::max(pk,std::abs(v)); e+=v*v; ++n; } }
    printf("%-22s peak %.3f rms %.1f dB GR %.1f\n",presets()[(size_t)pi].name,pk,10*std::log10(e/n+1e-12),p.grDb.load()); }
  printf("NaN/inf samples: %d\n",bad);
  // doctor
  p.applyPreset(0); p.startAnalysis(); ph=0; int blk=0; while(!p.resultReady.load()&&blk<4000){ juce::AudioBuffer<float> b(2,512); synth(b,ph,220,48000,(blk%80<55)?.5f:.003f,rnd,false); juce::MidiBuffer m; p.processBlock(b,m); ++blk; }
  auto a=p.result; auto r=VFProcessor::makeRec(a); printf("Doctor: ready=%d f0=%.1f cent=%.0f sib=%.3f mud=%.3f dyn=%.1f noise=%.1f -> preset %s\n",(int)p.resultReady.load(),a.f0,a.cent,a.sib,a.mud,a.dyn,a.noise,presets()[(size_t)r.preset].name);
  for(auto& s: r.verdict) printf("  %s\n",s.toRawUTF8());
  // sidechain / rider
  juce::AudioProcessor::BusesLayout l=p.getBusesLayout(); l.inputBuses.getReference(1)=juce::AudioChannelSet::stereo(); printf("sidechain layout ok: %d\n",(int)p.setBusesLayout(l));
  p.prepareToPlay(48000,512); p.setParam(iRider,1.f); p.setParam(iOver,3.f); float first=0,last=0;
  for(int k=0;k<400;++k){ juce::AudioBuffer<float> b(4,512); b.clear(); synth(b,ph,200,48000,.05f,rnd,false);
    for(int i=0;i<512;++i){ float bs=.5f*std::sin((float)(k*512+i)*.05f); b.setSample(2,i,bs); b.setSample(3,i,bs); }
    juce::MidiBuffer m; p.processBlock(b,m); if(k==5) first=p.outDb.load(); last=p.outDb.load(); }
  printf("sideActive=%d out first %.1f dB last %.1f dB (rider should lift quiet vocal)\n",(int)p.sideActive.load(),first,last);
  // screenshots
  p.applyPreset(1); p.setParam(iRider,1.f);
  puts("mix"); { MixPage pg(p); puts("mix built"); snap(pg,960,530,"/home/claude/ui_mix.png"); }
  puts("calc"); { CalcPage pg(p); puts("calc built"); snap(pg,960,530,"/home/claude/ui_calc.png"); }
  puts("doc"); { DoctorPage pg(p); pg.a=a; pg.rec=r; pg.has=true; pg.ring=1; pg.apply.setVisible(true); snap(pg,960,530,"/home/claude/ui_doc.png"); }
  puts("help"); { HelpPage pg; snap(pg,960,530,"/home/claude/ui_help.png"); }
  puts("presets"); { PresetsPage pg(p); puts("presets built"); snap(pg,960,530,"/home/claude/ui_presets.png"); }
  puts("editor"); { std::unique_ptr<juce::AudioProcessorEditor> ed(p.createEditor()); puts("editor built"); snap(*ed,1000,700,"/home/claude/ui_main.png"); }
  printf("done\n"); return 0; }
