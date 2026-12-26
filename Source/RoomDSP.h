#pragma once
#include <cmath>
#include <algorithm>
#include <array>

// 284 ROOM - original 3D room panner DSP (nytvillian)
// X: -1 left .. +1 right | Y: -1 down .. +1 up | Z: -1 front .. +1 back
namespace room284 {

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void lowpass(double sr,double fc,double q=0.7071){
        fc=std::clamp(fc,40.0,sr*0.45); double w=2*M_PI*fc/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        double a0=1+al; b0=(1-cw)/2/a0; b1=(1-cw)/a0; b2=b0; a1=-2*cw/a0; a2=(1-al)/a0;
    }
    void highshelf(double sr,double fc,double gainDb){
        fc=std::clamp(fc,100.0,sr*0.45); double A=std::pow(10.0,gainDb/40.0), w=2*M_PI*fc/sr, cw=std::cos(w), sw=std::sin(w);
        double al=sw/2*std::sqrt(2.0), sq=2*std::sqrt(A)*al;
        double a0=(A+1)-(A-1)*cw+sq;
        b0=A*((A+1)+(A-1)*cw+sq)/a0; b1=-2*A*((A-1)+(A+1)*cw)/a0; b2=A*((A+1)+(A-1)*cw-sq)/a0;
        a1=2*((A-1)-(A+1)*cw)/a0; a2=((A+1)-(A-1)*cw-sq)/a0;
    }
    void lowshelf(double sr,double fc,double gainDb){
        fc=std::clamp(fc,40.0,sr*0.45); double A=std::pow(10.0,gainDb/40.0), w=2*M_PI*fc/sr, cw=std::cos(w), sw=std::sin(w);
        double al=sw/2*std::sqrt(2.0), sq=2*std::sqrt(A)*al;
        double a0=(A+1)+(A-1)*cw+sq;
        b0=A*((A+1)-(A-1)*cw+sq)/a0; b1=2*A*((A-1)-(A+1)*cw)/a0; b2=A*((A+1)-(A-1)*cw-sq)/a0;
        a1=-2*((A-1)+(A+1)*cw)/a0; a2=((A+1)+(A-1)*cw-sq)/a0;
    }
    double process(double x){ double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2; x2=x1;x1=x;y2=y1;y1=y; return y; }
};

struct DelayLine {
    static constexpr int MAX=8192; std::array<double,MAX> buf{}; int idx=0;
    void reset(){buf.fill(0);idx=0;}
    double process(double x,double delaySamples){
        buf[idx]=x; double d=std::clamp(delaySamples,0.0,(double)MAX-2);
        int i0=(int)d; double frac=d-i0;
        double a=buf[(idx-i0+MAX)%MAX], b=buf[(idx-i0-1+MAX)%MAX];
        idx=(idx+1)%MAX; return a+(b-a)*frac;
    }
};

// Simple stereo room: 4 feedback combs + 2 allpass per channel (Freeverb-style, original tuning)
struct RoomVerb {
    struct Comb{ DelayLine d; double fb=0.72, damp=0.35, store=0; int len=1;
        double process(double x){ double y=d.process(x+store*fb,len); store=y*(1-damp)+store*damp; return y; } };
    struct AP{ DelayLine d; int len=1; double state=0;
        double process(double x){ double bufOut=d.process(x+0.5*state,len); state=bufOut; return bufOut-0.5*x; } };
    std::array<Comb,4> combsL, combsR; std::array<AP,2> apL, apR;
    void prepare(double sr){
        const int base[4]={1116,1188,1277,1356};
        for(int i=0;i<4;i++){ int l=(int)(base[i]*sr/44100.0);
            combsL[i].len=l; combsR[i].len=l+23; combsL[i].d.reset(); combsR[i].d.reset(); }
        apL[0].len=(int)(556*sr/44100.0); apL[1].len=(int)(441*sr/44100.0);
        apR[0].len=apL[0].len+19; apR[1].len=apL[1].len+17;
        for(auto&a:apL)a.d.reset(); for(auto&a:apR)a.d.reset();
    }
    void setSize(double fb,double damp){ for(auto&c:combsL){c.fb=fb;c.damp=damp;} for(auto&c:combsR){c.fb=fb;c.damp=damp;} }
    void process(double inL,double inR,double&outL,double&outR){
        double l=0,r=0; for(auto&c:combsL)l+=c.process(inL); for(auto&c:combsR)r+=c.process(inR);
        l*=0.25; r*=0.25; for(auto&a:apL)l=a.process(l); for(auto&a:apR)r=a.process(r);
        outL=l; outR=r;
    }
};

