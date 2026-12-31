#pragma once
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "Impulse.h"
#include <mutex>

#include "pluginterfaces/vst/ivstparameterchanges.h"
#include <limits>
namespace dundasamp {
using namespace Steinberg;
using namespace Steinberg::Vst;
struct MeterReading { Levels input,output; };
inline void publishPeak(std::atomic<float>& slot,double value) {
    auto pending=slot.load(std::memory_order_relaxed);
    const float peak=static_cast<float>(value);
    while (peak>pending && !slot.compare_exchange_weak(pending,peak,std::memory_order_relaxed)) {}
}

// Accumulate stereo sample peaks between editor polls.
struct MeterPort {
    std::atomic<float> left{0},right{0};
    void publish(const Levels& v) {
        publishPeak(left,v.left);
        publishPeak(right,v.right);
    }
    Levels consume() {
        return {left.exchange(0,std::memory_order_relaxed),
                right.exchange(0,std::memory_order_relaxed)};
    }
};

// Sample peak in dBFS. Fast attack, 30 dB/s fall, separate peak marker.
struct PeakDisplay {
    double level = -60, held = -60, until = 0, last = 0;
    bool update(double peak, double now)
    {
        const double db = 20 * std::log10(std::max(0.001, peak));
        const double previous = level, oldHeld = held;
        level = std::max(db, level - 30 * std::max(0.0, now - last));
        last = now;
        if (db >= held || now >= until) {
            held = db;
            until = now + 0.8;
        }
        return previous != level || oldHeld != held;
    }
};


class Controller final : public Steinberg::Vst::SingleComponentEffect {
public:
    static Steinberg::FUnknown* create(void*){return static_cast<Steinberg::Vst::IComponent*>(new Controller);}
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown*) override;
    Steinberg::tresult PLUGIN_API setParamNormalized(Steinberg::Vst::ParamID,double) override;
    Steinberg::tresult PLUGIN_API setBusArrangements(Steinberg::Vst::SpeakerArrangement*, Steinberg::int32,
                                Steinberg::Vst::SpeakerArrangement*, Steinberg::int32) override;
    Steinberg::tresult PLUGIN_API canProcessSampleSize(Steinberg::int32) override;
    Steinberg::tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessSetup&) override;
    Steinberg::tresult PLUGIN_API setProcessing(Steinberg::TBool) override;
    Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData&) override;
    Steinberg::tresult PLUGIN_API getState(Steinberg::IBStream*) override;
    Steinberg::tresult PLUGIN_API setState(Steinberg::IBStream*) override;
    Steinberg::uint32 PLUGIN_API getLatencySamples() override {return latency;}
    Steinberg::uint32 PLUGIN_API getTailSamples() override {return Steinberg::uint32(engine.rate*1.5)+latency;}
    Steinberg::IPlugView* PLUGIN_API createView(Steinberg::FIDString) override;
    std::atomic<double> displayRate{48000};
    MeterReading pollMeters(){return {inputMeter.consume(),outputMeter.consume()};}
    bool load(const std::wstring& path);
    unsigned revision() const {return generation.load();}
    IR source(){std::lock_guard<std::mutex> lock(control);return impulse;}
private:
    std::mutex control; // Never held in process.
    IR impulse;
    std::atomic<unsigned> generation{0};
    MeterPort inputMeter,outputMeter;
    Engine engine;
    Exchange banks;
    using AtomicValues = std::array<std::atomic<double>, parameterCount>;

    struct Point {
        IParamValueQueue* queue;
        ParamID id;
        int32 index,offset;
        ParamValue value;

        void next()
        {
            if (index >= queue->getPointCount() || queue->getPoint(index++, offset, value) != kResultOk)
                queue = nullptr;
        }
    };

    struct Automation {
        // Only initialize and visit the queues actually supplied by the host.
        // All storage stays on the stack, even for sample-accurate automation.
        std::array<Point, parameterCount> points;
        unsigned count=0;
        // Most samples have no host automation event, even in an automated block.
        static constexpr auto noOffset=std::numeric_limits<int32>::max();
        int32 nextOffset=noOffset;

        explicit Automation(IParameterChanges* changes)
        {
            if (!changes)
                return;
            const int32 numQueues=changes->getParameterCount();
            for (int32 i=0;i<numQueues && count<points.size();++i) {
                auto* queue = changes->getParameterData(i);
                if (!queue) continue;
                const auto id=queue->getParameterId();
                if (id>=parameterCount) continue;
                auto& point=points[count];
                point={queue,id,0,0,0.};
                point.next();
                if (point.queue) {
                    nextOffset=std::min(nextOffset,point.offset);
                    ++count;
                }
            }
        }

        bool apply(int32 sample, Values& values, AtomicValues& shared)
        {
            if (sample<nextOffset || nextOffset==noOffset)
                return false;
            bool changed = false;
            nextOffset=noOffset;
            for (unsigned i=0;i<count;++i) {
                auto& point=points[i];
                const auto id=point.id;
                while (point.queue && point.offset <= sample) {
                    if (std::isfinite(point.value)) {
                        values[id] = hostValue(id,point.value);
                        shared[id].store(values[id], std::memory_order_relaxed);
                        changed = true;
                    }
                    point.next();
                }
                if (point.queue) nextOffset=std::min(nextOffset,point.offset);
            }
            return changed;
        }
    };


    AtomicValues valuesRT{};
    template<typename T> void render(Steinberg::Vst::ProcessData&,T**,T**,Automation&,Values&);
    Values snapshot()const;
};
}
