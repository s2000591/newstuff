#pragma once
#include <type_traits>
#include "AlgoCore.h"

namespace fxp
{
template <class T, class = void> struct HasReset : std::false_type {};
template <class T> struct HasReset<T, std::void_t<decltype (std::declval<T&>().reset())>> : std::true_type {};
template <class T, class = void> struct HasNotes : std::false_type {};
template <class T> struct HasNotes<T, std::void_t<decltype (std::declval<T&>().noteOn (60))>> : std::true_type {};
template <class T, class = void> struct HasLatency : std::false_type {};
template <class T> struct HasLatency<T, std::void_t<decltype (std::declval<const T&>().latency())>> : std::true_type {};
template <class T, class = void> struct HasTrProcess : std::false_type {};
template <class T> struct HasTrProcess<T, std::void_t<decltype (std::declval<T&>().process (std::declval<float&>(), std::declval<float&>(), std::declval<const Transport&>()))>> : std::true_type {};

// Kirjaston luokka Algo-rajapinnan taakse kahdella lambdalla: valmistelu ja parametrien asetus.
// Jos luokalla on process(l, r, const Transport&), sitä käytetään (tahdistus, sivuketju).
template <class T>
class LambdaAlgo : public Algo
{
public:
    using Prep = void (*) (T&, double);
    using Apply = void (*) (T&, const float*, const Ctx&);
    using Reset = void (*) (T&);
    LambdaAlgo (Prep p, Apply a, Reset r = nullptr) : prep (p), app (a), rst (r) {}
    void prepare (double fs) override { prep (obj, fs); }
    void reset() override
    {
        if (rst) rst (obj);
        else if constexpr (HasReset<T>::value) obj.reset();
    }
    void apply (const float* v, const Ctx& c) override { app (obj, v, c); }
    void process (float& l, float& r) override
    {
        if constexpr (HasTrProcess<T>::value) obj.process (l, r, *tr);
        else obj.process (l, r);
    }
    void noteOn (int n) override { if constexpr (HasNotes<T>::value) obj.noteOn (n); }
    void noteOff (int n) override { if constexpr (HasNotes<T>::value) obj.noteOff (n); }
    int latency() const override { if constexpr (HasLatency<T>::value) return obj.latency(); else return 0; }
    bool visual (std::vector<float>& out) const override { return visFn ? visFn (obj, out) : false; }

    bool (*visFn) (const T&, std::vector<float>&) = nullptr;
    T obj;

private:
    Prep prep;
    Apply app;
    Reset rst;
};

template <class T>
std::function<std::unique_ptr<Algo>()> maker (typename LambdaAlgo<T>::Prep p, typename LambdaAlgo<T>::Apply a, typename LambdaAlgo<T>::Reset r = nullptr,
                                              bool (*vis) (const T&, std::vector<float>&) = nullptr)
{
    return [=] { auto u = std::make_unique<LambdaAlgo<T>> (p, a, r); u->visFn = vis; return u; };
}
} // namespace fxp