class RoomPanner {
public:
    void prepare(double sampleRate){
        sr=sampleRate; verb.prepare(sr);
        for(auto&d:haas)d.reset(); for(auto&f:distLP)f.reset(); for(auto&f:heightHS)f.reset(); for(auto&f:heightLS)f.reset();
        smoothX=smoothY=smoothZ=0;
    }
    // x,y,z in [-1,1]; width [0,2]; outputGainDb
    void setParams(double x,double y,double z,double width=1.0,double outDb=0.0){
        tx=std::clamp(x,-1.0,1.0); ty=std::clamp(y,-1.0,1.0); tz=std::clamp(z,-1.0,1.0);
        tWidth=std::clamp(width,0.0,2.0); tGain=std::pow(10.0,outDb/20.0);
    }
    void processBlock(float* L,float* R,int n){
        const double coeff=1.0-std::exp(-1.0/(0.02*sr)); // 20ms smoothing
        for(int i=0;i<n;i++){
            smoothX+=(tx-smoothX)*coeff; smoothY+=(ty-smoothY)*coeff; smoothZ+=(tz-smoothZ)*coeff;
            double x=smoothX,y=smoothY,z=smoothZ;
            double inL=L[i], inR=R[i];
            // width (mid/side)
            double mid=(inL+inR)*0.5, side=(inL-inR)*0.5*tWidth;
            inL=mid+side; inR=mid-side;
            // distance: z -1 front (close) .. +1 back (far)
            double dist=(z+1.0)*0.5;                    // 0 close .. 1 far
            double distGain=1.15-0.75*dist;              // front boost, back quieter
            double lpFc=18000.0*std::pow(0.14,dist);     // 18k -> ~2.5k at back wall
            if(i%32==0){ for(auto&f:distLP)f.lowpass(sr,lpFc);
                for(auto&f:heightHS)f.highshelf(sr,6000.0, y*5.0);   // up = air
                for(auto&f:heightLS)f.lowshelf(sr,220.0, -y*4.0);    // down = weight
                verb.setSize(0.55+0.35*dist, 0.25+0.45*dist);
            }
            double mono=(inL+inR)*0.5;
            // constant-power pan + ITD (haas) toward far ear
            double angle=(x+1.0)*M_PI/4.0;
            double gL=std::cos(angle), gR=std::sin(angle);
            double itd=std::abs(x)*0.00065*sr;           // up to 0.65ms
            double dL=haas[0].process(mono, x>0?itd:0.0);
            double dR=haas[1].process(mono, x<0?itd:0.0);
            double dryL=dL*gL*1.4142, dryR=dR*gR*1.4142;
            // keep some original stereo at center-ish positions
            double keep=1.0-std::abs(x)*0.7;
            dryL=dryL*(1-keep*0.5)+inL*keep*0.5*gL*1.4142;
            dryR=dryR*(1-keep*0.5)+inR*keep*0.5*gR*1.4142;
            dryL=heightLS[0].process(heightHS[0].process(distLP[0].process(dryL)));
            dryR=heightLS[1].process(heightHS[1].process(distLP[1].process(dryR)));
            double wetL,wetR; verb.process(mono*0.6,mono*0.6,wetL,wetR);
            double wet=0.04+0.5*dist*dist;               // back = more room
            double outL=(dryL*distGain+wetL*wet)*tGain;
            double outR=(dryR*distGain+wetR*wet)*tGain;
            L[i]=(float)std::clamp(outL,-1.5,1.5); R[i]=(float)std::clamp(outR,-1.5,1.5);
        }
    }
private:
    double sr=48000, tx=0,ty=0,tz=0,tWidth=1,tGain=1, smoothX=0,smoothY=0,smoothZ=0;
    std::array<DelayLine,2> haas; std::array<Biquad,2> distLP,heightHS,heightLS;
    RoomVerb verb;
};
} // namespace room284
