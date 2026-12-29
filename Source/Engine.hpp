#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <cstdint>
#include <cmath>
#include <chrono>
#include <vector>
#include <algorithm>
constexpr double pi = 3.141592653589793;
#include "Controls.hpp"
#include "ExecutionProfile.hpp"
#include "Canonical.hpp"
#include "Surface.hpp"
#include "vendor/pulso/common/include/pm/dsp/cross_pickup.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/contact.hpp"
#include "Barrio.hpp"
#include "Classic.hpp"
// Spatial order for grip and tangential force along each shell face.
constexpr int modeOrder[]={1,2,2,3,4,3,5,4,6,5,7,6,8,9,10,11};
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
using pm::dsp::Resonator;
using pm::dsp::ContactBand;
struct Voice {
    foundry::execution::GripEnvelope opening;
    const foundry::execution::Recipe* execution=nullptr;
    pm::engines::strike::ContactSequence contacts;
    unsigned nextContact=0,contactAge=0;
    double contactSpan=2,contactScale=0,contactAngle=0,contactHardness=0,contactFriction=0,hitGain=1;
    double contactWidth=100,contactLength=100;
    double handX=50,handY=50,handAreaValue=50;
    float* gesture=nullptr;
    double sensitivity[16]{};
    void moveGrip(double value){
        opening.takeover(std::clamp(.01*value+gripOffset,0.,1.));
    }
    ContactBand contactBand;
    float *p,*g,*measurement;
    int rise=0,riseLength=0;
    int after=0,afterNote=0;double afterVelocity=0;
    int awake=0,bounce=0,wait=0,pending=0;
    unsigned repeat=0,runLength=0;
    double hand=0,energy=0,previousSample=0,lastVelocity=0,remembered[2]{},memory=0,queuedVelocity=0;
    uint64_t age=0;
    float *ext=nullptr,*all=nullptr;double rebound=0;
    void reset(float* values,int slot){
        gesture=values+gestureId(slot);all=values;ext=values+part(slot);p=values+baseFor(slot);g=values+global;measurement=values+cal;
    }
    double tuneScale=1,timeScale=1,gripOffset=0;
    unsigned response=0,ring=0;
    int profile=0,previous=-1;
    unsigned hitCode=0;
    foundry::Contact point,lastContact;
    Resonator bank[16];
    double impacts[512][16]={};
    unsigned cursor=0;
    double coupling[16]={}, damping[16]={};
    // Each instance has a reproducible gesture sequence, independent of block size.
    uint32_t seed=0x7a5193du;
    double drift=0;
    int lastNote=56;
    double noise(){
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return double(seed)/2147483648.-1.;
    }
    const ShellBank* reference()const{
        if(p[36]&&measurement[1]>0)return nullptr;
        return profile<classicCount?&classicBanks[profile]:bells[profile].bank;
    }
    bool nativeBarrio()const{return bells[profile].barrio&&!(p[36]&&measurement[1]>0);}
    void damp(int note,double rate){
        lastNote=note;
        double mountLoss=mountFor(profile,ext)==0?(ext[tensionId]-45)*.024+(ext[padId]-35)*.014:
            mountFor(profile,ext)==1?1.5:-.65;
        // The fitted losses already include most of the player's hand damping.
        auto fit=reference();
        if((nativeBarrio()||(fit&&bells[profile].handheld))&&mountFor(profile,ext)==1)mountLoss*=.16;
        // Early contact losses relax as the stick and shell separate.
        // Average the exponential over one damping update, in seconds.
        const double tau=.024*timeScale*p[1]/.65;
        const double fast=fit&&age<rate*tau*7?
            std::exp(-double(age)/(rate*tau))*(-std::expm1(-128/(rate*tau)))*rate/128:0.;
        mountLoss+=ext[dentId]*.004*1;
        for(unsigned i=0;i<16;i++){
            const double area=handAreaValue*.01;
            sensitivity[i]=(fit?fit->gripScale:1.)*(24.+28.*area)*(1.+.75*std::sin((handY-50)*.03*modeOrder[i]+(handX-50)*.02*(i%3+1)));
            damping[i]=std::exp(-std::max(0.,mountLoss+(fit?fast*fit->modes[i].early:0.))/rate);
        }
    }

