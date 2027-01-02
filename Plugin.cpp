#include "Plugin.h"
#include "Dsp.h"
#include "base/source/fstreamer.h"
#include "pluginterfaces/base/fstrdefs.h"
#include "pluginterfaces/base/ustring.h"
#include "pluginterfaces/vst/ivstmessage.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "public.sdk/source/main/pluginfactory.h"

#include <atomic>
#include <cstring>
#include <limits>
#include <xmmintrin.h>

using namespace Steinberg;
using namespace Steinberg::Vst;

namespace dundasamp {

const FUID processorId(0xE13C779B,0x8EE34413,0xBC11E6DA,0xA92655B7);

tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
    const auto status=SingleComponentEffect::initialize(context);
    if (status!=kResultOk) return status;
    addAudioInput(STR16("Input"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Output"), SpeakerArr::kStereo);
    engine.reset(48000);
    for (unsigned i=0;i<parameterCount;++i) {
        valuesRT[i]=defaults[i];
        const auto& spec=specs[i];
        String128 title{}, unit{}, text{};
        UString(title,128).fromAscii(spec.title.c_str());
        UString(unit,128).fromAscii(spec.unit.c_str());
        if (i==bypass)
            parameters.addParameter(title,nullptr,1,0,ParameterInfo::kCanAutomate|ParameterInfo::kIsBypass,i);
        else if (spec.steps()) {
            auto* list=new StringListParameter(title,i,nullptr,ParameterInfo::kCanAutomate|ParameterInfo::kIsList);
            for (const auto& item:spec.options) {
                UString(text,128).fromAscii(item.c_str());
                list->appendString(text);
            }
            list->getInfo().defaultNormalizedValue=defaults[i];
            list->setNormalized(defaults[i]);
            parameters.addParameter(list);
        } else {
            auto* param=new RangeParameter(title,i,unit,spec.low,spec.high,spec.initial,0,ParameterInfo::kCanAutomate);
            int field=eqField(int(i));
            param->setPrecision(isCut(i)||i==pedalFreq||i==presenceFreq||i==depthFreq||i==trebleCap||field==bandHz?0:field==bandQ?2:1);
            parameters.addParameter(param);
        }
    }
    return kResultOk;
}

tresult PLUGIN_API Controller::setParamNormalized(ParamID id,ParamValue value)
{
    if (id>=parameterCount || !std::isfinite(value)) return kInvalidArgument;
    const auto n=hostValue(id,value);
    valuesRT[id].store(n);
    return EditController::setParamNormalized(id,n);
}

tresult PLUGIN_API Controller::setBusArrangements(SpeakerArrangement* ins, int32 nIn,
                                         SpeakerArrangement* outs, int32 nOut)
    {
        if (nIn != 1 || nOut != 1 || ins[0] != outs[0] ||
            (ins[0] != SpeakerArr::kMono && ins[0] != SpeakerArr::kStereo))
            return kResultFalse;
        return SingleComponentEffect::setBusArrangements(ins, nIn, outs, nOut);
    }

    tresult PLUGIN_API Controller::canProcessSampleSize(int32 size)
    {
        return size == kSample32 || size == kSample64 ? kResultTrue : kResultFalse;
    }


tresult PLUGIN_API Controller::setupProcessing(ProcessSetup& setup){
    if(!std::isfinite(setup.sampleRate)||setup.sampleRate<=0)return kInvalidArgument;
    auto result=SingleComponentEffect::setupProcessing(setup);
    if(result!=kResultOk)return result;
    std::lock_guard<std::mutex> lock(control);
    engine.reset(std::clamp(setup.sampleRate,8000.,2000000.));banks.reset(engine.rate);banks.post(impulse,engine.rate);
    displayRate.store(engine.rate);
    return result;
}
tresult PLUGIN_API Controller::setProcessing(TBool active){
    if(active){engine.reset(engine.rate);banks.reset(engine.rate);}
    inputMeter.consume();outputMeter.consume();
    return kResultOk;
}
bool Controller::load(const std::wstring& path){
    try{
        IR ir;
        if(!path.empty() && !ir.read(path))return false;
        {
            std::lock_guard<std::mutex> lock(control);
            banks.post(ir,engine.rate);
            impulse=std::move(ir);++generation;
        }
        setDirty(true);
        return true;
    }catch(...){return false;}
}
// v2 added Presence, v3 interstage trims, v4 input cuts, slopes, Crunch and pedal.
// v5 appends stage EQ, v6 adds Master, Sag and Depth.
// v10 replaces the stack list with a network switch and appends two component values. The IR payload follows the parameter array in every version.
tresult PLUGIN_API Controller::getState(IBStream* stream){
    if(!stream)return kInvalidArgument;
    auto v=snapshot();
    IBStreamer s(stream,kLittleEndian);
    std::lock_guard<std::mutex> lock(control);
    auto& ir=impulse;
    if(!s.writeInt32(10)||!s.writeDoubleArray(v.data(),parameterCount)||
       !s.writeInt32(ir.rate)||!s.writeInt32(ir.channels)||!s.writeInt32(ir.frames())||
       !s.writeInt32(ir.truncated?1:0)||!s.writeInt32(int32(ir.name.size())))return kResultFalse;
    if(ir.frames() && (s.writeRaw(ir.name.data(),ir.name.size()*2)!=ir.name.size()*2 ||
       !s.writeFloatArray(ir.samples.data(),int32(ir.samples.size()))))return kResultFalse;
    return kResultOk;
}
tresult PLUGIN_API Controller::setState(IBStream* stream){
    if(!stream)return kInvalidArgument;
    IBStreamer s(stream,kLittleEndian);
    Values v=defaults;IR ir;int32 version=0,len=0,cut=0,n=0;
    if(!s.readInt32(version)||(version<1 || version>10)||
       !s.readDoubleArray(v.data(),version==1?presence:version==2?abGain:version==3?inputLow:version==4?eqBypass:version==5?master:version==6?biasA:version==7?midNetwork:version==8?negativeFeedback:version==9?slopeR:parameterCount)||
       !s.readInt32(ir.rate)||!s.readInt32(ir.channels)||!s.readInt32(n)||!s.readInt32(cut)||
       !s.readInt32(len)||len<0||len>255||n<0||n>maxTaps)return kResultFalse;
    for(auto a:v)if(!std::isfinite(a))return kResultFalse;
    if(version<10){
        // Translate the 680 / 500 / 570 pF selector in saved states.
        int old=std::clamp(int(std::round(2*std::clamp(v[midNetwork],0.,1.))),0,2);
        v[midNetwork]=old==2;
        v[trebleCap]=specs[trebleCap].norm(old==2?570:old==1?500:680);
    }
    // Layouts saved before Master or Power Amp Bias assume zero for the
    // missing controls. Never substitute the new-instance voicing here.
    if(version<6)v[master]=0.;
    if(version<7)v[powerBias]=specs[powerBias].norm(0.);
    // Former Unity states must still play the time-aligned dry signal.
    if(version<4 && hostValue(voice,v[voice])==1.){
        v[voice]=defaults[voice];v[bypass]=1.;
    }
    if(n>0){
        if(ir.channels<1||ir.channels>2||!len)return kResultFalse;
        ir.name.resize(len);ir.truncated=cut!=0;ir.samples.resize(n*ir.channels);
        if(s.readRaw(ir.name.data(),len*2)!=len*2 ||
           !s.readFloatArray(ir.samples.data(),n*ir.channels)||!ir.valid())return kResultFalse;
    }else if(len||ir.channels||ir.rate)return kResultFalse;
    {
        std::lock_guard<std::mutex> lock(control);
        banks.post(ir,engine.rate);impulse=std::move(ir);++generation;
    }
    for(int i=0;i<parameterCount;i++)setParamNormalized(i,v[i]);
    return kResultOk;
}
tresult PLUGIN_API Controller::process(ProcessData& data)
    {
        auto values = snapshot();
        Automation automation(data.inputParameterChanges);
        if (data.numSamples <= 0 || data.numInputs == 0 || data.numOutputs == 0) {
            automation.apply(data.numSamples, values, valuesRT);
            return kResultOk;
        }
        automation.apply(0, values, valuesRT);
        if (data.symbolicSampleSize == kSample64)
            render(data, data.inputs[0].channelBuffers64, data.outputs[0].channelBuffers64, automation, values);
        else
            render(data, data.inputs[0].channelBuffers32, data.outputs[0].channelBuffers32, automation, values);
        return kResultOk;
    }

    template<class Sample>
    void Controller::render(ProcessData& data, Sample** inputs, Sample** outputs, Automation& automation, Values& values)
    {
        const int channels = std::min({2, data.inputs[0].numChannels, data.outputs[0].numChannels});
        if(channels<1)return;
        const uint64 inputSilence = data.inputs[0].silenceFlags;
        uint64 outputSilence = (uint64{1} << channels) - 1;
        const auto csr=_mm_getcsr();
        _mm_setcsr(csr | 0x8040); // Flush denormals just for this block.
        banks.begin();
        engine.inputMeter.beginBlock();
        engine.outputMeter.beginBlock();
        engine.set(values);
        for (int i = 0; i < data.numSamples; ++i) {
            if (automation.apply(i,values,valuesRT)) engine.set(values);
            Pair samples{};
            for (int ch=0;ch<channels;++ch) {
                if (!(inputSilence & (uint64{1} << ch)) && std::isfinite(inputs[ch][i]))
                    samples[ch]=inputs[ch][i];
            }
            auto frame=engine.process(samples,channels,[&](Pair x){return banks.process(x);});
            for (int ch=0;ch<channels;++ch) {
                outputs[ch][i]=static_cast<Sample>(frame[ch]);
                if (outputs[ch][i]!=Sample{})
                    outputSilence &= ~(uint64{1} << ch);
            }
        }
        _mm_setcsr(csr);
        // Collect maxima across all audio blocks between editor polls.
        inputMeter.publish(engine.inputMeter.reading);
        outputMeter.publish(engine.outputMeter.reading);
        data.outputs[0].silenceFlags = outputSilence;
    }

    Values Controller::snapshot() const
    {
        Values values;
        for (unsigned i = 0; i < parameterCount; ++i)
            values[i] = valuesRT[i].load(std::memory_order_relaxed);
        return values;
    }


}
BEGIN_FACTORY_DEF("DundasDSP", "", "")
DEF_CLASS2(INLINE_UID_FROM_FUID(dundasamp::processorId), PClassInfo::kManyInstances, kVstAudioEffectClass,
           "DundasAmp", 0, "Fx|Distortion", "0.9.2", kVstVersionString, dundasamp::Controller::create)
END_FACTORY
