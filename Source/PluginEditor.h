#pragma once
#include "PluginProcessor.h"
#include <functional>

namespace UI{
  const juce::Colour bg0(0xff030a07),bg1(0xff0a1d15),panel(0xff0e2a1f),edge(0xff1f5240),em(0xff1fe08f),mint(0xff9dffd8),txt(0xffdff7ea),mut(0xff75a58e),warn(0xffffc857),bad(0xffff6b6b);
  inline juce::Font F(float h,bool b=false){ return juce::Font(juce::FontOptions(h,b?juce::Font::bold:juce::Font::plain)); }
}
using juce::Graphics; using juce::Rectangle;

// ---------- Ручка ----------
struct Knob: juce::Slider{
  juce::String lab,unit; float shown=0,hov=0; bool isNote=false;
  Knob(){ setSliderStyle(juce::Slider::RotaryVerticalDrag); setTextBoxStyle(juce::Slider::NoTextBox,false,0,0); setMouseDragSensitivity(200); }
  void tick(){ float t=(float)valueToProportionOfLength(getValue()); shown+=(t-shown)*.25f; float h=isMouseOverOrDragging()?1.f:0.f; hov+=(h-hov)*.2f;
    if(std::abs(t-shown)>.0004f||std::abs(h-hov)>.01f) repaint(); }
  juce::String valueText() const{
    double v=getValue();
    if(isNote){ static const char* n[]={"1/4","1/8","1/8d","1/8t","1/16","1/16d"}; return n[juce::jlimit(0,5,(int)std::round(v))]; }
    if(unit.isEmpty()) return juce::String((int)std::round(v*100.0))+"%";
    if(unit==U("Гц")&&v>=1000) return juce::String(v/1000.0,1)+"k";
    int dec=(unit==U("дБ")||unit==":1")?1:0; return juce::String(v,dec);
  }
  void paint(Graphics& g) override{
    using namespace UI; auto b=getLocalBounds().toFloat(); float d=juce::jmin(b.getWidth(),b.getHeight()-18.f)-8.f;
    juce::Point<float> c(b.getCentreX(),b.getY()+4.f+d/2.f); float ra=d/2.f,cr=ra-9.f;
    const float a0=juce::MathConstants<float>::pi*1.25f,a1=juce::MathConstants<float>::pi*2.75f,ang=a0+shown*(a1-a0);
    if(hov>.01f){ g.setColour(em.withAlpha(.10f*hov)); g.fillEllipse(c.x-ra-5,c.y-ra-5,d+10,d+10); }
    juce::Path tr; tr.addCentredArc(c.x,c.y,ra-2,ra-2,0,a0,a1,true);
    g.setColour(edge.withAlpha(.7f)); g.strokePath(tr,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    juce::Path vp; vp.addCentredArc(c.x,c.y,ra-2,ra-2,0,a0,ang,true);
    g.setColour(em.withAlpha(.16f+.22f*hov)); g.strokePath(vp,juce::PathStrokeType(9,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(em.darker(.4f),c.x-ra,c.y+ra,mint,c.x+ra,c.y-ra,false));
    g.strokePath(vp,juce::PathStrokeType(4,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(juce::Colours::black.withAlpha(.5f)); g.fillEllipse(c.x-cr,c.y-cr+3,cr*2,cr*2);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2c7a5a),c.x-cr*.5f,c.y-cr*.8f,juce::Colour(0xff07140e),c.x+cr*.5f,c.y+cr,true));
    g.fillEllipse(c.x-cr,c.y-cr,cr*2,cr*2);
    g.setColour(mint.withAlpha(.18f+.2f*hov)); g.drawEllipse(c.x-cr,c.y-cr,cr*2,cr*2,1.2f);
    g.setColour(mint); g.drawLine(c.x+std::sin(ang)*(cr*.55f),c.y-std::cos(ang)*(cr*.55f),c.x+std::sin(ang)*(cr-3),c.y-std::cos(ang)*(cr-3),2.4f);
    g.setColour(txt); g.setFont(F(d*.2f,true)); g.drawText(valueText(),juce::Rectangle<float>(c.x-cr,c.y-cr*.3f,cr*2,cr*.6f),juce::Justification::centred);
    g.setColour(mut.interpolatedWith(mint,hov)); g.setFont(F(11.f,true)); g.drawText(lab,0,(int)b.getBottom()-17,getWidth(),16,juce::Justification::centred);
  }
};
// ---------- Кнопка-таблетка ----------
struct Pill: juce::Component{
  juce::String text,sub; bool on=false; float hov=0,onA=0,corner=100.f,fs=13.f; std::function<void()> click;
  void tick(){ float h=isMouseOver()?1.f:0.f; hov+=(h-hov)*.2f; onA+=((on?1.f:0.f)-onA)*.18f; if(std::abs(h-hov)>.01f||std::abs((on?1.f:0.f)-onA)>.01f) repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; auto r=getLocalBounds().toFloat().reduced(2.f); float rad=juce::jmin(r.getHeight()/2.f,corner);
    if(onA>.02f){ g.setColour(em.withAlpha(.25f*onA)); g.fillRoundedRectangle(r.expanded(2),rad+2); }
    auto bg=panel.interpolatedWith(juce::Colour(0xff17543d),hov*.7f).interpolatedWith(em,onA);
    g.setGradientFill(juce::ColourGradient(bg.brighter(.15f),r.getX(),r.getY(),bg.darker(.25f),r.getX(),r.getBottom(),false)); g.fillRoundedRectangle(r,rad);
    g.setColour(edge.interpolatedWith(mint,juce::jmax(hov*.5f,onA))); g.drawRoundedRectangle(r,rad,1.2f);
    g.setColour(onA>.5f?juce::Colour(0xff03150d):txt);
    if(sub.isEmpty()){ g.setFont(F(fs,true)); g.drawText(text,getLocalBounds(),juce::Justification::centred); }
    else { g.setFont(F(fs,true)); g.drawText(text,getLocalBounds().withTrimmedBottom(getHeight()/3),juce::Justification::centred); g.setColour((onA>.5f?juce::Colour(0xff03150d):mut)); g.setFont(F(10.5f)); g.drawText(sub,getLocalBounds().withTrimmedTop(getHeight()*5/9),juce::Justification::centred); }
  }
  void mouseUp(const juce::MouseEvent& e) override{ if(contains(e.getPosition())&&click) click(); }
};
inline void tickAll(juce::Component& c){ for(auto* ch: c.getChildren()){ if(auto* k=dynamic_cast<Knob*>(ch)) k->tick(); else if(auto* p=dynamic_cast<Pill*>(ch)) p->tick(); tickAll(*ch); } }

// ---------- Страница: пресеты ----------
struct PresetsPage: juce::Component{
  VFProcessor& p; int cat=0; std::vector<std::unique_ptr<Pill>> chips,cards;
  explicit PresetsPage(VFProcessor& pr):p(pr){
    const char* names[]={"ЖАНРЫ","ТИП ГОЛОСА","RU · СТИЛИ","EN · СТИЛИ"};
    for(int i=0;i<4;++i){ auto c=std::make_unique<Pill>(); c->text=U(names[i]); c->on=i==0; c->click=[this,i]{ setCat(i); }; addAndMakeVisible(*c); chips.push_back(std::move(c)); }
    auto& ps=presets();
    for(int i=0;i<(int)ps.size();++i){ auto c=std::make_unique<Pill>(); c->text=U(ps[(size_t)i].name); c->corner=14.f; c->fs=14.f;
      c->click=[this,i]{ p.applyPreset(i); }; addChildComponent(*c); cards.push_back(std::move(c)); }
    setCat(0);
  }
  void setCat(int c){ cat=c; for(int i=0;i<4;++i) chips[(size_t)i]->on=i==c;
    auto& ps=presets(); for(int i=0;i<(int)ps.size();++i){ bool v=ps[(size_t)i].cat==c; cards[(size_t)i]->setVisible(v); if(v){ cards[(size_t)i]->setAlpha(0.f); juce::Desktop::getInstance().getAnimator().animateComponent(cards[(size_t)i].get(),cards[(size_t)i]->getBounds(),1.f,260+(i%8)*30,false,1,1); } }
    resized(); }
  void resized() override{
    for(int i=0;i<4;++i) chips[(size_t)i]->setBounds(i*162,0,152,34);
    int k=0; auto& ps=presets(); for(int i=0;i<(int)ps.size();++i) if(ps[(size_t)i].cat==cat){ cards[(size_t)i]->setBounds((k%4)*242,60+(k/4)*92,228,76); ++k; }
  }
  void tickCur(){ auto& ps=presets(); for(int i=0;i<(int)ps.size();++i){ cards[(size_t)i]->on=(p.curPreset.load()==i); } }
  void paint(Graphics& g) override{ using namespace UI; g.setColour(mut); g.setFont(F(12.f));
    g.drawFittedText(U("Нажмите на карточку — плагин мгновенно выставит всю цепочку: чистку, компрессию, тембр, реверб и дилей. Дальше подправьте на вкладке «СВЕДЕНИЕ». Пресеты «в стиле…» — приблизительная стилизация общеизвестного звучания, а не точная копия студийной цепочки."),0,280,900,60,juce::Justification::topLeft,3); }
};
// ---------- Страница: сведение ----------
struct MixPage: juce::Component{
  VFProcessor& p; std::vector<std::unique_ptr<Knob>> ks; std::vector<std::unique_ptr<juce::SliderParameterAttachment>> at;
  struct Sec{ juce::String t; int x,y; };
  std::vector<Sec> secs;
  Knob* add(int pi,int x,int y){ auto k=std::make_unique<Knob>(); auto& d=pdefs()[(size_t)pi]; k->lab=U(d.name); k->unit=U(d.unit); k->isNote=pi==iDelNote;
    auto* par=p.apvts.getParameter(d.id); at.push_back(std::make_unique<juce::SliderParameterAttachment>(*par,*k,nullptr));
    k->setDoubleClickReturnValue(true,d.def); k->setBounds(x,y,96,128); addAndMakeVisible(*k); ks.push_back(std::move(k)); return ks.back().get(); }
  explicit MixPage(VFProcessor& pr):p(pr){
    int y=24; secs={{U("ЧИСТКА"),0,0},{U("ДИНАМИКА"),424,0},{U("ТЕМБР"),0,170},{U("БИТ И ВЫХОД"),520,170},{U("РЕВЕРБ"),0,340},{U("ДИЛЕЙ (по темпу проекта)"),328,340}};
    int r1[]={iIn,iHpf,iGate,iDeess}; for(int i=0;i<4;++i) add(r1[i],i*96,y);
    int r2[]={iThr,iRat,iAtk,iRel,iMk}; for(int i=0;i<5;++i) add(r2[i],424+i*96,y);
    int r3[]={iLow,iMud,iPres,iAir,iSat}; for(int i=0;i<5;++i) add(r3[i],i*96,y+170);
    add(iOver,520,y+170); add(iOut,616,y+170);
    int r4[]={iRevMix,iRevSize,iRevPre}; for(int i=0;i<3;++i) add(r4[i],i*96,y+340);
    int r5[]={iDelMix,iDelFb,iDelNote,iDuck}; for(int i=0;i<4;++i) add(r5[i],328+i*96,y+340);
  }
  void paint(Graphics& g) override{ using namespace UI; for(auto& s: secs){ g.setColour(em); g.setFont(F(12.f,true)); g.drawText(s.t,s.x,s.y,300,18,juce::Justification::left);
      g.setColour(edge); g.drawLine((float)s.x,(float)s.y+20,(float)s.x+(s.x==0&&s.y!=170?(s.y==340?288:384):(s.x==424?480:(s.x==520?192:(s.x==328?384:384)))),(float)s.y+20,1.f); } }
};
// ---------- Страница: доктор ----------
struct DoctorPage: juce::Component{
  VFProcessor& p; Pill go,apply; Rec rec; bool has=false; Analysis a; float ring=0,ph=0;
  explicit DoctorPage(VFProcessor& pr):p(pr){
    go.text=U("АНАЛИЗ ВОКАЛА (12 сек)"); go.fs=15.f; go.click=[this]{ if(p.analyzing.load()) p.stopAnalysis(); else { has=false; apply.setVisible(false); p.startAnalysis(); } };
    apply.text=U("ПРИМЕНИТЬ РЕКОМЕНДАЦИЮ"); apply.fs=15.f; apply.click=[this]{ p.applyRec(rec); };
    addAndMakeVisible(go); addChildComponent(apply);
  }
  void resized() override{ go.setBounds(20,300,300,52); apply.setBounds(340,440,320,52); }
  void tick(){ ph+=.05f; float t=p.analyzing.load()?p.aProgress.load():(has?1.f:0.f); ring+=(t-ring)*.1f;
    go.text=p.analyzing.load()?U("ОСТАНОВИТЬ"):U("АНАЛИЗ ВОКАЛА (12 сек)");
    if(p.resultReady.exchange(false)){ a=p.result; rec=VFProcessor::makeRec(a); has=true; apply.setVisible(true); }
    repaint(); }
  void paint(Graphics& g) override{
    using namespace UI; juce::Point<float> c(170,150); float R=100;
    g.setColour(juce::Colour(0xff0b2018)); g.fillEllipse(c.x-R,c.y-R,R*2,R*2);
    juce::Path tr; tr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi,true); g.setColour(edge); g.strokePath(tr,juce::PathStrokeType(8));
    juce::Path pr; pr.addCentredArc(c.x,c.y,R-6,R-6,0,0,juce::MathConstants<float>::twoPi*juce::jmax(ring,.002f),true);
    g.setColour(em.withAlpha(.25f)); g.strokePath(pr,juce::PathStrokeType(16,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(mint); g.strokePath(pr,juce::PathStrokeType(7,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setColour(txt); g.setFont(F(34.f,true)); g.drawText(p.analyzing.load()?juce::String((int)(ring*100))+"%":(has?U("ГОТОВО"):U("VOCAL\nDOCTOR")),juce::Rectangle<float>(c.x-R,c.y-30,R*2,60),juce::Justification::centred);
    g.setColour(mut); g.setFont(F(12.f)); g.drawFittedText(U("1) Нажмите «Анализ»  2) Запустите проект и пропойте или проиграйте вокал  3) Получите рекомендацию"),20,370,300,60,juce::Justification::topLeft,4);
    if(!has) return;
    const char* t[]={"РЕГИСТР","ТЕМБР","ШИПЕНИЕ","ДИНАМИКА","МУТЬ 200–500 Гц","ШУМ В ПАУЗАХ"};
    for(int i=0;i<6;++i){ auto r=juce::Rectangle<float>(340.f+(i%3)*208.f,20.f+(i/3)*104.f,196.f,92.f);
      g.setColour(panel); g.fillRoundedRectangle(r,14); g.setColour(edge); g.drawRoundedRectangle(r,14,1.f);
      g.setColour(mut); g.setFont(F(11.f,true)); g.drawText(U(t[i]),r.withTrimmedTop(10).withHeight(18).reduced(14,0),juce::Justification::left);
      juce::String v=rec.verdict[i]; g.setColour(v.contains(U("сильн"))||v.contains(U("заметн"))||v.contains(U("есть"))?warn:mint); g.setFont(F(17.f,true));
      g.drawFittedText(v,r.toNearestInt().withTrimmedTop(32).reduced(14,6),juce::Justification::topLeft,2); }
    g.setColour(em); g.setFont(F(12.f,true)); g.drawText(U("РЕКОМЕНДАЦИЯ"),340,248,300,18,juce::Justification::left);
    g.setColour(txt); g.setFont(F(18.f,true)); g.drawText(U("Базовый пресет: ")+U(presets()[(size_t)rec.preset].name),340,270,600,26,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); for(int i=0;i<rec.notes.size();++i) g.drawText(juce::String(juce::CharPointer_UTF8("\xe2\x80\xa2 "))+rec.notes[i],340,304+i*22,600,20,juce::Justification::left);
    if(rec.notes.isEmpty()) g.drawText(U("Вокал в хорошем состоянии: поправок не нужно."),340,304,600,20,juce::Justification::left);
    g.setFont(F(11.f)); g.drawFittedText(U("Пороги анализа ориентировочные: на разном материале результат может отличаться, финал всегда по слуху."),340,500,600,28,juce::Justification::topLeft,2);
  }
};
// ---------- Страница: калькулятор ----------
struct CalcPage: juce::Component{
  VFProcessor& p; Knob bpm; std::unique_ptr<juce::SliderParameterAttachment> at; std::vector<std::unique_ptr<Pill>> ch;
  explicit CalcPage(VFProcessor& pr):p(pr){
    bpm.lab="BPM (вручную)"; bpm.setBounds(0,0,110,128); bpm.setDoubleClickReturnValue(true,120); at=std::make_unique<juce::SliderParameterAttachment>(*p.apvts.getParameter("bpm"),bpm,nullptr); addAndMakeVisible(bpm);
    const char* n[]={"1/4","1/8","1/8d","1/8t","1/16","1/16d"};
    for(int i=0;i<6;++i){ auto c=std::make_unique<Pill>(); c->text=n[i]; c->click=[this,i]{ p.setParam(iDelNote,(float)i); }; addAndMakeVisible(*c); ch.push_back(std::move(c)); }
  }
  void resized() override{ for(int i=0;i<6;++i) ch[(size_t)i]->setBounds(560+i*66,96,60,30); }
  void tick(){ for(int i=0;i<6;++i) ch[(size_t)i]->on=std::round(p.P(iDelNote))==i; }
  void paint(Graphics& g) override{
    using namespace UI; float bpmV=p.currentBpm(); float b=60000.f/bpmV; bool host=p.hostBpm.load()>20.f;
    g.setColour(txt); g.setFont(F(30.f,true)); g.drawText(juce::String(bpmV,1)+" BPM",130,10,300,40,juce::Justification::left);
    g.setColour(mut); g.setFont(F(13.f)); g.drawText(host?U("Темп берётся из проекта FL Studio"):U("Темп проекта не получен — используется ручка BPM"),130,52,420,20,juce::Justification::left);
    g.drawText(U("1/4 нота = ")+juce::String(b,1)+U(" мс"),130,74,420,20,juce::Justification::left);
    g.setColour(em); g.setFont(F(12.f,true)); g.drawText(U("ДИЛЕЙ: ВЫБРАТЬ НОТУ ДЛЯ ПЛАГИНА"),560,70,360,20,juce::Justification::left);
    const char* nn[]={"1/1","1/2","1/4","1/8","1/16","1/32","1/64"}; float mu[]={4,2,1,.5f,.25f,.125f,.0625f};
    g.setColour(em); g.drawText(U("ВРЕМЯ ДИЛЕЯ, мс"),0,140,300,18,juce::Justification::left);
    const char* hd[]={"нота","прямая","пунктир","триоль"}; for(int c=0;c<4;++c){ g.setColour(mut); g.setFont(F(11.f,true)); g.drawText(U(hd[c]),c*100,162,100,16,juce::Justification::left); }
    for(int r=0;r<7;++r){ g.setColour(txt); g.setFont(F(14.f,true)); g.drawText(nn[r],0,184+r*28,100,24,juce::Justification::left);
      float v[3]={b*mu[r],b*mu[r]*1.5f,b*mu[r]*2.f/3.f}; g.setFont(F(14.f)); for(int c=0;c<3;++c) g.drawText(juce::String(v[c],1),(c+1)*100,184+r*28,100,24,juce::Justification::left); }
    g.setColour(em); g.setFont(F(12.f,true)); g.drawText(U("РЕВЕРБ ПОД ТЕМП"),440,140,300,18,juce::Justification::left);
    const char* pn[]={"Pre-delay 1/64","Pre-delay 1/32","Pre-delay 1/16","Decay 1 доля","Decay 2 доли","Decay 1 такт","Decay 2 такта"}; float pv[]={b/16,b/8,b/4,b/1000,b*2/1000,b*4/1000,b*8/1000};
    for(int r=0;r<7;++r){ g.setColour(txt); g.setFont(F(14.f,true)); g.drawText(U(pn[r]),440,164+r*28,200,24,juce::Justification::left);
      g.setColour(mint); g.setFont(F(14.f)); g.drawText(r<3?juce::String(pv[r],1)+U(" мс"):juce::String(pv[r],2)+U(" с"),650,164+r*28,120,24,juce::Justification::left); }
    g.setColour(mut); g.setFont(F(12.f)); g.drawFittedText(U("Хвост реверба и повторы дилея, кратные темпу, «дышат» вместе с битом и не мутят следующую фразу."),440,368,480,40,juce::Justification::topLeft,3);
  }
};
// ---------- Страница: помощь ----------
struct HelpPage: juce::Component{
  juce::TextEditor te;
  HelpPage(){
    te.setMultiLine(true,true); te.setReadOnly(true); te.setScrollbarsShown(true); te.setCaretVisible(false);
    te.setColour(juce::TextEditor::backgroundColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::outlineColourId,juce::Colours::transparentBlack);
    te.setColour(juce::TextEditor::focusedOutlineColourId,juce::Colours::transparentBlack); te.setColour(juce::TextEditor::textColourId,UI::txt);
    te.setFont(UI::F(15.f)); te.setText(
      U(R"(БЫСТРЫЙ СТАРТ (1 минута)
1. Вставьте плагин на микшерную дорожку с вокалом (последним в цепочке, до общей шины).
2. Вкладка «ПРЕСЕТЫ»: выберите жанр, тип голоса или стиль исполнителя. Вся цепочка настроится сразу.
3. Не знаете, что выбрать? Вкладка «ДОКТОР» → «Анализ вокала» → запустите проект и спойте или проиграйте вокал 12 секунд → «Применить рекомендацию».
4. Нажмите «ПОДРУЖИТЬ С БИТОМ» вверху: реверб и дилей подстроятся под темп проекта.
5. Подправьте звук на вкладке «СВЕДЕНИЕ» и сравните с исходным (включайте и выключайте плагин в FL Studio).

ЧТО ДЕЛАЕТ ЦЕПОЧКА (слева направо)
ВХОД → HPF (срез низа) → Gate (убирает шум в паузах) → De-Ess (смягчает «с» и «ш») → компрессор → насыщение → эквалайзер (тепло, муть, присутствие, воздух) → реверб и дилей (с «подавлением» под вокал, чтобы вокал оставался чётким) → лимитер -1 дБ.

ПОДРУЖИТЬ С БИТОМ
Кнопка делает две вещи. Во-первых, подстраивает Pre-delay, размер реверба и ноту дилея под темп проекта (темп плагин берёт из FL Studio). Во-вторых, если подать на плагин бит через сайдчейн-вход, включается «Бит-друг»: плагин плавно держит вокал выше бита на значение ручки «Над битом» (по умолчанию +3 дБ, в пределах ±6 дБ). Индикатор статуса вверху показывает, виден ли бит. Назначение сайдчейн-входа в FL Studio делается в настройках обёртки плагина (иконка шестерёнки); если не получилось, плагин работает и без бита.

ВКЛАДКА «СВЕДЕНИЕ» (ручки)
ВХОД: подгоняет громкость на входе. HPF: срез низких частот, 80–100 Гц для большинства голосов. Gate: порог шумоподавителя, «-80» = выключен. De-Ess: сила смягчения шипящих.
ПОРОГ, RATIO, ATTACK, RELEASE, MAKEUP: компрессор. Ориентир: сжатие 3–6 дБ на самых громких местах.
ТЕПЛО, МУТЬ, ПРИСУТСТВ., ВОЗДУХ: четыре полосы эквалайзера (120 Гц, 280 Гц, 3.5 кГц, 11 кГц). НАСЫЩ.: лёгкая гармоническая «плотность».
РЕВЕРБ / РАЗМЕР / PRE-DLY: количество, размер и задержка реверба. ДИЛЕЙ / FEEDBACK / НОТА: количество, число повторов и длительность эхо. DUCK FX: насколько эффекты уходят, пока поёт вокал.
Двойной клик по ручке возвращает значение по умолчанию. Колесо мыши меняет значение, Ctrl + перетаскивание — точнее.

ВОКАЛЬНЫЙ ДОКТОР
Слушает вокал и определяет регистр, яркость, шипение, динамику, муть и шум, затем выбирает базовый пресет по голосу и добавляет поправки. Пороги ориентировочные, как «первый помощник», а не как окончательный приговор.

КАЛЬКУЛЯТОР
Показывает время дилея в мс по нотам (прямые, пунктирные, триольные), Pre-delay и Decay реверба под темп. Кнопки нот справа выставляют ноту дилея в плагине. Эти значения можно вводить в любые другие плагины.

СОВЕТЫ НАЧИНАЮЩИМ
• Вокал должен приходить на плагин без клиппинга: пики не выше -6 дБ.
• Сначала пресет, потом уровень реверба и дилея: часто достаточно менять только «РЕВЕРБ» и «ДИЛЕЙ».
• Если вокал «лезет» вперёд, уменьшите ПРИСУТСТВ.; если тусклый, добавьте ВОЗДУХ.
• Пресеты «в стиле…» дают направление, а не точную копию: у каждого голоса свои особенности.
• Всегда сравнивайте на одной громкости.)"));
    addAndMakeVisible(te);
  }
  void resized() override{ te.setBounds(getLocalBounds()); }
};

// ---------- Редактор ----------
class VFEditor: public juce::AudioProcessorEditor, private juce::Timer{
public:
  explicit VFEditor(VFProcessor& pr): AudioProcessorEditor(&pr),p(pr),presetsPg(pr),mixPg(pr),docPg(pr),calcPg(pr){
    setSize(1000,700);
    const char* tn[]={"ПРЕСЕТЫ","СВЕДЕНИЕ","ДОКТОР","КАЛЬКУЛЯТОР","ПОМОЩЬ"};
    juce::Component* pages[]={&presetsPg,&mixPg,&docPg,&calcPg,&helpPg};
    for(int i=0;i<5;++i){ pg[i]=pages[i]; addChildComponent(*pg[i]); auto t=std::make_unique<Pill>(); t->text=U(tn[i]); t->fs=13.f; t->click=[this,i]{ showTab(i); }; addAndMakeVisible(*t); tabs.push_back(std::move(t)); }
    prevB.text=juce::String(juce::CharPointer_UTF8("\xe2\x97\x80")); nextB.text=juce::String(juce::CharPointer_UTF8("\xe2\x96\xb6"));
    prevB.click=[this]{ step(-1); }; nextB.click=[this]{ step(1); };
    beatB.text=U("ПОДРУЖИТЬ С БИТОМ"); beatB.fs=14.f;
    beatB.click=[this]{ bool on=p.P(iRider)<.5f; p.setParam(iRider,on?1.f:0.f); if(on) p.beatFriendSetup(); };
    for(auto* c: {&prevB,&nextB,&beatB}) addAndMakeVisible(*c);
    pg[0]->setVisible(true); tabs[0]->on=true; layoutAll(); startTimerHz(60);
  }
  ~VFEditor() override{ stopTimer(); juce::Desktop::getInstance().getAnimator().cancelAllAnimations(false); }
private:
  VFProcessor& p; PresetsPage presetsPg; MixPage mixPg; DoctorPage docPg; CalcPage calcPg; HelpPage helpPg;
  juce::Component* pg[5]; std::vector<std::unique_ptr<Pill>> tabs; Pill prevB,nextB,beatB;
  int cur=0; float phase=0,mIn=0,mOut=0,mGr=0,flash=0;
  Rectangle<int> content{20,152,960,530};
  void layoutAll(){ if(tabs.size()<5) return; for(int i=0;i<5;++i){ tabs[(size_t)i]->setBounds(24+i*158,104,150,34); if(pg[i]->isVisible()) pg[i]->setBounds(content); }
    prevB.setBounds(318,22,36,36); nextB.setBounds(618,22,36,36); beatB.setBounds(676,16,214,48); }
  void step(int d){ int n=(int)presets().size(); int c=p.curPreset.load(); c=c<0?(d>0?0:n-1):(c+d+n)%n; p.applyPreset(c); flash=1.f; }
  void showTab(int i){
    if(i==cur) return; auto& an=juce::Desktop::getInstance().getAnimator(); int dir=i>cur?1:-1;
    auto* old=pg[cur]; an.animateComponent(old,content.translated(-60*dir,0),0.f,240,false,1,1);
    juce::Component::SafePointer<juce::Component> sp(old); juce::Timer::callAfterDelay(260,[sp]{ if(sp) sp->setVisible(false); });
    auto* nw=pg[i]; nw->setBounds(content.translated(60*dir,0)); nw->setAlpha(0.f); nw->setVisible(true); nw->toFront(false);
    an.animateComponent(nw,content,1.f,300,false,1,1); cur=i; for(int k=0;k<5;++k) tabs[(size_t)k]->on=k==i; }
  void timerCallback() override{
    phase+=.012f; flash*=.92f; beatB.on=p.P(iRider)>.5f; presetsPg.tickCur(); calcPg.tick(); docPg.tick();
    auto sm=[](float& m,float db,float lo){ float t=juce::jlimit(0.f,1.f,(db-lo)/-lo); m+=(t-m)*.35f; };
    sm(mIn,p.inDb.load(),-60.f); sm(mOut,p.outDb.load(),-60.f); mGr+=(juce::jlimit(0.f,1.f,p.grDb.load()/18.f)-mGr)*.3f;
    tickAll(*this); repaint(0,0,getWidth(),150);
  }
  void paint(Graphics& g) override{
    using namespace UI; auto b=getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(bg1,0,0,bg0,0,b.getHeight(),false)); g.fillAll();
    float gx=b.getWidth()*(.3f+.2f*std::sin(phase)),gy=60.f+30.f*std::cos(phase*.7f);
    g.setGradientFill(juce::ColourGradient(em.withAlpha(.10f),gx,gy,em.withAlpha(0.f),gx+420,gy+260,true)); g.fillAll();
    g.setColour(em.withAlpha(.35f)); g.fillRect(0.f,148.f,b.getWidth(),1.f);
    // логотип
    g.setColour(mut); g.setFont(F(11.f,true)); float x=24; for(auto ch: juce::String("M U S I C")){ g.drawText(juce::String::charToString(ch),(int)x,16,14,14,juce::Justification::left); x+=8.f; }
    g.setColour(txt); g.setFont(F(26.f,true)); g.drawText("VOCAL",24,32,120,32,juce::Justification::left);
    g.setColour(em); g.drawText("FORGE",108,32,130,32,juce::Justification::left);
    g.setColour(mut); g.setFont(F(11.f)); g.drawText(U("студия вокала в один клик"),24,66,230,16,juce::Justification::left);
    // пресет
    int ci=p.curPreset.load(); juce::String pn=ci>=0?U(presets()[(size_t)ci].name):U("— выберите пресет —");
    g.setColour(panel); g.fillRoundedRectangle(358,22,256,36,18); g.setColour(edge.interpolatedWith(mint,flash)); g.drawRoundedRectangle(358,22,256,36,18,1.2f);
    g.setColour(txt); g.setFont(F(15.f,true)); g.drawText(pn,358,22,256,36,juce::Justification::centred);
    bool sc=p.sideActive.load(); g.setColour(sc?mint:mut); g.setFont(F(11.5f));
    g.drawText(sc?U("● Бит подключён: «Бит-друг» активен"):(p.P(iRider)>.5f?U("○ Бит не виден (сайдчейн не подключён) — работает подстройка по темпу"):U("Нажмите «Подружить с битом» → подстройка под темп")),318,66,600,16,juce::Justification::left);
    g.drawText(U("Темп: ")+juce::String(p.currentBpm(),1)+(p.hostBpm.load()>20.f?" BPM (FL)":" BPM"),318,82,300,16,juce::Justification::left);
    // индикаторы
    const char* ml[]={"IN","OUT","GR"}; float mv[]={mIn,mOut,mGr};
    for(int i=0;i<3;++i){ float mx=906.f+i*28.f; auto r=juce::Rectangle<float>(mx,18.f,16.f,64.f); g.setColour(juce::Colour(0xff0a1a13)); g.fillRoundedRectangle(r,4);
      float h=r.getHeight()*juce::jlimit(0.f,1.f,mv[i]); auto f=juce::Rectangle<float>(r.getX(),r.getBottom()-h,r.getWidth(),h);
      g.setGradientFill(juce::ColourGradient(i==2?warn:mint,0,r.getY(),em.darker(.5f),0,r.getBottom(),false)); g.fillRoundedRectangle(f,4);
      g.setColour(mut); g.setFont(F(9.5f,true)); g.drawText(ml[i],(int)mx-6,84,28,12,juce::Justification::centred); }
  }
  void resized() override{ layoutAll(); }
};