    // Approximate signed bending shapes on a tapered wall. Existing profiles
    // supply the two measured/designed endpoints, not a sampled XY grid.
    // A narrower side drives the two polarizations differently. Evaluate only
    // at contact, leaving all previously deposited energy in the same bank.
    double bodyWeight() const {
        double y=std::min(1.,point.y/(127.*.72));
        return y*y*(3-2*y);
    }
    void exciteSurface(double angle){
        const double x=point.x/127.-.5,y=point.y/127.,blend=bodyWeight();
        const pm::engines::strike::Projection direction(angle);
        const double turn=(127-point.x)*(pi/2)/127.;
        const auto* fit=reference();
        for(int i=0;i<16;++i){
            double mouth=1.,body=i==0?.055:i<3?.25:.95*bells[profile].bodyGain;
            if(fit){
                mouth=fit->modes[i].mouth;body=fit->modes[i].body;
            }else if(nativeBarrio()){
                mouth=1.85*barrioModes[i].mouth;body=1.77*barrioModes[i].body;
            }
            double order=modeOrder[i];
            auto wall=[&](double offset,bool side){
                double across=pi*offset*(.64+.24*order)*(side?.72:1.);
                double along=pi*y*(.12+.13*(order-1));
                double phase=(i%2?1:-1)*(.14+.03*order)+(side?.53:0.);
                double normal=std::cos(across+phase)*std::cos(along);
                double tangent=std::sin(across+phase)*std::cos(along);
                double gain=side?(i%2?1.12:.64):1.;
                return gain*((1-blend)*mouth+blend*body)*direction(normal,.45*tangent);
            };
            // Rotate the contact normal between the two edge mode shapes.
            // Both seams share the exact flat-wall calculation, including sign.
            if(point.face==foundry::Areas::bend){
                if(!point.x)coupling[i]=wall(.5,true);
                else if(point.x==127)coupling[i]=wall(-.5,false);
                else coupling[i]=wall(-.5,false)*std::cos(turn)+wall(.5,true)*std::sin(turn);
            }else coupling[i]=wall(x,point.face==foundry::Areas::side);
        }
    }
    bool spatialMic=false;
    double pickup(int order)const{
        if(spatialMic)return 1;
        return std::sqrt(45/(15+p[32]))/(1+order*(p[33]*.002+(p[32]-30)*.0002));
    }
    double prevGrip=-1;
    double prevHz=0,prevDecay=0,prevRate=0,gain=0;
    void configure(double rate) {
        if(previous==profile && prevHz==p[0] && prevDecay==p[1] && prevRate==rate) return;
        previous=profile;
        const auto& shell=bells[profile];auto mat=materials[materialOf(p)];
        // Approximate sheet mass from the shell perimeter. Keep measured
        // amplitude ratios independent of the factory profile.
        const auto bankFit=reference();
        const bool measured=p[36]&&measurement[1]>0;
        const double stock=shell.bank?shell.size.stock():bells[0].size.stock();
        const double responseScale=measured?1.:
            std::sqrt(stock/(shellSize(p).stock()*mat.density));
        const double hz=displayed(0,p[0],profile)*tuneScale,seconds=displayed(1,p[1],profile)*timeScale;
        prevHz=p[0]; prevDecay=p[1]; prevRate=rate;
        for(unsigned i=0;i<16;++i) {

            auto& r=bank[i];
            if(measured&&i>=8){r={};continue;}
            const float* fit=measurement+4*(i%8);
            double baseHz,t60,drive;
            if(measured){
                baseHz=fit[0]*p[0]/540*tuneScale;
                t60=fit[2]*p[1]/.65*timeScale;
                drive=fit[1];
            }else if(bankFit){
                const auto& mode=bankFit->modes[i];
                baseHz=mode.hz/shell.hz*hz;
                t60=seconds/shell.seconds*mat.life*6.907755/mode.loss*(mode.hz<1300?1.:mat.highLife);
                drive=mode.hz<1300?1.:mat.brightness;
            }else{
                baseHz=barrioModes[i].hz/shell.hz*hz;
                t60=seconds/shell.seconds*mat.life*6.907755/barrioModes[i].loss*(i<5?1.:mat.highLife);
                drive=i<5?1.:mat.brightness;
            }
            double shape=shellPitch(p,i)*(1-.00021*(all[tempId]-20)
                +.00017*(ext[asymId]-5)*(i%2?1:-1)-.00013*ext[dentId]*(1+i%4)
                +(mountFor(profile,ext)==0?.00008*(ext[tensionId]-45):-.003)+(nativeBarrio()||(bankFit&&shell.handheld)?.003:0.));
            const double f=baseHz*shape*(1-.00012*p[26]*(i%3))/rate;
            if(f>=.48) { r={}; continue; }
            // Exact damped rotation, with decay specified as time to -60 dB.
            const double loss=std::exp(-6.907755/(rate*t60/(1+p[26]*.012)));
            r.c=loss*std::cos(2*pi*f);
            r.s=loss*std::sin(2*pi*f);
            r.drive=responseScale*drive*pickup(i)*std::min(1.,(.48-f)/.08);
        }
        damp(lastNote,rate);
    }
    // Every event deposits a fresh, bounded compression pulse at the position
    // reached by the mallet. Rebounds never replay a copied audio impulse.
    void deposit(const pm::engines::strike::ContactEvent& event,double rate){
        const auto anchor=point;
        const double x=point.x+127000*event.x/contactWidth;
        const double y=point.y+127000*event.y/contactLength;
        if(x<0||x>127||y<0||y>127){nextContact=contacts.count;return;}
        point.x=static_cast<unsigned char>(std::lround(x));point.y=static_cast<unsigned char>(std::lround(y));
        lastContact=point;
        if(contactAge)hitCode=((hitCode^1024u)&~(127u<<11))|(unsigned(point.y)<<11);
        exciteSurface(contactAngle);
        const double overlap=foundry::lipOverlap(point,contactLength,p[20],gesture[lipRadius],contactAngle);
        const double slide=std::tanh(event.tangentSpeed/(event.normalSpeed+.05));
        const double strength=contactScale*event.normalSpeed*.5;
        for(int j=0;j<16;j++){
            // Edge coupling varies continuously with geometric overlap.
            coupling[j]*=1+overlap*.65*j/15.;
            coupling[j]*=1+energy*(nativeBarrio()&&j<5?0:j)*.065;
            if(p[36]&&measurement[1]>0&&j<8){
                double ref=.18+.82*std::cos(modeOrder[j]*.27*.4*pi);
                coupling[j]*=(lastVelocity+(1-lastVelocity)*measurement[j*4+3])/std::max(.34,std::abs(ref));
            }
        }
        double brightness=materials[materialOf(p)].brightness;
        auto fit=reference();double blend=bodyWeight();
        double noise=fit?fit->mouthNoise+(fit->bodyNoise-fit->mouthNoise)*blend:.22+.025*blend;
        contactBand.start(rate,strength*pickup(12)*brightness*(noise+overlap*.1+slide*contactFriction*.2),contactHardness,point.y/127.);
        pm::engines::strike::addPulse(impacts,cursor,coupling,contactSpan,strength,
            contactFriction*slide,[](unsigned j){return j%2?1:-1;});
        point=anchor;
    }
    void strike(int note,double velocity,double rate,bool=false) {
        using namespace foundry::execution;
        Recipe q;for(int f=0;f<Fields;f++)q.v[f]=specs[f].initial;
        if(execution)q=*execution;
        else if(note==60)q.closeHand();
        const double previousGrip=opening.active?std::clamp(opening.grip+hand,0.,1.):0;
        contacts={};nextContact=contactAge=0;bounce=0;
        handX=q[GripX];handY=q[GripY];handAreaValue=q[GripArea];gripOffset=hand=0;
        opening.start(q,previousGrip);
        if(note==60){
            contactBand.remaining=0;hitCode=((hitCode^1024u)&1024u)|(4u<<7);damp(56,rate);
            for(auto& frame:impacts)for(double& f:frame)f=0;
            return;
        }
        awake=int(rate*8);age=0;
        if(!point.face)point={foundry::Areas::front,64,static_cast<unsigned char>(q[Y])};
        lastVelocity=velocity;gripOffset=0;
        contactAngle=q[Angle]*pi/180.;
        contactHardness=std::clamp(.01*p[2]-responseModel.soft,0.,1.);
        contactHardness=std::clamp(contactHardness*(1-.004*p[22]),0.,1.);
        energy=velocity*velocity*p[37]*.01;
        response=unsigned(contactHardness*255+.5)|(unsigned(q[Grip]*2.55+.5)<<8)|(128u<<16);
        ring=unsigned(p[0]*tuneScale+.5)|(unsigned(p[1]*timeScale*1000+.5)<<10);
        damp(56,rate);
        hitCode=((hitCode^1024u)&1024u)|unsigned(velocity*127+.5)|(unsigned(point.y)<<11)|
            (unsigned((q[Angle]+15)*.5+.5)<<18);
        const double soft=1-contactHardness;
        const double tip=materials[materialOf(p)].contact*bells[profile].contact*(profile<classicCount?.75:1.);
        const double compression=tip*(.00007+.0011*soft*soft)*(1.2-.3*velocity)*
            std::sqrt(p[19]/60.)*std::sqrt(p[20]/20.)*(1+.006*ext[flexId])*(1+.2*q[ContactPoint]);
        contactSpan=std::clamp(rate*compression,2.,511.);
        contactScale=std::sqrt(p[19]/60.)*hitGain;
        if(auto shell=reference()){
            const double exponent=shell->contactExponent+bodyWeight()*shell->bodyExponentOffset;
            if(exponent!=0)contactScale*=std::pow(std::max(.08,velocity)/.8,exponent);
        }
        contactFriction=ext[frictionId]*.01;
        auto geometry=shellSize(p);contactWidth=geometry.width;contactLength=geometry.length;
        pm::engines::strike::ContactMotion motion;
        motion.normalSpeed=2*velocity;motion.tangentialSpeed=q[MotionSpeed]*.01;
        motion.direction=q[MotionDirection]*pi/180.;motion.followThrough=q[FollowThrough];
        if(q[WithdrawOn]){motion.withdrawAfter=q[WithdrawDelay]*.001;motion.withdrawal=q[WithdrawAcceleration];}
        motion.restitution=p[21]*.0085;motion.friction=contactFriction;motion.contactTime=compression;
        contacts=pm::engines::strike::resolveContacts(motion);
        rise=riseLength=int(rate*(nativeBarrio()?.020-.008*bodyWeight():.001));
        if(contacts.count){deposit(contacts.contacts[0],rate);nextContact=1;}
    }

