#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout(){
  juce::AudioProcessorValueTreeState::ParameterLayout L;
  for(auto& d: pdefs()){
    juce::NormalisableRange<float> r(d.mn,d.mx,std::strcmp(d.id,"delNote")==0?1.f:0.f,d.skew);
    L.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{d.id,1},U(d.name),r,d.def));
  }
  return L;
}
static inline float dB2l(float d){ return std::pow(10.f,d*.05f); }
static inline float l2dB(float l){ return 20.f*std::log10(std::max(l,1e-6f)); }

VFProcessor::VFProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                   .withOutput("Output",juce::AudioChannelSet::stereo(),true)
                                   .withInput("Sidechain",juce::AudioChannelSet::stereo(),false)),
   apvts(*this,nullptr,"STATE",makeLayout())
{
  for(int i=0;i<iCount;++i) prm[i]=apvts.getRawParameterValue(pdefs()[(size_t)i].id);
}
bool VFProcessor::isBusesLayoutSupported(const BusesLayout& l) const{
  if(l.getMainInputChannelSet()!=juce::AudioChannelSet::stereo()||l.getMainOutputChannelSet()!=juce::AudioChannelSet::stereo()) return false;
  auto sc=l.getChannelSet(true,1); return sc.isDisabled()||sc==juce::AudioChannelSet::stereo()||sc==juce::AudioChannelSet::mono();
}
void VFProcessor::prepareToPlay(double s,int maxBlock){
  sr=s; juce::dsp::ProcessSpec sp{s,(juce::uint32)maxBlock,2};
  for(int c=0;c<2;++c){ hp[c].reset();bp[c].reset();lowS[c].reset();mudF[c].reset();presF[c].reset();airF[c].reset();revHp[c].reset(); }
  std::fill(std::begin(cache),std::end(cache),-1.f);
  preRing.init((int)(.25*s)); delL.init((int)(3.0*s)); delR.init((int)(3.0*s));
  reverb.prepare(sp); reverb.reset(); limiter.prepare(sp); limiter.setThreshold(-1.f); limiter.setRelease(60.f); limiter.reset();
  revBuf.setSize(2,maxBlock); duckBuf.assign((size_t)maxBlock,1.f);
  gEnv=dEnv=cEnv=dkEnv=0; gGain=dGain=1; riderLin=riderTarget=1; vMS=bMS=0; dSmooth=0; fbLpL=fbLpR=lpRev=hpRevS=0;
  f0s.reserve(4000); rmsV.reserve(4000); rmsAll.reserve(4000);
}
void VFProcessor::setParam(int i,float v){
  auto* p=apvts.getParameter(pdefs()[(size_t)i].id); if(!p) return;
  p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(pdefs()[(size_t)i].mn,pdefs()[(size_t)i].mx,v)));
}
void VFProcessor::applyPreset(int idx){
  auto& ps=presets(); if(idx<0||idx>=(int)ps.size()) return;
  auto& d=pdefs();
  for(int i=0;i<iCount;++i){ if(i==iIn||i==iOut||i==iRider||i==iOver||i==iBpm) continue;
    float v=d[(size_t)i].def; for(auto& o: ps[(size_t)idx].o) if(!std::strcmp(o.first,d[(size_t)i].id)) v=o.second; setParam(i,v); }
  curPreset=idx;
}
void VFProcessor::beatFriendSetup(){
  float bpm=currentBpm(); float beat=60000.f/bpm;
  setParam(iRevPre,juce::jlimit(8.f,60.f,beat/16.f));
  setParam(iRevSize,bpm<90?.65f:bpm<130?.5f:.4f);
  setParam(iDelNote,bpm<100?1.f:bpm<140?2.f:0.f);
}

void VFProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&){
  juce::ScopedNoDenormals nd;
  const int n=buffer.getNumSamples(); if(buffer.getNumChannels()<2||n>revBuf.getNumSamples()) return;
  float* L=buffer.getWritePointer(0); float* R=buffer.getWritePointer(1);
  const float *sL=nullptr,*sR=nullptr;
  if(getBusCount(true)>1 && getBus(true,1)->isEnabled()){ auto sb=getBusBuffer(buffer,true,1);
    if(sb.getNumChannels()>0){ sL=sb.getReadPointer(0); sR=sb.getReadPointer(sb.getNumChannels()>1?1:0); } }
  if(auto* ph=getPlayHead()) if(auto pos=ph->getPosition()) if(auto b=pos->getBpm()) hostBpm=(float)*b;

  // --- coefficients (only when changed)
  auto upd=[&](int k,float v,auto fn){ if(std::abs(cache[k]-v)>1e-4f){ cache[k]=v; fn(); } };
  upd(0,P(iHpf),[&]{ auto c=Co::makeHighPass(sr,P(iHpf),.707f); for(auto& f:hp) f.coefficients=c; });
  upd(1,P(iLow),[&]{ auto c=Co::makeLowShelf(sr,120.f,.7f,dB2l(P(iLow))); for(auto& f:lowS) f.coefficients=c; });
  upd(2,P(iMud),[&]{ auto c=Co::makePeakFilter(sr,280.f,1.0f,dB2l(P(iMud))); for(auto& f:mudF) f.coefficients=c; });
  upd(3,P(iPres),[&]{ auto c=Co::makePeakFilter(sr,3500.f,.9f,dB2l(P(iPres))); for(auto& f:presF) f.coefficients=c; });
  upd(4,P(iAir),[&]{ auto c=Co::makeHighShelf(sr,11000.f,.7f,dB2l(P(iAir))); for(auto& f:airF) f.coefficients=c; });
  upd(5,1.f,[&]{ auto c=Co::makeBandPass(sr,6500.f,1.2f); for(auto& f:bp) f.coefficients=c; auto h=Co::makeHighPass(sr,250.f,.707f); for(auto& f:revHp) f.coefficients=h; });
  upd(6,P(iRevSize),[&]{ juce::dsp::Reverb::Parameters rp; rp.roomSize=.35f+.6f*P(iRevSize); rp.damping=.55f; rp.wetLevel=1.f; rp.dryLevel=0.f; rp.width=1.f; reverb.setParameters(rp); });

  const float inG=dB2l(P(iIn)),outG=dB2l(P(iOut)),mk=dB2l(P(iMk));
  const float thr=P(iThr),rat=P(iRat),dsAmt=P(iDeess),satD=P(iSat),gateThr=P(iGate);
  const bool gateOn=gateThr>-79.f;
  const float atkC=std::exp(-1.f/(.001f*P(iAtk)*(float)sr)),relC=std::exp(-1.f/(.001f*P(iRel)*(float)sr));
  const float gHold=std::exp(-1.f/(.08f*(float)sr)),dRel=std::exp(-1.f/(.02f*(float)sr)),dkRel=std::exp(-1.f/(.15f*(float)sr));
  const float duck=P(iDuck),delMix=P(iDelMix),delFb=P(iDelFb),revMix=P(iRevMix);
  const float preS=P(iRevPre)*.001f*(float)sr;
  static const float nm[6]={1.f,.5f,.75f,.33333f,.25f,.375f};
  const float bpm=currentBpm(); const float dTarget=juce::jlimit(50.f,2.9f*(float)sr,60.f/bpm*nm[juce::jlimit(0,5,(int)std::round(P(iDelNote)))]*(float)sr);
  const bool rider=P(iRider)>.5f; const float over=P(iOver);
  const bool an=analyzing.load();
  if(anaReset.exchange(false)){ anaPos=0;anaSec=0;f0s.clear();rmsV.clear();rmsAll.clear();sTot=sMud=sSib=sCent=0; }
  float inPk=0,outPk=0,grMax=0,vSum=0,bSum=0;

  for(int i=0;i<n;++i){
    float l=L[i],r=R[i];
    inPk=std::max(inPk,std::max(std::abs(l),std::abs(r)));
    if(an){ anaBuf[(size_t)anaPos++]=(l+r)*.5f; if(anaPos>=2048){ anaBlock(); anaPos=0; } }
    if(sL) bSum+=sL[i]*sL[i]+sR[i]*sR[i];
    l*=inG; r*=inG;
    l=hp[0].processSample(l); r=hp[1].processSample(r);
    // gate
    { float lv=std::max(std::abs(l),std::abs(r)); gEnv=lv>gEnv?lv:gEnv*gHold;
      float tg=(gateOn&&l2dB(gEnv)<gateThr)?0.f:1.f; gGain+=(tg-gGain)*(tg>gGain?.02f:.0008f); l*=gGain; r*=gGain; }
    // de-esser (split band)
    if(dsAmt>.01f){ float bl=bp[0].processSample(l),br=bp[1].processSample(r);
      float lv=std::max(std::abs(bl),std::abs(br)); dEnv=lv>dEnv?lv:dEnv*dRel;
      float ov=l2dB(dEnv)+30.f; float red=juce::jlimit(0.f,12.f,ov)*dsAmt*1.2f; float tg=dB2l(-red);
      dGain+=(tg-dGain)*.05f; l-=bl*(1.f-dGain); r-=br*(1.f-dGain); }
    // compressor
    { float lv=std::max(std::abs(l),std::abs(r)); cEnv=lv>cEnv?atkC*cEnv+(1.f-atkC)*lv:relC*cEnv+(1.f-relC)*lv;
      float ov=l2dB(cEnv)-thr,kn=6.f,gr; if(ov<=-kn*.5f) gr=0; else if(ov>=kn*.5f) gr=ov*(1.f-1.f/rat); else { float x=ov+kn*.5f; gr=(1.f-1.f/rat)*x*x/(2.f*kn); }
      float g=dB2l(-gr)*mk; l*=g; r*=g; grMax=std::max(grMax,gr); }
    // saturation
    if(satD>.001f){ float d=1.f+satD*3.f; l+=(std::tanh(d*l)/d-l)*satD; r+=(std::tanh(d*r)/d-r)*satD; }
    // EQ
    l=airF[0].processSample(presF[0].processSample(mudF[0].processSample(lowS[0].processSample(l))));
    r=airF[1].processSample(presF[1].processSample(mudF[1].processSample(lowS[1].processSample(r))));
    vSum+=l*l+r*r;
    riderLin+=(riderTarget-riderLin)*.0003f; l*=riderLin; r*=riderLin;
    // fx ducking
    float lv=std::max(std::abs(l),std::abs(r)); dkEnv=lv>dkEnv?lv:dkEnv*dkRel;
    float act=juce::jlimit(0.f,1.f,(l2dB(dkEnv)+45.f)/25.f); float fxG=1.f-duck*.75f*act;
    float mono=(l+r)*.5f;
    // reverb send (pre-delay, band-limit)
    preRing.push(mono); float pr=preRing.read(std::max(1.f,preS));
    pr=revHp[0].processSample(pr); lpRev+=(pr-lpRev)*.45f;
    revBuf.setSample(0,i,lpRev*fxG); revBuf.setSample(1,i,lpRev*fxG); duckBuf[(size_t)i]=1.f;
    // ping-pong delay
    dSmooth+=(dTarget-dSmooth)*.0008f; if(dSmooth<1.f) dSmooth=dTarget;
    float oL=delL.read(dSmooth),oR=delR.read(dSmooth);
    fbLpL+=(oL-fbLpL)*.35f; fbLpR+=(oR-fbLpR)*.35f;
    delL.push(mono+fbLpR*delFb); delR.push(fbLpL*delFb);
    L[i]=l+oL*delMix*fxG; R[i]=r+oR*delMix*fxG;
  }
  // rider update (block level)
  { float c=std::exp(-(float)n/(.6f*(float)sr)); float vb=vSum/(2.f*(float)n),bb=bSum/(2.f*(float)n);
    if(vb>1e-5f) vMS=vMS*c+vb*(1.f-c); if(sL&&bb>1e-9f) bMS=bMS*c+bb*(1.f-c);
    float bDb=10.f*std::log10(bMS+1e-12f),vDb=10.f*std::log10(vMS+1e-12f);
    sideActive=(sL!=nullptr)&&bDb>-70.f;
    riderTarget=(rider&&sideActive.load()&&vMS>1e-6f)?dB2l(juce::jlimit(-6.f,6.f,bDb+over-vDb)):1.f; }
  // reverb
  { juce::dsp::AudioBlock<float> rb(revBuf); auto sub=rb.getSubBlock(0,(size_t)n); juce::dsp::ProcessContextReplacing<float> ctx(sub); reverb.process(ctx);
    for(int i=0;i<n;++i){ L[i]+=revBuf.getSample(0,i)*revMix*.8f; R[i]+=revBuf.getSample(1,i)*revMix*.8f; } }
  for(int i=0;i<n;++i){ L[i]*=outG; R[i]*=outG; }
  { juce::dsp::AudioBlock<float> ob(buffer); auto m=ob.getSubsetChannelBlock(0,2); juce::dsp::ProcessContextReplacing<float> ctx(m); limiter.process(ctx); }
  for(int i=0;i<n;++i) outPk=std::max(outPk,std::max(std::abs(L[i]),std::abs(R[i])));
  inDb=l2dB(inPk); outDb=l2dB(outPk); grDb=grMax;
}

