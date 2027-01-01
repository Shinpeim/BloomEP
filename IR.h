#pragma once
#include "Cabinet.h"
// Decode off the audio thread. Resample with a windowed sinc and
// preserve impulse area (as opposed to sustained signal amplitude).
inline bool readIR(const juce::MemoryBlock& bytes,double sr,bloom::Cabinet& next){
 if(bytes.getSize()==0){next.factory(sr);return true;}
 juce::WavAudioFormat wav;
 std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(
   new juce::MemoryInputStream(bytes,false),true));
 if(!reader||reader->numChannels<1||reader->numChannels>2||
    !(reader->sampleRate>=8000&&reader->sampleRate<=192000)||
    reader->lengthInSamples<1||reader->lengthInSamples>reader->sampleRate*.25)return false;
 int n=int(reader->lengthInSamples);
 juce::AudioBuffer<float> data(int(reader->numChannels),n);
 if(!reader->read(&data,0,n,0,true,true))return false;
 double ratio=reader->sampleRate/sr;
 double width=std::min(1.,1./ratio);
 double energy=0;
 for(int ch=0;ch<2;ch++){
   auto* x=data.getReadPointer(ch%data.getNumChannels());
   std::vector<float> h(std::max(1,int(std::ceil(n/ratio))));
   for(int i=0;i<int(h.size());i++){
     double at=i*ratio,sum=0;
     int radius=int(std::ceil(18/width));
     for(int j=std::max(0,int(at)-radius);j<std::min(n,int(at)+radius+1);j++){
       double t=3.141592653589793*(at-j)*width;
       if(std::abs(t)<18*3.141592653589793)
         sum+=x[j]*(std::abs(t)<1e-10?1:std::sin(t)/t)*(.5+.5*std::cos(t/18));
     }
     h[i]=float(sum*width*ratio);
     energy+=double(h[i])*h[i];
   }
   next.channel[ch].load(h);
 }
 return energy>1e-12&&energy<128;
}