    unsigned heat() const {
        unsigned code=0;
        for(int j=0;j<4;j++){
            double e=0;
            for(int i=j;i<16;i+=4)e+=bank[i].x*bank[i].x+bank[i].v*bank[i].v;
            code|=unsigned(std::min(63.,63*std::sqrt(std::sqrt(e))))<<(6*j);
        }
        return code;
    }
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    pm::model::Gesture player;
    double tick(double rate,double target){
        radiation={};
        ++age;
        ++contactAge;
        if(nextContact<contacts.count&&contactAge>=contacts.contacts[nextContact].time*rate){
            const auto event=contacts.contacts[nextContact++];deposit(event,rate);
        }
        if(!awake){if(opening.active)opening.advance(1./rate);gain=target;return 0;}
        --awake;
        if(age%128==0&&age<rate*3&&(mountFor(profile,ext)==1||
           (reference()&&age<rate*.024*8*timeScale*p[1]/.65)))damp(lastNote,rate);
        double sum=contactBand.tick();
        radiation={sum,0,0,0};
        double handWeight=0;
        if(opening.active){
            opening.advance(1./rate);
            double grip=std::clamp(opening.grip+hand,0.,1.);
            handWeight=grip*std::sqrt(grip)/rate;
        }
        energy*=1-90/rate;
        for(int i=0;i<16;i++){
            auto& r=bank[i];
            if(i<3)r.v-=energy*.012*r.s*r.x*r.x*r.x/(1+r.x*r.x);
            double decay=damping[i];
            if(opening.active){
                // exp(-x) to third order for small per-sample losses.
                double x=handWeight*sensitivity[i];
                decay*=x<.02?1-x*(1-x*(.5-x/6)):std::exp(-x);
            }
            responseModel.rotate(r.x,r.v,i,r.s);
            double part=r.step(impacts[cursor][i],decay);
            sum+=part;
            if(i<2)radiation.port+=part;
            else if(i<8)radiation.body+=part;
            else radiation.shell+=part;
            impacts[cursor][i]=0;
        }
        cursor=(cursor+1)&511;
        gain+=(target-gain)*200/rate;
        if(cursor==0&&nextContact>=contacts.count){
            double remaining=0;
            for(auto& r:bank)remaining+=std::abs(r.x)+std::abs(r.v);
            if(remaining<1e-8&&age>512)awake=0;
        }
        if(!awake)for(auto& r:bank)r.x=r.v=0;
        double level=gain;
        if(rise>0){level*=1.-double(rise)/riseLength;sum*=1.-double(rise)/riseLength;--rise;}
        radiation=radiation.scaled(level);
        return sum*gain;
    }
};
struct Engine {
    pm::dsp::studio::Rack<maxSlots> studio{.87,.84,1.06};
    pm::acoustic::CrossPickup<maxSlots> crossPickup;
    bool crossDirty=true;
    unsigned migratedLevels=0,presetChanges=0,hardnessWrites=0,presetUpdates=0;bool migratedRoom=false;
    void resolveMalletPresets(){
        for(int b=0;b<maxSlots;b++)if((presetChanges&(1u<<b))&&!(hardnessWrites&(1u<<b))){
            a[baseFor(b)+2]=foundry::canonical::malletHardness[int(a[baseFor(b)+18])];presetUpdates|=1u<<b;
        }
        presetChanges=hardnessWrites=0;
    }
    void migrateLegacy(bool importState=true){
        resolveMalletPresets();
        if(importState)for(int b=0;b<maxSlots;b++){
            auto* p=a+baseFor(b);
            const int id=foundry::execution::trimMigrationId(b);
            const float encoded=executionData.v[id-foundry::execution::first],previous=encoded?encoded-49:0;
            if(p[38]!=previous){p[4]=std::clamp(p[4]+p[38]-previous,controls[4].low,controls[4].high);executionData.set(id,p[38]+49);migratedLevels|=1u<<b;}
        }
        if(a[spaceId]){
            // Import the old environment as one explicit synthetic room. Its
            // historical spacing/pan approximation is intentionally retired.
            constexpr int types[]={0,1,2,3,0};
            studio.global[pm::dsp::studio::space]=types[int(a[spaceId])];
            studio.global[pm::dsp::studio::impulse]=a[roomId];
            studio.global[pm::dsp::studio::early]=a[roomId]*.5f;
            a[spaceId]=0;migratedRoom=true;
        }
    }
    template<class Write>void drainCanonicalChanges(Write write){
        for(int b=0;b<maxSlots;b++){
            if(migratedLevels&(1u<<b)){write(baseFor(b)+4,a[baseFor(b)+4]);write(foundry::execution::trimMigrationId(b),executionData.v[foundry::execution::trimMigrationId(b)-foundry::execution::first]);}
            if(presetUpdates&(1u<<b))write(baseFor(b)+2,a[baseFor(b)+2]);
        }
        migratedLevels=presetUpdates=0;
        if(migratedRoom){
            write(spaceId,0.f);
            for(int f:{pm::dsp::studio::space,pm::dsp::studio::impulse,pm::dsp::studio::early})write(parameterCount+int(pm::dsp::studio::microphone)+f,studio.global[f]);
            migratedRoom=false;
        }
    }
    void prepareCross(double rate){
        crossPickup.begin(rate,slots(a),331.3+.606*a[tempId]);
        for(int b=0;b<slots(a);b++){
            auto size=shellSize(voices[b].p);
            double stagger=a[layoutId]==1?(b%2?.17:-.24):a[layoutId]==2?(b==0||b==slots(a)-1?.14:-.25):0;
            // Same physical rack spacing as Art: one model unit is 95 mm.
            pm::acoustic::Vec center{(b-(slots(a)-1)*.5)*2.02*9.5,(1.23-size.length/(1.99*95)+stagger)*9.5,0};
            auto& one=studio.field.input[b];auto& two=studio.other.input[b];
            crossPickup.place(b,center,one.scene,one.placement,one.cm,one.angle,false,studio.physical(b));
            crossPickup.place(b,center,one.scene,two.placement,two.cm,two.angle,true,studio.slot[b][pm::dsp::studio::polarB]!=0);
        }
        crossPickup.trace();crossDirty=false;
    }
    pm::play::Controls displacement;
    foundry::execution::Data executionData;
    foundry::execution::Book book()const{return foundry::execution::book(a,slots(a),executionData);}
    float a[parameterCount]{};
    pm::dsp::Performance randomizer[maxSlots];
    Voice voices[maxSlots];
    foundry::Contact aim[16]{};
    foundry::Auditions auditions;
    struct Preview {int part;foundry::execution::Recipe recipe;};
    pm::audio::EventQueue<Preview,16> executionPreviews;
    // Coalesce UI notifications only. Apply every event at its sample offset.
    unsigned gestureChanges[maxSlots]{};
    uint64_t changedCCs=0;
    void performanceCC(int channel,int cc,int value,double rate){
        // Position belongs to the incoming channel. The note still selects
        // the bell. This also works with channel 10 and a one-bell rack.
        foundry::aimControl(aim[channel],cc,value);
        if(channel>=slots(a))return;
        if(int field=gestureCCField(cc);field>=0&&a[gestureId(channel,gestureCCs)]){
            int id=gestureId(channel,field);
            for(int i=mapStart;i<cpuMeter;i++)if(learnTarget(int(a[i]))==id)return;
            a[id]=gestureCCValue(field,value);
            gestureChanges[channel]|=1u<<field;
            return;
        }
        for(int j=0;j<3;j++){
            auto mapping=performanceCCs[j];
            if(mapping.number!=cc)continue;
            int id=baseFor(channel)+mapping.field;
            for(int i=mapStart;i<cpuMeter;++i)if(learnTarget(int(a[i]))==id)return;
            auto c=controls[mapping.field];
            float next=c.low+(c.high-c.low)*value/127.f;
            if(mapping.field==8)voices[channel].moveGrip(next);
            if(next==a[id])return;
            a[id]=next;
            changedCCs|=uint64_t(1)<<(3*channel+j);
            // Position and angle are sampled at impact. Grip changes loss
            // immediately without resetting the ringing shell's state.
            auto& v=voices[channel];
            if(mapping.field==8){v.prevGrip=next;v.damp(v.lastNote,rate);}
            return;
        }
    }
    double phrasePhase=0,phraseVelocity=1;
    int phraseStep=-1;
    bool followHost=false;
    void stopPhrase(){
        a[phraseMeter]=0;phrasePhase=0;phraseStep=-1;followHost=false;
        for(auto& v:voices)v.wait=v.after=0;
    }
    // Eight subdivisions per bar. First half is the three side.
    void phraseStroke(int stepIndex,double rate){
        constexpr const char* lines[]={"O.ttO.ttO.t.O.tt",".tTOO.tTO.T.OttT"};
        int id=int(a[phraseMeter])-1;
        int n=(stepIndex+((id&1)?0:8))%16;
        for(int part=0;part<2;part++){
            if(id/2!=2&&id/2!=part)continue;
            char c=lines[part][n];if(c=='.')continue;
            if(part&&slots(a)==1&&id/2==2)continue;
            int b=part?std::min(3,slots(a)-1):0,art=c=='O'?0:c=='T'?2:1;
            double vel=phraseVelocity*((art==0?.92:art==2?.74:.56)+(n%4==0?.06:0));
            auto& v=voices[b];
            int delay=0;
            if(delay){v.wait=delay;v.pending=56+art;v.queuedVelocity=vel;}
            else hit(b,art,vel,rate);
        }
    }
    double phase=0;
    int64_t step=-1;
    Engine(){studio.options.instrumentOwned=true;for(int i=0;i<total;i++)a[i]=spec(i).start;activate();}
    void activate(){
        migrateLegacy();
        studio.clear();crossPickup.clear();crossDirty=true;
        displacement.reset();
        stopPhrase();phase=0;step=-1;
        std::fill_n(aim,16,foundry::Contact{});
        auditions.drain([](auto){});executionPreviews.drain([](auto){});
        meterFrames=0;peakHold=cpuAvg=0;
        pos=0;bridge=0;
        for(auto& d:delays)std::fill_n(d,2048,0);
        for(int b=0;b<maxSlots;b++){
            auto& v=voices[b];v=Voice{};v.reset(a,b);randomizer[b].seed(0x30c12,b);
            v.profile=int(v.p[6]);v.seed+=b*17239;
            v.gain=v.p[35]?0:std::pow(10.,v.p[4]/20.);
        }
    }
    float getParameterValue(int i)const{
        if(i>=foundry::execution::first&&i<foundry::execution::end)return executionData.v[i-foundry::execution::first];
        if(i>=total&&i<total+maxSlots)return voices[i-total].lastContact.pack();
        if(i<0||i>=parameterCount)return 0;
        if(slotOf(i)<0||!meter(i))return a[i];
        auto& v=voices[slotOf(i)];
        if(fieldOf(i)==16&&v.opening.active)
            return (v.response&~0xff00u)|(unsigned(255*std::clamp(v.opening.grip+v.hand,0.,1.)+.5)<<8);
        return fieldOf(i)==5?v.hitCode:fieldOf(i)==16?v.response:fieldOf(i)==17?v.ring:v.heat();
    }
    void setParameterValue(int i,float x){
        if(i>=foundry::execution::first&&i<foundry::execution::end){executionData.set(i,x);return;}
        if(i>=Depths::end&&i<parameterCount){a[i]=std::isfinite(x)?clean(i,x):0;return;}
        if(i>=Depths::first&&i<parameterCount){a[i]=Depths::clean(i,x);return;}
        if(i<0||i>=total||meter(i)||!std::isfinite(x))return;
        if(i==slotsId&&clean(i,x)!=a[i]){
            for(int b=int(clean(i,x));b<slots(a);b++){
                auto& v=voices[b];v.wait=v.after=v.bounce=v.awake=0;v.contacts={};v.nextContact=0;v.contactBand.remaining=0;
                v.opening={};
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                std::fill_n(delays[b],2048,0.f);studio.reset(b);v.previousSample=0;
            }
        }
        if(slotOf(i)>=0&&fieldOf(i)==8&&a[i]!=clean(i,x))voices[slotOf(i)].moveGrip(clean(i,x));
        a[i]=clean(i,x);
        if(slotOf(i)>=0){if(fieldOf(i)==18)presetChanges|=1u<<slotOf(i);if(fieldOf(i)==2)hardnessWrites|=1u<<slotOf(i);}
        if(i>=gestureStart){
            if(gestureField(i)==handArea)voices[(i-gestureStart)/gestureFields].prevRate=0;
            return;
        }
        if(slotOf(i)>=0){
            auto& v=voices[slotOf(i)];
            v.profile=int(v.p[6]);v.prevRate=0;
        }else if(i>=cal)for(auto& v:voices)v.prevRate=0;
    }
    void radiation(int i){
        crossDirty=true;
        if(studio.physical(i)){
            auto& v=voices[i];auto size=shellSize(v.p);
            double position=((v.hitCode>>11)&127)/127.;
            auto q=v.lastContact.face?v.lastContact:v.point;
            studio.emit(i,pm::acoustic::bell({(size.width+2*size.wall)/20,size.length/20,
                (size.depth+2*size.wall)/20},q.face,q.face?q.x/127.:.5,
                q.face?q.y/127.:((v.lastNote==57||v.lastNote==58)?.40:.03)+.46*position));
        }
    }
    void execute(int b,foundry::execution::Recipe q,int channel,double incoming,double rate){
        using namespace foundry::execution;
        if(b<0||b>=slots(a))return;
        resolveMalletPresets();
        auto& voice=voices[b];
        if(studio.rate!=rate)studio.begin(rate);
        auto& rng=randomizer[b];displacement.select(book().mode());
        if(q[Action]){
            for(int f:{Grip,Release})q.set(f,rng.apply(q[f],specs[f].low,specs[f].high,q[specs[f].variation]));
            voice.execution=&q;voice.strike(60,0,rate);voice.execution=nullptr;return;
        }
        voice.player=studio.perform(b,true);voice.responseModel=studio.emitters[b].response;
        // One player stage: unique fatigue/momentum/accent controls join the
        // shared hand/style result here, before a single velocity variation.
        if(voice.age>rate*.65)voice.runLength=0;
        double recovery=std::max(0.,1-voice.age/(rate*.55));
        double fatigue=a[169]*.004*std::min(1.,voice.runLength/31.);
        double momentum=a[167]*.0035*recovery*voice.lastVelocity;
        double accent=a[168]*.010*((q[VelocitySource]?q[foundry::execution::Velocity]/127.:incoming)-.6);
        voice.player.power*=(1+momentum)*(1+accent)*(1-fatigue);++voice.runLength;
        studio.emitters[b].timing*=a[170]*.01;

        if(voice.responseModel.restart){
            for(auto& m:voice.bank)m.x=m.v=0;
            for(auto& pulse:voice.impacts)std::fill_n(pulse,16,0.);
        }
        // Precedence: recipe -> channel offsets -> player -> one variation draw.
        // The resolved event is local; stored profile/default values never move.
        q.set(X,q[X]+(channel>=0?displacement.delta(channel,0):0)+voice.player.dx);
        q.set(Y,q[Y]+(channel>=0?displacement.delta(channel,1):0)+voice.player.dy);
        q.set(Angle,q[Angle]+voice.player.tilt*180/pi);
        int x=q[X],y=q[Y];double angle=q[AreaAngle]*pi/180,c=std::cos(angle),sn=std::sin(angle);
        for(int attempt=0;attempt<64;attempt++){
            double u=rng.draw(),v=rng.draw();if(!q[Shape]&&u*u+v*v>1)continue;
            double dx=u*q[XVar]*1.27,dy=v*q[YVar]*1.27,px=x+c*dx-sn*dy,py=y+sn*dx+c*dy;
            if(px<0||px>127||py<0||py>127)continue;
            q.set(X,px);q.set(Y,py);break;
        }
        for(int f:{Angle,Grip,Release})q.set(f,rng.apply(q[f],specs[f].low,specs[f].high,q[specs[f].variation]));
        double velocity=rng.apply((q[VelocitySource]?q[foundry::execution::Velocity]/127.:incoming)*voice.player.power,1./127.,1.,q[VelocityVar]);
        foundry::Areas::Face faces[]={foundry::Areas::front,foundry::Areas::bend,foundry::Areas::side};
        float control[stride],partValues[perBell];auto p=voice.p;auto partPointer=voice.ext;
        std::copy_n(p,stride,control);std::copy_n(partPointer,perBell,partValues);
        control[21]=rng.apply(p[21],0,100,a[Depths::id(21,b)]);
        for(int f:{frictionId,flexId})partValues[f]=rng.apply(partPointer[f],parts[f].low,parts[f].high,a[Depths::id(200+f,b)]);
        // Creative per-hit pitch/decay/output variation is separate from the
        // immutable bell/mallet definition, and sampled exactly once.
        for(int field:{0,1,2,4}){
            int depth=field==0?10:field==1?11:field==2?12:15;
            auto spec=controls[field];control[field]=rng.apply(p[field],spec.low,spec.high,p[depth]);
        }
        voice.tuneScale=control[0]/p[0];voice.timeScale=control[1]/p[1];
        control[0]=p[0];control[1]=p[1];voice.hitGain=std::pow(10.,(control[4]-p[4])/20.);
        voice.p=control;voice.ext=partValues;voice.prevRate=0;voice.configure(rate);voice.execution=&q;
        voice.point={faces[q[Face]],(unsigned char)q[X],(unsigned char)q[Y]};
        voice.strike(56,velocity,rate);
        voice.execution=nullptr;voice.p=p;voice.ext=partPointer;
        radiation(b);couple(b,velocity,rate);
    }
    foundry::execution::Recipe auditionRecipe(int b,int art,foundry::Contact point={})const{
        using namespace foundry::execution;
        constexpr int recipeIndex[]={0,2,1,6,0};
        auto q=book().recipe(recipeIndex[std::clamp(art,0,4)]);
        q.v[Action]=art==4;
        // The fifth key closes the hand. The open-mouth recipe supplies
        // location only. Authored MIDI recipes go directly to execute().
        if(art==4)q.closeHand();
        auto p=a+baseFor(b);
        q.v[Angle]=int(p[9]);q.v[AngleVar]=int(p[13]);
        q.v[VelocityVar]=int(a[Depths::id(::Velocity,b)]);
        // Main map is a separate, labeled audition context. Key profiles are
        // not modified merely because the player explores the surface.
        if(point.face){
            q.v[X]=point.x;q.v[Y]=point.y;q.v[Face]=point.face==foundry::Areas::front?0:point.face==foundry::Areas::bend?1:2;
            q.v[XVar]=int(a[Depths::id(TargetX,b)]);q.v[YVar]=int(a[Depths::id(TargetY,b)]);q.v[Shape]=int(a[shapeId(b)]);
        }
        return q;
    }
    void hit(int b,int art,double vel,double rate,foundry::Contact point={},const pm::play::Profile* profile=nullptr){
        if(b<0||b>=slots(a))return;
        auto q=auditionRecipe(b,art,point);
        if(profile){using namespace foundry::execution;
            q.v[Grip]=(*profile)[pm::play::Pressure];q.v[GripVar]=(*profile)[pm::play::PressureSpread];q.v[Release]=(*profile)[pm::play::Release];
            q.v[XVar]=q.v[YVar]=0; // Legacy adapter receives an already-resolved point.
        }
        execute(b,q,-1,vel,rate);
    }
    void couple(int b,double vel,double rate){
        if(!studio.options.linked()||!a[163])return;
        for(int j=0;j<slots(a);j++)if(j!=b){
            auto& v=voices[j];v.awake=int(rate*6);
            for(int i=0;i<3;i++){
                double delta=(voices[b].bank[0].s-v.bank[i].s)*rate/800;
                v.bank[i].v+=v.bank[i].drive*vel*a[163]*.0008/(1+delta*delta);
            }
        }
    }
    float delays[maxSlots][2048]{};
    unsigned pos=0;
    double cpuAvg=0,peakHold=0;
    int meterFrames=0;
    double bridge=0;
    void groove(int n,double rate,double lead){
        for(int b=0;b<slots(a);b++){
            auto stroke=score(a,n,b,sectionFor(a,n));
            if(!stroke.velocity)continue;
            auto& v=voices[b];
            double jitter=0;
            int delay=int(lead+rate*.001*(stroke.ms+jitter));
            if(v.wait&&delay>=v.wait){
                v.after=delay+1-v.wait;v.afterNote=56+stroke.art;v.afterVelocity=stroke.velocity/127.;
            }else if(delay>0){v.wait=delay+1;v.pending=56+stroke.art;v.queuedVelocity=stroke.velocity/127.;}
            else hit(b,stroke.art,stroke.velocity/127.,rate);
        }
    }
    template<class Event>
    void run(const float**,float** out,unsigned frames,const Event* events,unsigned count,
             double rate=48000,double bpm=0,double beat=0,bool playing=true,bool multi=false){
        changedCCs=0;std::fill_n(gestureChanges,maxSlots,0u);
        auto begin=std::chrono::steady_clock::now();
        double peak=0;
        migrateLegacy(false);
        studio.bpm=bpm>0?bpm:a[161];studio.begin(rate);
        double transfer,master,phraseIncrement,increment;
        double gain[maxSlots],left[maxSlots],right[maxSlots],width[maxSlots];
        bool running;
        // Learned CCs can precede a note in the same block. Refresh the
        // same cached controls as a host write without restarting the clock.
        auto refresh=[&](unsigned frame){
            transfer=double(studio.options.linked())*a[linkId]*.000006*(1-.32*a[standId])*(1-.12*a[layoutId]);
            bool sync=a[162]==2&&bpm>0;
            running=a[162]&&(a[162]!=2||playing);
            phraseIncrement=(bpm>0&&a[162]!=1?bpm:a[161])/(30*rate);
            increment=(sync?bpm:a[161])/(30*rate);
            if(sync){
                double hostPhase=beat*2+frame*increment;
                if(std::abs(phase-hostPhase)>.01&&!a[phraseMeter]){
                    step=-1;for(auto& v:voices)v.wait=v.after=0;
                }
                phase=hostPhase;
            }
            if(!running){phase=0;step=-1;if(!a[phraseMeter])for(auto& v:voices)v.wait=v.after=0;}
            for(int i=0;i<slots(a);i++){
                auto& v=voices[i];
                if(v.spatialMic!=studio.physical(i)){
                    v.spatialMic=studio.physical(i);v.prevRate=0;
                }
                v.configure(rate);
                v.responseModel.update(studio.options,i,rate);
                studio.prepare(i,int(v.ext[micId]),v.p[32],v.p[33],1,i,331.3+.606*a[tempId]);
                radiation(i);
                gain[i]=v.p[35]?0:std::pow(10.,v.p[4]/20.);
                if(!v.awake)v.gain=gain[i];
                left[i]=std::sqrt(1-v.p[31]*.01);right[i]=std::sqrt(1+v.p[31]*.01);
                width[i]=v.p[34]*.01;
            }
            master=.48*std::pow(10.,a[171]/20.);
        };
        if(followHost&&!playing)stopPhrase();
        refresh(0);
        if(frames)executionPreviews.drain([&](Preview event){execute(event.part,event.recipe,-1,112./127.,rate);});
        if(frames)auditions.drain([&](foundry::SurfaceStrike event){
            int b=event.action/5;
            if(event.action<0||b>=slots(a)||!event.velocity)return;
            voices[b].wait=voices[b].after=0;
            hit(b,event.action%5,event.velocity/127.,rate,event.point);
        });
        if(multi)for(int b=slots(a);b<maxSlots;b++){
            int channel=2*(b+(b>=4));
            std::fill_n(out[channel],frames,0.f);std::fill_n(out[channel+1],frames,0.f);
        }
        unsigned e=0;
        for(unsigned t=0;t<frames;t++){
            while(e<count&&events[e].frame<=t){
                auto& ev=events[e++];auto d=ev.data;
                if(ev.size<2)continue;
                int s=d[0]&240,k=d[1],offset=midiAction(a,k);
                if(s==176&&ev.size>=3&&k==121)displacement.receive(book().mode(),d[0]&15,k,0);
                if(s==176&&ev.size>=3&&k==121)aim[d[0]&15]={};
                if(s==176&&ev.size>=3&&k<120){
                    a[ccMeter]=float(((int(a[ccMeter])/16384+1)%1024)*16384+k*128+d[2]);
                    if(int target=Depths::find(a,k);target>=0){
                        setParameterValue(target,(d[2]&127)*100.f/127.f);
                        continue;
                    }
                    bool mapped=false;
                    for(int j=mapStart;j<cpuMeter;j++){
                        int code=int(a[j]),target=learnTarget(code);
                        if(target>=0&&code%128==k){
                            auto c=spec(target);
                            if(target>=gestureStart){
                                int field=gestureField(target);
                                setParameterValue(target,gestureCCValue(field,d[2]&127));
                                gestureChanges[(target-gestureStart)/gestureFields]|=1u<<field;
                            }else setParameterValue(target,c.low+(c.high-c.low)*d[2]/127.f);
                            mapped=true;
                        }
                    }
                    if(mapped){refresh(t);continue;}
                    displacement.receive(book().mode(),d[0]&15,k,d[2]&127);
                    performanceCC(d[0]&15,k,d[2]&127,rate);
                }
                if(s==144&&ev.size>=3&&d[2]){
                    auto r=book().route(k);
                    if(r.silent())continue;
                    if(r.assigned()){
                        voices[r.part].wait=voices[r.part].after=0;
                        execute(r.part,book().recipe(r.index),d[0]&15,(d[2]&127)/127.,rate);
                        continue;
                    }
                    if(offset>=phraseBase){
                        stopPhrase();a[phraseMeter]=offset-phraseBase+1;
                        phraseVelocity=d[2]/127.;followHost=playing&&bpm>0&&a[162]!=1;
                        continue;
                    }
                    if(offset<0){if(a[legacyMap]!=1)continue;offset=0;}
                    int b=offset/5;voices[b].wait=voices[b].after=0;
                    hit(b,offset%5,d[2]/127.,rate,aim[d[0]&15]);
                }else if(s==208||(ev.size>=3&&((s==176&&k==64)||s==160))){
                    for(int b=0;b<slots(a);b++)if(s!=160||(offset>=0&&offset<phraseBase&&offset/5==b)){
                        auto& v=voices[b];v.hand=(s==208?k:d[2])/127.;v.damp(v.lastNote,rate);
                    }
                }else if(s==176&&(k==123||k==120)){
                    if(k==120){studio.clear();studio.begin(rate);refresh(t);}
                    stopPhrase();for(int b=0;b<slots(a);b++)hit(b,4,0,rate);
                }
            }
            if(a[phraseMeter]){
                int index=int(phrasePhase+1e-8);
                if(index>=16)stopPhrase();
                else{
                    if(index!=phraseStep){phraseStep=index;phraseStroke(index,rate);}
                    phrasePhase+=phraseIncrement;
                    if(running){step=int64_t(std::floor(phase+1e-8));phase+=increment;}
                }
            }
            if(running&&!a[phraseMeter]){
                int64_t index=int64_t(std::floor(phase+.5));
                if(index!=step){
                    step=index;
                    if(index>=phase-increment*1.01)
                        groove(int((index%26880+26880)%26880),rate,std::max(0.,(index-phase)/increment));
                }
                phase+=increment;
            }
            double l=0,r=0,raw[maxSlots],sum=0,motion=0;pm::model::Emission emissions[maxSlots];
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];
                if(v.wait&&!--v.wait){
                    hit(b,v.pending-56,v.queuedVelocity,rate);
                    v.wait=v.after;v.after=0;v.pending=v.afterNote;v.queuedVelocity=v.afterVelocity;
                }
                if(transfer&&mountFor(v.profile,v.ext)!=1){
                    double f=transfer*(1-v.ext[padId]*.01);
                    if(std::abs(bridge*f)>1e-8)v.awake=std::max(v.awake,512);
                    v.bank[0].v+=f*(bridge-v.bank[0].v);
                    motion+=v.bank[0].v/std::max(4,slots(a));
                }
                auto priorContact=v.lastContact;
                raw[b]=v.tick(rate,gain[b]);
                if(v.lastContact!=priorContact)radiation(b);
                emissions[b]=studio.source(b,raw[b],v.radiation);
                raw[b]=emissions[b].sum();sum+=raw[b];
            }
            bridge+=.21*(motion-bridge);if(std::abs(bridge)<1e-20)bridge=0;
            if(crossDirty)prepareCross(rate);
            crossPickup.push(raw);
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];auto m=v.ext;
                double x=studio.process(b,raw[b],emissions[b],crossPickup.receive(b,false),crossPickup.receive(b,true),true);
                delays[b][pos&2047]=float(x);
                x=delays[b][(pos-unsigned(rate*m[delayId]*.001))&2047]*(m[invertId]?-1:1);
                double side=(x-v.previousSample)*width[b];v.previousSample=x;
                double dl=(x+side)*left[b],dr=(x-side)*right[b];l+=dl;r+=dr;
                if(multi&&studio.options.split()){
                    const int ch=2*(b+(b>=4)),other=2*(maxSlots+1+b);
                    const double gain=master*(m[invertId]?-1.:1.);
                    auto send=[&](int first,double sample,unsigned lane){
                        double u=sample*gain*left[b],w=sample*gain*right[b];
                        studio.limit(u,w,lane);out[first][t]=float(std::tanh(u));out[first+1][t]=float(std::tanh(w));
                    };
                    send(ch,studio.capsuleA[b],b);send(other,studio.capsuleB[b],maxSlots+1+b);
                }else if(multi){int ch=2*(b+(b>=4));dl*=master;dr*=master;studio.limit(dl,dr,b);out[ch][t]=std::tanh(dl);out[ch+1][t]=std::tanh(dr);}
            }
            ++pos;
            double wetL=0,wetR=0;
            studio.returns(.5*(l+r),wetL,wetR);
            studio.monitor(.5*master*(l+r+wetL+wetR));
            l=(multi?0:l)+wetL;
            r=(multi?0:r)+wetR;
            peak=std::max(peak,master*std::max({std::abs(sum),std::abs(l),std::abs(r)}));
            l*=master;r*=master;studio.limit(l,r);
            out[multi?8:0][t]=float(std::tanh(l));out[multi?9:1][t]=float(std::tanh(r));
        }
        a[stepMeter]=running?1+int(std::fmod(std::max(0.,phase),26880)):0;
        if(frames){
            double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
            cpuAvg+=.05*(100*elapsed*rate/frames-cpuAvg);
            peakHold=std::max(peak,peakHold*std::exp(-2.0*frames/rate));
            meterFrames-=int(frames);
            if(meterFrames<=0){
                meterFrames=int(rate/15);
                a[cpuMeter]=float(std::round(cpuAvg*10)*.1);a[peakMeter]=float(peakHold);
                a[modeMeter]=0;
                for(int b=0;b<slots(a);b++)for(int group=0;group<4;group++){
                    int code=0;
                    for(int j=0;j<4;j++){
                        auto& m=voices[b].bank[4*group+j];
                        double energy=m.v*m.v+m.x*m.x;
                        if(energy>1e-10)a[modeMeter]++;
                        code|=int(std::min(63.,63*std::sqrt(std::sqrt(energy))))<<(j*6);
                    }
                    a[band(b)+group]=float(code);
                }
            }
        }
    }
};