// ---------------- Vocal Doctor ----------------
void VFProcessor::startAnalysis(){ resultReady=false; aProgress=0; anaStop=false; anaReset=true; analyzing=true; }
void VFProcessor::stopAnalysis(){ anaStop=true; }
void VFProcessor::anaBlock(){
  anaSec+=2048.0/sr; aProgress=(float)std::min(1.0,anaSec/12.0);
  double ms=0; for(int i=0;i<2048;++i) ms+=anaBuf[(size_t)i]*anaBuf[(size_t)i]; ms/=2048.0;
  float rdb=10.f*std::log10((float)ms+1e-12f);
  if(rmsAll.size()<4000) rmsAll.push_back(rdb);
  if(rdb>-45.f && rmsV.size()<4000){
    rmsV.push_back(rdb);
    std::copy(anaBuf.begin(),anaBuf.end(),fftBuf.begin()); std::fill(fftBuf.begin()+2048,fftBuf.end(),0.f);
    window.multiplyWithWindowingTable(fftBuf.data(),2048); fft.performFrequencyOnlyForwardTransform(fftBuf.data());
    double tot=0,mud=0,sib=0,cen=0;
    for(int k=2;k<1024;++k){ double f=k*sr/2048.0,e=(double)fftBuf[(size_t)k]*fftBuf[(size_t)k];
      if(f>=100&&f<=10000){ tot+=e; cen+=e*f; if(f>=200&&f<=500) mud+=e; if(f>=5000&&f<=9000) sib+=e; } }
    sTot+=tot; sMud+=mud; sSib+=sib; sCent+=cen;
    // f0 by autocorrelation
    float mean=0; for(int i=0;i<2048;++i) mean+=anaBuf[(size_t)i]; mean/=2048.f;
    int lo=(int)(sr/800.0),hi=(int)(sr/70.0); double r0=0; for(int i=0;i<2048;++i){ float v=anaBuf[(size_t)i]-mean; r0+=v*v; }
    std::vector<float> ac((size_t)hi+2,0.f); float best=0; int bl=0;
    for(int lag=lo;lag<=hi;++lag){ double s=0; for(int i=0;i+lag<2048;++i) s+=(double)(anaBuf[(size_t)i]-mean)*(anaBuf[(size_t)(i+lag)]-mean);
      ac[(size_t)lag]=(float)(s/(r0+1e-9)); if(ac[(size_t)lag]>best){ best=ac[(size_t)lag]; bl=lag; } }
    if(best>.5f && f0s.size()<4000){ int pick=bl; for(int lag=lo+1;lag<bl;++lag) if(ac[(size_t)lag]>=.85f*best && ac[(size_t)lag]>=ac[(size_t)lag-1] && ac[(size_t)lag]>=ac[(size_t)lag+1]){ pick=lag; break; }
      f0s.push_back((float)(sr/pick)); }
  }
  if(anaSec>=12.0||anaStop.load()) anaFinish();
}
void VFProcessor::anaFinish(){
  analyzing=false;
  Analysis a; a.voiced=(int)rmsV.size();
  if(!f0s.empty()){ std::nth_element(f0s.begin(),f0s.begin()+(long)f0s.size()/2,f0s.end()); a.f0=f0s[f0s.size()/2]; }
  if(sTot>0){ a.cent=(float)(sCent/sTot); a.sib=(float)(sSib/sTot); a.mud=(float)(sMud/sTot); }
  if(rmsV.size()>4){ auto v=rmsV; std::sort(v.begin(),v.end()); a.dyn=v[v.size()*9/10]-v[v.size()/10]; }
  if(!rmsAll.empty()){ auto v=rmsAll; std::sort(v.begin(),v.end()); a.noise=v[v.size()/10]; }
  result=a; resultReady=true;
}
Rec VFProcessor::makeRec(const Analysis& a){
  Rec r; auto add=[&](int i,float d){ r.adj.push_back({i,d}); };
  if(a.f0<=0){ r.verdict.add(U("не распознан")); } else {
    if(a.f0<135){ r.preset=8; r.verdict.add(U("низкий (бас / баритон)")); }
    else if(a.f0<190){ r.preset=9; r.verdict.add(U("средний мужской / тенор")); }
    else if(a.f0<260){ r.preset=10; r.verdict.add(U("низкий женский / высокий тенор")); }
    else { r.preset=11; r.verdict.add(U("высокий женский")); } }
  if(a.cent<350){ r.verdict.add(U("тёмный")); add(iAir,2.f); add(iPres,1.5f); r.notes.add(U("Тембр тёмный: добавил воздух и присутствие")); }
  else if(a.cent>1600){ r.verdict.add(U("яркий")); add(iAir,-1.5f); add(iDeess,.1f); r.notes.add(U("Тембр яркий: чуть убрал воздух, усилил де-эссер")); }
  else r.verdict.add(U("сбалансированный"));
  if(a.sib>.03f){ r.verdict.add(U("сильное")); add(iDeess,.25f); r.notes.add(U("Много шипящих: усилил де-эссер")); }
  else if(a.sib<.002f){ r.verdict.add(U("слабое")); add(iDeess,-.15f); }
  else r.verdict.add(U("нормальное"));
  if(a.dyn>16.f){ r.verdict.add(U("широкая")); add(iThr,-4.f); add(iRat,1.f); r.notes.add(U("Громкость скачет: усилил компрессию")); }
  else if(a.dyn<6.f){ r.verdict.add(U("ровная")); add(iThr,3.f); }
  else r.verdict.add(U("средняя"));
  if(a.mud>.6f){ r.verdict.add(U("есть")); add(iMud,-2.f); r.notes.add(U("Есть муть 200–500 Гц: углубил вырез")); }
  else r.verdict.add(U("в норме"));
  if(a.noise>-50.f){ r.verdict.add(U("заметный")); r.adj.push_back({iGate,std::max(-80.f,std::min(-35.f,a.noise+8.f))+9999.f}); r.notes.add(U("Шум в паузах: включил Gate")); }
  else r.verdict.add(U("чисто"));
  return r;
}
void VFProcessor::applyRec(const Rec& r){
  applyPreset(r.preset);
  for(auto& a: r.adj){ if(a.second>5000.f) setParam(a.first,a.second-9999.f); else setParam(a.first,P(a.first)+a.second); }
}

void VFProcessor::getStateInformation(juce::MemoryBlock& d){ if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d); }
void VFProcessor::setStateInformation(const void* data,int size){ if(auto xml=getXmlFromBinary(data,size)) if(xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml)); }
juce::AudioProcessorEditor* VFProcessor::createEditor(){ return new VFEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new VFProcessor(); }
